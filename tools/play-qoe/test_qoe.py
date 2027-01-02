"""Contratos do relatório. O teste com C é opcional em hosts sem compilador."""

import json
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile
import unittest

import qoe

ROOT = Path(__file__).resolve().parents[2]
CLI = [sys.executable, "-B", str(Path(qoe.__file__).resolve())]


def linha(evento="pedido", ms=0, tentativa=0, carga=0, ident=1):
    return (f"prefixo [play-qoe] id={ident} tentativa={tentativa} "
            f"evento={evento} ms={ms} carga_ms={carga}\r\n").encode()


# Pedido de uma versao com todas as marcas de cobertura.
NOVO = [linha(), linha("dialogos_ativos"), linha("esperas_ativas"), linha("alvo_android")]


class TestQoE(unittest.TestCase):
    def test_meta_sem_intervencao_e_compatibilidade(self):
        log = []
        for i, dialogos in enumerate(((), ("pergunta",), ("dialogo_duracao",),
                                      ("pergunta", "dialogo_duracao", "dialogo_duracao"))):
            log += [linha(), linha("dialogos_ativos"), linha("esperas_ativas"),
                    linha("assistir"), linha("carga", 100, 1)]
            for j, evento in enumerate(dialogos):
                log.append(linha(evento, 110+j, 1, 10+j))
            log += [linha("confirmado" if not i else "estimado", 2000, 1, 1900),
                    linha("quadro", 2000, 1, 1900), linha("estavel", 32000, 1, 31900),
                    linha("fim", 33000, 1, 32900)]
        # A versão antiga não registrava o diálogo de duração. Um pedido
        # sem pergunta P8 nessa versão não comprova um Play direto.
        log += [linha(), linha("carga", 50, 1), linha("quadro", 100, 1, 50),
                linha("estavel", 30100, 1, 30050), linha("fim", 31000, 1, 30950)]
        r = qoe.analisar([log])
        g = r["geral"]
        self.assertFalse(any(r["diagnostico"].values()))
        self.assertEqual((g["com_pergunta"], g["com_dialogo_duracao"], g["com_intervencao"]),
                         (2, 2, 3))
        self.assertEqual((g["sem_intervencao"], g["intervencao_desconhecida"]), (1, 1))
        self.assertEqual(g["imagem_2s_estavel_30s_sem_troca"], qoe.taxa(5, 5))
        self.assertEqual(g[qoe.META_DIRETA], qoe.taxa(1, 4))
        self.assertEqual(g["por_sinal"]["confirmado"][qoe.META_DIRETA], 1)
        self.assertEqual(g["por_sinal"]["estimado"][qoe.META_DIRETA], 0)
        self.assertEqual(r["segmentos"][0][qoe.META_DIRETA], qoe.taxa(1, 4))
        self.assertEqual(r["segmentos"][1][qoe.META_DIRETA], qoe.taxa(0, 0))
        texto = subprocess.check_output(CLI, input=b"".join(log)).decode()
        self.assertIn("com intervenção 3, sem intervenção 1", texto)
        self.assertIn(qoe.META_DIRETA, texto)

    def test_intervencao_na_reabertura_cortes_e_falhas(self):
        novo = [linha(), linha("dialogos_ativos"), linha("esperas_ativas")]
        log = (novo + [linha("carga", 100, 1), linha("dialogo_duracao", 150, 1, 50),
                       linha("carga", 200, 2), linha("quadro", 300, 2, 100),
                       linha("estavel", 30300, 2, 30100), linha("fim", 30500, 2, 30300)]
               + novo + [linha("erro", 35), linha("fim_erro", 40)]
               + novo + [linha("carga", 100, 1), linha("quadro", 200, 1, 100)]
               + novo + [linha("carga", 100, 1), linha("pergunta", 150, 1, 50)]
               + novo + [linha("carga", 100, 1), linha("quadro", 2001, 1, 1901),
                         linha("estavel", 32001, 1, 31901)])
        r = qoe.analisar([log])
        g = r["geral"]
        self.assertFalse(any(r["diagnostico"].values()))
        self.assertEqual(g["com_nova_carga"], 1)
        self.assertEqual(g[qoe.META_DIRETA], qoe.taxa(0, 5))
        self.assertEqual((g["com_intervencao"], g["sem_intervencao"],
                          g["intervencao_desconhecida"]), (2, 2, 1))

    def test_marca_de_dialogos_so_no_inicio(self):
        r = qoe.analisar([[linha(), linha("dialogos_ativos"), linha("dialogos_ativos"),
                           linha(), linha("carga", 0, 1), linha("dialogos_ativos", 0, 1),
                           linha(), linha("dialogos_ativos", 12)]])
        self.assertEqual(r["diagnostico"]["pedidos_invalidos"], 3)
        self.assertEqual(r["geral"][qoe.META_DIRETA], qoe.taxa(0, 0))

    def test_primeira_decisao_quadro_e_reabertura(self):
        log = [
            linha(), linha("assistir"), linha("preparando", 1), linha("parcial", 250),
            linha("carga", 300, 1), linha("quadro", 700, 1, 400),
            linha("erro", 770, 1, 470), linha("coleta", 900, 1, 600),
            linha("carga", 1000, 2), linha("novo_quadro", 1800, 2, 800),
            linha("estavel", 31800, 2, 30800), linha("fim", 33000, 2, 32000),
        ]
        r = qoe.analisar([log])
        g = r["geral"]
        self.assertEqual((g["com_nova_carga"], g["cargas_extras"], g["com_erro"]), (1, 1, 1))
        self.assertEqual(g["decisoes_parciais"], 1)
        self.assertEqual(g["pedido_decisao_ms"]["p50"], 250)
        self.assertEqual(g["pedido_carga_ms"]["p50"], 300)
        self.assertEqual(g["carga_quadro_ms"]["p50"], 400)
        self.assertEqual(g["pedido_quadro_ms"]["p50"], 700)
        self.assertEqual(g["imagem_2s"]["pct"], 100)
        self.assertEqual(g["estavel_30s_sem_troca"]["pct"], 0)
        self.assertEqual(r["segmentos"][0]["entrada"], "assistir")
        self.assertEqual(r["segmentos"][0]["preparo"], "preparando")

    def test_preparo_com_falha_e_decisao_so_na_recuperacao(self):
        log = [
            linha(), linha("retomar"), linha("preparo"), linha("carga", 10, 1),
            linha("erro", 30, 1, 20), linha("parcial", 250, 1, 240),
            linha("carga", 300, 2), linha("quadro", 500, 2, 200),
            linha("fim_curto", 1900, 2, 1600),
        ]
        g = qoe.analisar([log])["geral"]
        self.assertEqual(g["pedido_decisao_ms"]["n"], 0)
        self.assertEqual(g["pedido_quadro_ms"]["p50"], 500)
        self.assertEqual(g["carga_quadro_ms"]["p50"], 200)
        self.assertEqual(g["decisoes_parciais"], 0)
        self.assertEqual(g["estavel_30s_sem_troca"]["pct"], 0)

    def test_proximo_retido_pergunta_e_sinal_do_primeiro_quadro(self):
        log = [
            linha(), linha("retido"), linha("carga", 0, 1),
            linha("confirmado", 0, 1), linha("quadro", 0, 1), linha("fim_curto", 5, 1, 5),
            linha(), linha("proximo"), linha("carga", 20, 1),
            linha("estimado", 200, 1, 180), linha("quadro", 200, 1, 180),
            linha("erro", 220, 1, 200), linha("carga", 230, 2),
            linha("confirmado", 240, 2, 10), linha("novo_quadro", 240, 2, 10),
            linha("fim_curto", 300, 2, 70),
            linha(), linha("assistir"), linha("carga", 10, 1), linha("pergunta", 100, 1, 90),
            linha("quadro", 110, 1, 100), linha("pergunta", 120, 1, 110),
            linha("fim_curto", 130, 1, 120),
        ]
        r = qoe.analisar([log])
        self.assertFalse(any(r["diagnostico"].values()))
        g = r["geral"]
        self.assertEqual(g["com_pergunta"], 1)
        self.assertEqual((g["quadro_confirmado"], g["quadro_estimado"], g["quadro_sem_marca"]),
                         (1, 1, 1))
        grupos = {p["entrada"]: p for p in r["segmentos"]}
        self.assertEqual(grupos["retido"]["quadro_confirmado"], 1)
        self.assertEqual(grupos["retido"]["pedido_quadro_ms"]["p50"], 0)
        self.assertEqual(grupos["proximo"]["quadro_estimado"], 1)
        self.assertEqual(grupos["assistir"]["quadro_sem_marca"], 1)
        self.assertEqual(grupos["assistir"]["com_pergunta"], 1)

    def test_sinal_sem_quadro_nao_confirma_imagem_nem_vaza_para_a_proxima_carga(self):
        log = [
            linha(), linha("carga", 1, 1), linha("estimado", 100, 1, 99),
            linha("erro", 200, 1, 199), linha("carga", 300, 2),
            linha("quadro", 350, 2, 50), linha("fim_curto", 400, 2, 100),
            linha(), linha("carga", 10, 1), linha("confirmado", 200, 1, 190),
        ]
        g = qoe.analisar([log])["geral"]
        self.assertEqual((g["quadro_confirmado"], g["quadro_estimado"], g["quadro_sem_marca"]),
                         (0, 0, 1))
        self.assertEqual(g["pedido_quadro_ms"]["n"], 1)
        self.assertEqual(g["incompletos"], 1)

    def test_separa_sinais_sem_excluir_falhas_da_taxa(self):
        log = [linha(), linha("erro", 100), linha("fim_erro", 110)]
        for sinal, ms in (("confirmado", 1500), ("estimado", 2300), (None, 1900)):
            log.extend([linha(), linha("assistir"), linha("carga", 200, 1)])
            if sinal:
                log.append(linha(sinal, ms, 1, ms - 200))
            log.extend([linha("quadro", ms, 1, ms - 200),
                        linha("estavel", ms + 30000, 1, ms + 29800),
                        linha("fim", ms + 31000, 1, ms + 30800)])
        r = qoe.analisar([log])
        g = r["geral"]
        s = g["por_sinal"]
        self.assertFalse(any(r["diagnostico"].values()))
        self.assertEqual(s["confirmado"]["pedido_quadro_ms"]["p95"], 1500)
        self.assertEqual(s["estimado"]["carga_quadro_ms"]["p95"], 2100)
        self.assertEqual(s["sem_marca"]["pedido_quadro_ms"]["n"], 1)
        k = "imagem_2s_estavel_30s_sem_troca"
        self.assertEqual([s[x][k] for x in ("confirmado", "estimado", "sem_marca")], [1, 0, 1])
        self.assertEqual(g[k], {"n": 2, "base": 4, "pct": 50})
        self.assertEqual(sum(item[k] for item in s.values()), g[k]["n"])
        self.assertEqual(r["segmentos"][0]["por_sinal"], s)
        self.assertEqual(r["segmentos"][1]["por_sinal"], {})
        saida = subprocess.check_output(CLI, input=b"".join(log)).decode()
        self.assertIn("quadro confirmado, n 1, p50 1500 ms", saida)
        self.assertIn("quadro estimado, n 1, p50 2300 ms", saida)

    def test_limiar_e_percentis(self):
        log = []
        for ms in [2000, 2001]:
            log.extend([
                linha(), linha("retomar"), linha("preparo"), linha("carga", 100, 1),
                linha("quadro", ms, 1, ms-100), linha("estavel", ms+30000, 1, ms+29900),
                linha("fim", ms+31000, 1, ms+30900),
            ])
        g = qoe.analisar([log])["segmentos"][0]
        self.assertEqual((g["entrada"], g["preparo"]), ("retomar", "preparo"))
        self.assertEqual(g["pedido_quadro_ms"], {"n": 2, "p50": 2000, "p90": 2001, "p95": 2001})
        self.assertEqual(g["imagem_2s"]["pct"], 50)
        self.assertEqual(g["estavel_30s_sem_troca"]["pct"], 100)
        self.assertEqual(g["imagem_2s_estavel_30s_sem_troca"]["pct"], 50)
        self.assertEqual(qoe.percentis(range(100, 0, -1)), {"n": 100, "p50": 50, "p90": 90, "p95": 95})
        self.assertEqual(qoe.percentis([None, 0])["p50"], 0)

    def test_saida_voluntaria_e_erro(self):
        log = [
            linha(), linha("fim_sem_quadro", 10),
            linha(), linha("erro", 40), linha("fim_erro", 50),
            linha(), linha("carga", 30, 1), linha("quadro", 40, 1, 10),
            linha("erro", 100, 1, 70), linha("fim_erro", 200, 1, 170),
            linha(), linha("carga", 50, 1), linha("quadro", 60, 1, 10),
            linha("fim_curto", 200, 1, 150),
        ]
        g = qoe.analisar([log])["geral"]
        self.assertEqual(g["imagem_2s"], {"n": 2, "base": 4, "pct": 50})
        self.assertEqual(g["estavel_30s_sem_troca"]["base"], 2)
        self.assertEqual(g["saida_sem_quadro"], 1)
        self.assertEqual(g["erro_sem_quadro"], 1)
        self.assertEqual(g["erro_apos_quadro"], 1)
        self.assertEqual(g["fim_curto"], 1)

    def test_cortes_e_reinicio_com_mesmo_id(self):
        primeiro = [linha("fim_sem_quadro", 99), linha(), linha("carga", 10, 1),
                    linha(), linha("carga", 50, 1), linha("quadro", 500, 1, 450)]
        segundo = [linha("fim_curto", 600, 1, 550), linha(), linha("erro", 250, ident=9)]
        r = qoe.analisar([primeiro, segundo])
        self.assertEqual(r["diagnostico"]["eventos_sem_pedido"], 3)
        self.assertEqual(r["segmentos"][0]["entrada"], "outros")
        g = r["geral"]
        self.assertEqual((g["pedidos"], g["incompletos"]), (3, 3))
        self.assertEqual(g["imagem_2s"]["base"], 1)
        self.assertIsNone(g["estavel_30s_sem_troca"]["pct"])
        self.assertEqual(g["saida_sem_quadro"] + g["erro_sem_quadro"], 0)

    def test_cargas_ausentes_relogio_inconsistente_e_fim_invalido(self):
        log = [
            linha(), linha("quadro", 100, 1, 50),
            linha(), linha("carga", 100, 1), linha("quadro", 200, 1, 1),
            linha(), linha("coleta", 300), linha("carga", 10, 1),
            linha(), linha("fim", 34000),
            linha(), linha("carga", 90, 1), linha("novo_quadro", 100, 1, 10),
            linha(), linha("carga", 90, 1), linha("parada", 100, 1, 10),
            linha(), linha("fim_sem_quadro", 10),
        ]
        r = qoe.analisar([log])
        self.assertEqual(r["diagnostico"]["pedidos_invalidos"], 6)
        self.assertEqual(r["geral"]["pedidos"], 1)
        self.assertIsNone(r["geral"]["pedido_quadro_ms"]["p50"])

    def test_linhas_invalidas_e_privacidade(self):
        secreto = b"https://dominio.exemplo/privado?chave=secreta"
        log = [secreto + b"\xff\n", secreto + linha(ident=110011),
               linha("indesejado"), linha("pedido", ms=2**32),
               linha("quadro")[:-8] + b"\n", linha("fim_sem_quadro", 100, ident=110011)]
        for flags in ([], ["--json"]):
            p = subprocess.run(CLI + flags, input=b"".join(log), capture_output=True, check=True)
            for dado in (b"110011", b"dominio.exemplo", b"secreta", b"indesejado"):
                self.assertNotIn(dado, p.stdout + p.stderr)
            if flags:
                self.assertEqual(json.loads(p.stdout)["controle"]["diagnostico"]["linhas_invalidas"], 3)

    def test_cli_variante(self):
        with tempfile.TemporaryDirectory() as tmp:
            captura = Path(tmp) / "nome-sensivel"
            novo = b"".join((linha(), linha("dialogos_ativos"), linha("esperas_ativas"),
                             linha("alvo_webos")))
            captura.write_bytes(novo + linha("fim_sem_quadro", 100))
            p = subprocess.run(CLI + ["--json", "--variante", str(captura)],
                               input=novo + linha("fim_sem_quadro", 100),
                               capture_output=True, check=True)
            r = json.loads(p.stdout)
            self.assertEqual(r["controle"]["geral"]["pedidos"], 1)
            self.assertEqual(r["variante"]["geral"]["saida_sem_quadro"], 1)
            self.assertNotIn(b"nome-sensivel", p.stdout + p.stderr)
        p = subprocess.run(CLI + [str(captura)], capture_output=True)
        self.assertNotEqual(p.returncode, 0)
        self.assertNotIn(b"nome-sensivel", p.stdout + p.stderr)

    @unittest.skipUnless(shutil.which("cc"), "sem compilador C")
    def test_eventos_reais_do_emissor_c(self):
        with tempfile.TemporaryDirectory() as tmp:
            exe = str(Path(tmp) / "playinicio")
            subprocess.run(["cc", "-std=c11", "-Isrc", "tests/playinicio.c", "-o", exe],
                           cwd=ROOT, check=True)
            log = subprocess.check_output([exe]).splitlines()
        m = qoe.analisar([[x for x in log if int(x.split()[1][3:]) > 5]])
        self.assertFalse(any(m["diagnostico"].values()))
        m = m["geral"]
        self.assertEqual(m["minuto_sem_trava"], qoe.taxa(0, 4))
        self.assertEqual((m["travas"], m["com_trava"], m["erros_tardios"], m["cargas_tardias"]),
                         (7, 4, 2, 1))
        self.assertEqual(m["trava_ms"]["n"], 4)
        # 3: o id 9 e os dois do quadro retido (fundo e sala) saem antes do minuto.
        self.assertEqual((m["minuto_desconhecido"], m["estavel_30s_sem_troca"]["n"]), (3, 2))
        r = qoe.analisar([[x for x in log if int(x.split()[1][3:]) <= 5]])
        self.assertFalse(any(r["diagnostico"].values()))
        g = r["geral"]
        self.assertEqual(g["pedidos"], 5)
        self.assertEqual((g["com_pergunta"], g["com_dialogo_duracao"], g["com_intervencao"]), (1, 1, 2))
        self.assertEqual(g[qoe.META_DIRETA], qoe.taxa(0, 5))
        self.assertEqual((g["com_erro"], g["com_parada"], g["saida_sem_quadro"]), (2, 1, 2))
        self.assertEqual(g["quadro_confirmado"], 1)
        self.assertEqual(g["quadro_estimado"], 1)
        self.assertEqual(g["pedido_quadro_ms"]["p95"], 400)
        self.assertEqual(g["carga_quadro_ms"]["p95"], 200)
        self.assertEqual(g["imagem_2s"]["n"], 3)
        self.assertEqual((g["erros_desfeitos"], g["com_folha"], g["com_sala"]), (2, 1, 1))
        self.assertEqual(g["saidas"], {"saida_outra": 4, "saida_voltar": 1})
        self.assertEqual(g["estavel_30s_sem_troca"]["n"], 0)

    def test_erro_desfeito_nao_vira_fim_erro(self):
        r = qoe.analisar([NOVO + [
            linha("carga", 10, 1), linha("erro", 20, 1, 10), linha("erro_rede", 20, 1, 10),
            linha("erro_desfeito", 30, 1, 20), linha("quadro", 40, 1, 30),
            linha("fim_curto", 50, 1, 40)]])
        g = r["geral"]
        self.assertFalse(any(r["diagnostico"].values()))
        self.assertEqual((g["com_erro"], g["erros_desfeitos"], g["erro_apos_quadro"], g["fim_curto"]),
                         (1, 1, 0, 1))

    def test_fundo_sai_dos_percentis_e_separa_parada(self):
        log = (NOVO + [linha("fundo", 5), linha("carga", 10, 1), linha("quadro", 9000, 1, 8990),
                       linha("fim_curto", 9100, 1, 9090)]
               + NOVO + [linha("carga", 10, 1), linha("quadro", 500, 1, 490),
                         linha("fundo", 600, 1, 590), linha("parada", 700, 1, 690),
                         linha("saida_voltar", 800, 1, 790), linha("fim_curto", 800, 1, 790)])
        g = qoe.analisar([log])["geral"]
        self.assertEqual((g["pedidos"], g["pedido_quadro_ms"]["n"], g["pedido_quadro_ms"]["p50"]),
                         (2, 1, 500))
        self.assertEqual((g["com_fundo_antes_do_quadro"], g["com_parada_apos_fundo"], g["com_parada"]),
                         (1, 1, 0))

    def test_saidas_externo_e_cancelado(self):
        log = (NOVO + [linha("saida_externo", 30), linha("fim_sem_quadro", 30)]
               + NOVO + [linha("cancelado", 1), linha("saida_outra", 1), linha("fim_sem_quadro", 1)]
               + NOVO + [linha("carga", 10, 1), linha("quadro", 100, 1, 90),
                         linha("estavel", 30100, 1, 30090), linha("saida_fim", 40000, 1, 39990),
                         linha("fim", 40000, 1, 39990)])
        r = qoe.analisar([log])
        g = r["geral"]
        self.assertFalse(any(r["diagnostico"].values()))
        self.assertEqual(g["imagem_2s"], qoe.taxa(1, 1))
        self.assertEqual((g["saida_externo"], g["cancelados"]), (1, 1))
        self.assertEqual(g["saidas"], {"saida_externo": 1, "saida_fim": 1, "saida_outra": 1})

    def test_folha_sala_e_captura_sem_marca(self):
        antigo = [linha(), linha("dialogos_ativos"), linha("carga", 10, 1),
                  linha("quadro", 100, 1, 90), linha("fim_curto", 200, 1, 190)]
        g = qoe.analisar([antigo])["geral"]
        self.assertEqual((g["intervencao_desconhecida"], g[qoe.META_DIRETA]["base"]), (1, 0))
        g = qoe.analisar([NOVO + [linha("folha", 5), linha("fim_sem_quadro", 9)]
                          + NOVO + [linha("carga", 1, 1), linha("sala", 2, 1, 1),
                                    linha("fim_sem_quadro", 9, 1, 8)]])["geral"]
        self.assertEqual((g["com_folha"], g["com_sala"], g["com_intervencao"]), (1, 1, 2))

    def test_motivo_das_cargas_e_rede_lenta(self):
        r = qoe.analisar([NOVO + [
            linha("carga", 10, 1), linha("quadro", 100, 1, 90),
            linha("troca_lenta", 500, 1, 490), linha("erro", 500, 1, 490),
            linha("erro_outro", 500, 1, 490), linha("carga", 900, 2),
            linha("novo_quadro", 1500, 2, 600), linha("carga", 2000, 3),
            linha("troca_internet", 2500, 3, 500), linha("carga", 2600, 4),
            linha("fim_curto", 2700, 4, 100)]])
        g = r["geral"]
        self.assertFalse(any(r["diagnostico"].values()))
        self.assertEqual(g["cargas_por_motivo"],
                         {"sem_motivo": 1, "troca_internet": 1, "troca_lenta": 1})
        self.assertEqual((g["com_erro"], g["erros_por_classe"]), (0, {}))
        self.assertEqual(g["troca_quadro_ms"]["p50"], 1000)

    def test_motivo_das_cargas_da_qualidade_adaptavel(self):
        g = qoe.analisar([NOVO + [
            linha("carga", 10, 1), linha("quadro", 100, 1, 90),
            linha("adaptavel_apos_falha", 500, 1, 490), linha("carga", 500, 2),
            linha("novo_quadro", 900, 2, 400),
            linha("adaptavel_volta", 1000, 2, 500), linha("carga", 1000, 3),
            linha("fim_curto", 1100, 3, 100)]])
        self.assertFalse(any(g["diagnostico"].values()))
        self.assertEqual(g["geral"]["cargas_por_motivo"], {"adaptavel_apos_falha": 1, "adaptavel_volta": 1})

    def test_primeiro_minuto(self):
        base = NOVO + [linha("carga", 10, 1), linha("quadro", 100, 1, 90)]
        limpo = base + [linha("estavel", 30100, 1, 30090), linha("minuto", 60100, 1, 60090),
                        linha("fim", 61000, 1, 60990)]
        travado = base + [
            linha("parada", 1000, 1, 990), linha("trava", 1000, 1, 990),
            linha("destrava", 1700, 1, 1690), linha("trava", 5000, 1, 4990),
            linha("destrava", 5200, 1, 5190), linha("minuto", 62000, 1, 61990),
            linha("fim_curto", 63000, 1, 62990)]
        # Trava cortada (pausa, fundo): conta, sem duracao. Depois de um fundo
        # ela sai em separado.
        cortada = base + [linha("trava", 1000, 1, 990), linha("trava", 9000, 1, 8990),
                          linha("destrava", 9100, 1, 9090), linha("fundo", 9500, 1, 9490),
                          linha("trava", 9600, 1, 9590), linha("fim_curto", 9900, 1, 9890)]
        tarde = base + [linha("estavel", 30100, 1, 30090), linha("erro_tardio", 45000, 1, 44990),
                        linha("carga_tardia", 46000, 1, 45990),
                        linha("fim", 50000, 1, 49990)]
        saiu = base + [linha("fim_curto", 40000, 1, 39990)]
        # Chegou ao minuto, mas travou na volta do segundo plano: nao e limpo.
        volta = base + [linha("fundo", 5000, 1, 4990), linha("trava", 9000, 1, 8990),
                        linha("destrava", 9500, 1, 9490), linha("minuto", 65000, 1, 64990),
                        linha("fim_curto", 66000, 1, 65990)]
        r = qoe.analisar([volta])
        self.assertFalse(any(r["diagnostico"].values()))
        g = r["geral"]
        self.assertEqual(g["trava_ms"]["n"], 0)
        self.assertEqual((g["minuto_sem_trava"]["base"], g["minuto_desconhecido"],
                          g["travas_apos_fundo"]), (0, 1, 1))
        r = qoe.analisar([limpo + travado + cortada + tarde + saiu])
        g = r["geral"]
        self.assertFalse(any(r["diagnostico"].values()))
        self.assertEqual(g["minuto_sem_trava"], qoe.taxa(1, 3))
        self.assertEqual((g["travas"], g["com_trava"], g["travas_apos_fundo"]), (4, 2, 1))
        self.assertEqual((g["trava_ms"]["n"], g["trava_ms"]["p50"], g["trava_ms"]["p95"]),
                         (3, 200, 700))
        self.assertEqual((g["erros_tardios"], g["cargas_tardias"], g["minuto_desconhecido"]),
                         (1, 1, 2))
        self.assertEqual((g["com_erro"], g["cargas_extras"], g["estavel_30s_sem_troca"]["n"]),
                         (0, 0, 2))
        # Fim de trava sem inicio e segundo minuto invalidam o pedido.
        for resto in ([linha("destrava", 200, 1, 190)],
                      [linha("minuto", 200, 1, 190), linha("minuto", 300, 1, 290)]):
            self.assertEqual(qoe.analisar([base + resto])["diagnostico"]["pedidos_invalidos"], 1)

    def test_variante_incomparavel_e_recusada(self):
        def captura(alvo, sinal):
            return b"".join(NOVO[:-1] + [linha(alvo), linha("carga", 1, 1), linha(sinal, 2, 1, 1),
                                         linha("quadro", 2, 1, 1), linha("fim_curto", 3, 1, 2)])
        with tempfile.TemporaryDirectory() as tmp:
            a, b = Path(tmp) / "a", Path(tmp) / "b"
            a.write_bytes(captura("alvo_android", "confirmado"))
            for outro, falta in ((captura("alvo_webos", "confirmado"), "alvos diferentes"),
                                 (captura("alvo_android", "estimado"), "sinal de imagem"),
                                 (linha() + linha("fim_sem_quadro", 1), "esperas_ativas")):
                b.write_bytes(outro)
                p = subprocess.run(CLI + [str(a), "--variante", str(b)], capture_output=True)
                self.assertNotEqual(p.returncode, 0)
                self.assertIn(falta, p.stderr.decode())
                subprocess.run(CLI + [str(b)], capture_output=True, check=True)
            subprocess.run(CLI + [str(a), "--variante", str(a)], capture_output=True, check=True)


if __name__ == "__main__":
    unittest.main()
