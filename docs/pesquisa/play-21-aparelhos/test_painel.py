#!/usr/bin/env python3
"""Confere o painel contra as séries congeladas, sem aparelhos nem bibliotecas externas."""

from collections import Counter, defaultdict
from hashlib import sha256
from html.parser import HTMLParser
from math import inf
from unittest import TestCase, main

import gerar_painel as painel


class Estrutura(HTMLParser):
    def __init__(self):
        super().__init__()
        self.ids = []
        self.alvos = []
        self.controles = {}
        self.indesejados = []
        self.abertos = []
        self.tags = Counter()

    def handle_starttag(self, tag, atributos):
        a = dict(atributos)
        self.tags[tag] += 1
        if "id" in a:
            self.ids.append(a["id"])
        for campo in ("for", "aria-labelledby"):
            if campo in a:
                self.alvos.extend(a[campo].split())
        if a.get("href", "").startswith("#"):
            self.alvos.append(a["href"][1:])
        elif "href" in a:
            self.indesejados.append(a["href"])
        if "src" in a or tag in {"script", "iframe", "object", "embed", "form"}:
            self.indesejados.append(tag)
        if tag == "input":
            self.controles[a["id"]] = (a["type"], a["name"], "checked" in a)
        if tag == "details" and "open" in a:
            self.abertos.append(tag)


class Painel(TestCase):
    def test_html_independente_e_atualizado(self):
        html = painel.gerar()
        self.assertEqual(html, (painel.ROOT / "painel.html").read_text(encoding="utf-8"))
        dom = Estrutura()
        dom.feed(html)
        dom.close()
        self.assertFalse(dom.indesejados)
        self.assertNotIn("url(", html.lower())
        self.assertIn("default-src 'none'", html)
        self.assertEqual(len(dom.ids), len(set(dom.ids)))
        self.assertFalse(set(dom.alvos) - set(dom.ids))
        self.assertFalse(dom.abertos)
        self.assertEqual(dom.tags["details"], dom.tags["summary"])
        self.assertEqual(dom.tags["details"], 34)
        self.assertEqual(dom.tags["label"], 8)
        for nome, quantidade in (("tcl", 5), ("segmento", 3)):
            for n in range(quantidade):
                chave = f"{nome}-{n}"
                self.assertEqual(dom.controles[chave], ("radio", nome, n == 0))
                self.assertIn(f"#{chave}:checked~.p-{chave}", html)
                self.assertIn(f'class="view p-{chave}"', html)
                self.assertIn(f'for="{chave}"', html)

    def test_indices_e_segmentos(self):
        pares = painel.ler(painel.LAB / "segmentos/resumo.csv")
        av = painel.ler(painel.LAB / "segmentos/av.csv")
        parte, css = painel.distribuicao(pares, av)
        for texto in ("3,063 s", "1,564 s", "2,472 s", "6.692 B", "0,845 s", "1,449 s", "−1121 ms", "14 a 15"):
            self.assertIn(texto, parte)
        self.assertEqual(parte.count('type="radio"'), 3)
        self.assertEqual(css.count(":checked"), 3)
        self.assertEqual(painel.distribuicao([], []), ("", ""))
        for casos, janelas in ((pares[:-1], av), (pares, av[1:]),
                               ([*pares[:-1], pares[0]], av), (pares, [dict(av[0], video_igual="0"), *av[1:]])):
            with self.assertRaises(ValueError):
                painel.distribuicao(casos, janelas)

    def test_reserva_4k(self):
        bloco = painel.reserva_4k()
        self.assertIn("23 Mb/s</th><td>93,475 MB</td><td>103 MB", bloco)
        self.assertIn("36 Mb/s</th><td>41,475 MB</td><td>51 MB", bloco)
        self.assertEqual(bloco.count("<td>0 MB</td>"), 4)
        self.assertIn("13,819 s", bloco)
        self.assertIn(bloco, painel.internet())

    def test_prioridade_bloco(self):
        dados = painel.ler(painel.LAB / "promocao-android/matroska/bloco/prioridade/pares.csv")
        html = painel.prioridade_bloco(dados)
        self.assertIn("mais cedo em 32/32 pares", html)
        self.assertIn("mais tarde em 32/32", html)
        self.assertIn("mais cedo em 12/32", html)
        self.assertIn("<td>+6779 ms</td>", html)
        self.assertIn("<td>−1165 ms</td>", html)
        self.assertEqual(painel.prioridade_bloco([]), "")
        alvo = next(r for r in dados if r["alvo_us"] == "8000000")
        for ruins in (dados + [alvo], [r for r in dados if r != alvo]):
            with self.assertRaises(ValueError):
                painel.prioridade_bloco(ruins)

    def test_cpu_primeiro_bloco(self):
        raiz = painel.LAB / "promocao-android/matroska/bloco/primeiro/tabelas"
        pares, sessoes = painel.ler(raiz / "pares.csv"), painel.ler(raiz / "sessoes.csv")
        html = painel.primeiro_bloco(pares, sessoes)
        self.assertIn(html, painel.gerar())
        self.assertEqual(html, painel.primeiro_bloco(pares[::-1], sessoes[::-1]))
        self.assertEqual(html.count("<td>Sim</td>"), 3)
        for valor in ("26 de 32 pares", "−2992 ms", "+11 ms", "+8,69%", "+16,43%", "+11,93%"):
            self.assertIn(valor, html)
        for errado in (pares[:-1], pares[:-1] + pares[:1], [dict(pares[0], delta_ppm_cpu_total_ns="0")] + pares[1:],
                       [dict(pares[0], ganho_2500_ns="0")] + pares[1:]):
            with self.assertRaises(ValueError):
                painel.primeiro_bloco(errado, sessoes)
        for campo, valor in (("t_2500", "-1"), ("cpu_pool_ns", "0"), ("lado", "C"), ("posicao", "0")):
            with self.assertRaises(ValueError, msg=campo):
                painel.primeiro_bloco(pares, [dict(sessoes[0], **{campo: valor})] + sessoes[1:])
        with self.assertRaises(ValueError):
            painel.primeiro_bloco(pares, sessoes[:-1] + sessoes[:1])

    def test_partes_bloco(self):
        pares = painel.ler(painel.LAB / "promocao-android/matroska/bloco/partes/tabelas/pares.csv")
        html = painel.partes_bloco(pares)
        self.assertIn("−974 ms · 24/24", html)
        self.assertIn("−313 ms · 8/8", html)
        self.assertIn("Em 4 pares", html)
        self.assertIn(html, painel.gerar())
        for ruim in (pares[:-1], pares[:-1] + pares[:1], [dict(pares[0], primeiro="C")] + pares[1:]):
            with self.assertRaises(ValueError):
                painel.partes_bloco(ruim)

    def test_reserva_expirada(self):
        r = painel.ler(painel.LAB / "reserva100/dados/amostras404rev.csv")
        html = painel.reserva_expirada(r)
        self.assertIn("19,3 ms</td><td>16/16</td><td>71,8 ms", html)
        self.assertIn("18,7 ms</td><td>0/16</td><td>87,5 ms", html)
        self.assertIn(html, painel.gerar())
        with self.assertRaises(ValueError):
            painel.reserva_expirada(r[1:])
        registro = next(i for i in r if i["modo"] == "confirmada" and i["caso"] == "dupla"
                        and i["dh_ms"] == "180")
        registro["entregas"] = "0"
        with self.assertRaises(ValueError):
            painel.reserva_expirada(r)

    def test_tamanho_bloco(self):
        pasta = painel.LAB / "promocao-android/matroska/bloco/tamanhos"
        dados = painel.ler(pasta / "comparacoes_regular.csv") + painel.ler(pasta / "comparacoes_alta.csv")
        html = painel.tamanho_bloco(dados)
        self.assertIn("−1327 ms · 36/36", html)
        self.assertIn("−1128 ms · 36/36", html)
        self.assertIn("+234 ms · 0/6", html)
        self.assertIn("+1618 ms · 0/6", html)
        self.assertIn(html, painel.gerar())
        for ruim in (dados[1:], dados[:-1] + dados[:1], [dict(dados[0], ordem="412")] + dados[1:]):
            with self.assertRaises(ValueError):
                painel.tamanho_bloco(ruim)

    def test_resolucao_proximo(self):
        dados = painel.ler(painel.LAB / "proximo-episodio/resolucao/resumo.csv")
        html = painel.resolucao_proximo(dados)
        self.assertIn("32 casos adicionais", html)
        self.assertIn("Mesma instalação</th><td>24</td><td>56</td><td>144</td><td>40</td><td>200</td>", html)
        self.assertIn("Sem identificação</th><td>24</td><td>24</td><td>176</td>", html)
        self.assertIn(html, painel.gerar())
        for ruim in (dados[1:], dados[:-1] + dados[:1], [dict(dados[0], sondas="231")] + dados[1:]):
            with self.assertRaises(ValueError):
                painel.resolucao_proximo(ruim)

    def test_proximo_episodio(self):
        pasta = painel.LAB / "proximo-episodio"
        rs, dados = painel.ler(pasta / "resumo.csv"), painel.ler(pasta / "casos.csv")
        consultas = painel.ler(painel.LAB / "grupo/consultas.csv")
        conteudo = painel.proximo_episodio(rs, dados, consultas)
        self.assertIn("24 aberturas da lista", conteudo)
        self.assertIn("Base 2.1</th><td>64</td><td>132</td><td>76</td><td>4</td><td>8</td>", conteudo)
        self.assertIn("Integração</th><td>144</td><td>0</td><td>120</td><td>12</td><td>0</td>", conteudo)
        self.assertIn("LG · MP4 no final</th><td>16.512</td><td>256</td>", conteudo)
        self.assertIn(conteudo, painel.gerar())
        with self.assertRaises(ValueError):
            painel.proximo_episodio(rs, dados[:-1], consultas)
        with self.assertRaises(ValueError):
            painel.proximo_episodio(rs[:-1] + rs[:1], dados, consultas)
        with self.assertRaises(ValueError):
            painel.proximo_episodio(rs, dados, [])

    def test_espera_e_escolha(self):
        casos = painel.ler(painel.LAB / "prioridade/resumo.csv")
        html = painel.prioridade_antecipada(casos)
        self.assertIn("4.064 de 24.192", html)
        self.assertIn("<td>20.128</td><td>3.512</td><td>552</td>", html)
        self.assertEqual(painel.prioridade_antecipada([]), "")
        for ruins in (casos[:-1], casos + [casos[1]], [dict(casos[0], url="-1")] + casos[1:],
                      casos[:-1] + [dict(casos[-1], combinacoes="24191", aguardaram="20127")]):
            with self.assertRaises(ValueError):
                painel.prioridade_antecipada(ruins)

    def test_link_apos_falha(self):
        dados = painel.ler(painel.LAB / "retomada-qualidade/resultados.csv")
        html = painel.retomada_resolucao(dados)
        self.assertEqual(painel.retomada_resolucao([]), "")
        self.assertIn("Continuar, sem link</th><td>2</td><td>2160p</td><td>Sim</td><td>2160p", html)
        self.assertIn("Player e sonda falharam, 4K com novo token</th><td>1</td><td>1080p</td>", html)
        self.assertIn("outra 4K disponível</th><td>2</td><td>2160p</td><td>Não</td><td>1080p", html)
        for ruins in (dados[:-1], dados + [dados[0]], [dict(dados[0], worker="0")] + dados[1:],
                      [dict(r, url_final_p="0") for r in dados]):
            with self.assertRaises(ValueError):
                painel.retomada_resolucao(ruins)

    def test_faixas(self):
        a = painel.ler(painel.FAIXAS / "escolhas_android.csv")
        m = painel.ler(painel.FAIXAS / "escolhas.csv")
        html = painel.faixas(a)
        self.assertEqual(len({r["caso"] for r in a}), 34)
        self.assertEqual(html, painel.faixas(m))
        self.assertIn("<td>25/34</td><td>24/34</td><td>15/34</td>", html)
        self.assertIn("<td>30/34</td><td>32/34</td><td>28/34</td>", html)
        self.assertIn("Dois áudios de mesmo nome", html)
        self.assertIn("<td>Principal estéreo</td><td>Principal 5.1</td>", html)
        self.assertEqual(painel.faixas([]), "")
        with self.assertRaises(ValueError):
            painel.identidade_faixas("pt51@0")

    def test_troca_de_marcadores(self):
        pasta = painel.FAIXAS / "oposicao/provas"
        for nome in ("escolhas.csv", "escolhas_android.csv"):
            base = painel.ler(painel.FAIXAS / nome)
            nova = painel.ler(pasta / "amostras" / nome)
            self.assertEqual([(r["caso"], r["248038363"]) for r in base],
                             [(r["caso"], r["4dfdf63fb"]) for r in nova])
            self.assertEqual([r["caso"] for r in nova if r["4dfdf63fb"] != r["oposicao1"]],
                             ["flags_memoria"])
        controles = painel.ler(pasta / "matriz.csv")
        self.assertEqual(Counter(r["alvo"] for r in controles), {"desktop": 61, "tpk": 62, "webos": 62})
        self.assertEqual(len({(r["alvo"], r["caso"]) for r in controles}), 185)
        dados = painel.ler(pasta / "contraprovas.csv")
        for adaptador in ("politica", "rotulo_android"):
            for troca, outra in (("2_PT", "forcada"), ("3_PT", "sdh")):
                grupo = [r for r in dados if r["troca"] == troca and r["adaptador"] == adaptador]
                self.assertTrue(all(r["mesmas_pistas"] == "1" for r in grupo))
                self.assertCountEqual([(r["versao"], r["sinal_rotacao"], r["sinal_so_flags"])
                                       for r in grupo],
                                      [("base", "forcada", "inteira"), ("nova", "inteira", outra)])

    def test_integrada_68a9(self):
        self.conferir_manifesto(painel.ROOT / "ibm-integrada-68a9",
                                "e4342037709b771743bfbfa128450256214c529c1df3e5af0773e928ceaae9be")
        antes = painel.ler("ibm-integracao/execucoes-integracao.csv")
        depois = painel.ler("ibm-integrada-68a9/execucoes-68a9eaf00.csv")
        self.assertEqual(Counter(r["revisao"] for r in depois), {"68a9eaf00": 126, "4dfdf63fb": 1})
        for grupo in (antes, depois):
            for r in grupo:
                del r["revisao"]
        self.assertEqual(antes, depois)

    def test_repeticao_da_retomada(self):
        laboratorio = painel.ROOT.parents[2] / "tools/play-lab/retomada-qualidade/resultados.csv"
        self.assertEqual((painel.ROOT / "ibm-continuar/retomada.csv").read_bytes(),
                         laboratorio.read_bytes())

    def test_compilacoes_4df(self):
        for arquivo, soma in {
            "ibm-continuar/RELATORIO.md": "524a7651c3a4433b89744305ce678883794c0dabf04113257859e9a755e0ea3d",
            "ibm-continuar/SHA256-ARM.txt": "40786ffdd7ca6199793acc5279c5ca2fa163faa2f2a1f203511ba8c3e952228d",
            "ibm-continuar/SHA256.txt": "3d6ad709856ced2caeb4575c3fa69a0991f803bad87ea700ea5fcba9970a2f89",
            "ibm-continuar/retomada.csv": "9dfd2d2b6bb5e08d9626b588a9816ae097e854a395ed955ca9e8ab8c5ca2c14c",
            "android-resolucao.txt": "b21e27b29fb3331efe8a4d758c44c505be574cb0765725880c26056a488bbd0a",
            "android-cartao.txt": "4bf8f2616ebf298273de47841652dc17b906880ba7911582653c34ea3807923c",
            "android-continuar.txt": "c121d53ae5d08ef174a46f28427eefe03c98b3cd183870d98e9da9e20deed7c8",
            "tizen-continuar/README.md": "1386fc3bcbfeb230b4e3817bc5f8bc13ebc0093e995a03382300c8bf937f80f1",
            "tizen-continuar/headers.json": "8457bb888d58f358405e78eb13a77dc3488f977485ac9ff66d08d66d77e7e278",
            "tizen-continuar/integrity.json": "b3ab8c90dfe250e223ed09acef06692661f1a1cd842e0d30e751b6a61c73398b",
            "tizen-continuar/source-check.json": "0ec740c4ab319896c680af0117013d156ec219d4751efa15b513b82adf212391",
        }.items():
            self.assertEqual(sha256((painel.ROOT / arquivo).read_bytes()).hexdigest(), soma, arquivo)

    def test_legendas_por_alvo(self):
        linhas = painel.ler("legenda-ordem.csv")
        self.assertEqual(len(linhas), 218)
        for alvo, n in (("Comum", 35), ("TPK", 37), ("webOS", 37)):
            for modo in ("normal", "asan_ubsan"):
                grupo = [r for r in linhas if r["ramo"] == alvo and r["modo"] == modo]
                self.assertEqual(len({r["caso"] for r in grupo}), n)
                self.assertEqual(sum(r["antes"] == r["esperado"] for r in grupo), 10)
                self.assertEqual(sum(r["depois"] == r["esperado"] for r in grupo), n)
                self.assertEqual({r["caso"] for r in grupo if r["medida"] == "condicao"},
                                 {"prazo", "manual", "desligar"})

    def conferir_manifesto(self, pasta, esperado):
        manifesto = (pasta / "SHA256SUMS").read_bytes()
        self.assertEqual(sha256(manifesto).hexdigest(), esperado)
        for linha in manifesto.decode().splitlines():
            soma, nome = linha.split("  ")
            self.assertEqual(soma, sha256((pasta / nome).read_bytes()).hexdigest(), nome)

    def test_cartao_ibm(self):
        self.conferir_manifesto(painel.ROOT / "ibm-cartao",
                                "1acb698c054dc0ada8712668e99e759a96d9d11ada9ee63332f83ff42b3bd887")
        # Os nomes das colunas mudaram entre os roteiros. A ordem e os valores
        # de cada cenário devem coincidir com a série de 276 casos já conferida.
        base = painel.ler(painel.LAB / "proximo-episodio/casos.csv")
        esperadas = [list(r.values())[1:-1] for r in base if r["revisao"] == "909d5dbda"]
        self.assertEqual(len(esperadas), 276)
        for rev in ("8cf", "22b", "4df"):
            dados = painel.ler("ibm-cartao/proximo-" + rev + ".csv")
            self.assertEqual([list(r.values()) for r in dados], esperadas)
        diag = painel.ler("ibm-cartao/cartao-diagnostico.csv")
        esperado = {"aa40147a8": ("1", "1", "4"), "8cfdecc69": ("-1", "0", "3"),
                    "22b150cc8": ("-1", "1", "4")}
        for alvo in ("linux", "android"):
            atuais = [r for r in diag if r["plataforma"] == alvo and r["teste"] == "atualizado"]
            atual = [(r["produto"], (r["proxima_vod"], r["tem_proxima"], r["botoes"]))
                     for r in atuais if r["indice"] == "0" and r["acao"] == "10"]
            self.assertCountEqual(atual, esperado.items())
        bateria = painel.ler("ibm-cartao/bateria.csv")
        for rev in ("22b150cc8", "4dfdf63fb"):
            alvos = [(r["modo"], r["valor"]) for r in bateria
                     if r["produto"] == rev and r["prova"] == "farol_cartao"]
            self.assertCountEqual(alvos, [("gcc", "2"), ("clang", "2")])

    def test_audio_ibm(self):
        self.conferir_manifesto(painel.ROOT / "ibm-audio",
                                "7c25f0e8ca07f3611a218e7cb9d7d15b532b1434773cd98acb3fb693ec0b67ba")
        resultados = painel.ler("ibm-audio/execucoes-audio.csv")
        self.assertEqual(Counter(r["retorno"] for r in resultados), {"1": 6, "0": 44})
        for modo in ("normal", "asan-ubsan-lsan"):
            lote = [r for r in resultados if r["modo"] == modo]
            self.assertEqual(len(lote), 25)
            erros = {r["etapa"]: (r["falhas"], r["verificacoes"]) for r in lote if r["retorno"] == "1"}
            self.assertEqual(erros, {"controle-manual": ("2", "43"), "controle-automatico": ("6", "62"),
                                      "controle-rotulo": ("2", "21")})

    def test_integracao_ibm(self):
        self.conferir_manifesto(painel.ROOT / "ibm-integracao",
                                "d4992f0c556278fcaad6738da7c610ac0c51fcad48a6d96462b8bf4862e42406")
        linhas = painel.ler("ibm-integracao/execucoes-integracao.csv")
        self.assertEqual(Counter(r["modo"] for r in linhas), {"normal": 62, "asan-ubsan": 62, "tsan": 3})
        self.assertEqual({r["retorno"] for r in linhas}, {"0"})
        controles = painel.ler("ibm-integracao/webos-controles.csv")
        self.assertEqual(len(controles), 8)
        for modo in ("normal", "asan-ubsan"):
            grupo = [r for r in linhas if r["modo"] == modo]
            self.assertEqual(sum(r["grupo"] == "play" for r in grupo), 31)
            self.assertEqual(sum(r["grupo"] == "webos" for r in grupo), 6)
            self.assertEqual([(r["casos_app"], r["casos_hls"]) for r in grupo
                              if r["roteiro"] == "troca_fonte_app"], [("16", "4")])
            for nome, n in (("dvaudio_dts_dv_lg", "8"), ("video_buffer_test_osd", "5")):
                self.assertEqual({r["revisao"]: (r["retorno"], r["simbolos_ausentes"])
                                  for r in controles if r["modo"] == modo and r["roteiro"] == nome},
                                 {"248038363": ("1", n), "7c56df9cd": ("0", "0")})

    def test_controle_independente_ibm(self):
        pasta = painel.ROOT / "ibm-validacao"
        self.conferir_manifesto(pasta, "089e3a6a5944d739a296b45486308a600acc0a8c6500db7a4325d1f9653d20a7")
        for nome, n in (("play-31", 31), ("play-tsan", 3), ("gestos-12", 12)):
            linhas = (pasta / f"{nome}.txt").read_text().splitlines()
            self.assertEqual(len(set(linhas)), n)
            self.assertTrue(all(linha.endswith(" 0") for linha in linhas))
        for rev, passa in (("8607a675d", 16), ("109b50a74", 22)):
            linhas = (pasta / f"okprimario-{rev}.txt").read_text().splitlines()
            self.assertEqual(Counter(l.split()[0] for l in linhas),
                             Counter(TPK=1, TPK40=1, PASS=passa, FAIL=22-passa))
        dados = painel.ler("ibm-validacao/ibm-integracao-b266012ce.csv")
        publicados = painel.ler("ibm-integracao.csv")
        self.assertEqual(dados, [r for r in publicados if r["revisao"] == "b266012ce"])

    def test_primeira_fonte(self):
        dados = painel.ler("ibm-integracao.csv")
        pares = defaultdict(dict)
        for r in dados:
            self.assertEqual(int(r["bytes_iguais"]), 3840 * 2160 * 3 // 2)
            self.assertEqual(int(r["ffmpeg_ate_quadro_ms"]),
                             int(r["ffmpeg_ate_4kib_ms"]) + int(r["restante_yuv_ms"]))
            par = pares[r["revisao"], r["par"]]
            self.assertNotIn(r["modo"], par)
            par[r["modo"]] = r
        self.assertEqual(len(pares), 15)
        for par in pares.values():
            self.assertEqual(set(par), {"completo", "antecipado"})
            delta = int(par["completo"]["busca_ate_quadro_ms"]) - int(par["antecipado"]["busca_ate_quadro_ms"])
            for r in par.values():
                self.assertEqual(delta, int(r["economia_pareada_ms"]))
        trecho = painel.primeira_fonte(dados)
        for tempo in ("1,651 s", "3,177 s", "1,505 s"):
            self.assertIn(tempo, trecho)

    def test_playlist_hls(self):
        dados = painel.ler("hls-casos.csv")
        self.assertEqual(len(dados), 12)
        self.assertEqual([(r["versao"], r["rota"], r["caso"]) for r in dados if r["resultado"] == "falhou"],
                         [("antes", "addons", "hls_imagem")])
        bloco = painel.playlist_hls(dados)
        self.assertIn("Já exibiu imagem</td><td>1</td><td>0</td><td>0", bloco)
        self.assertEqual(bloco.count("Ainda sem imagem</td><td>1</td><td>1</td><td>1"), 2)
        self.assertIn("—", painel.playlist_hls(dados[:-1]))

    def test_troca_automatica(self):
        casos = painel.ler("vod-matriz-casos.csv")
        filas = painel.ler("vod-matriz-filas.csv")
        self.assertEqual(sorted(int(r["id"]) for r in casos + filas), list(range(128)))
        originais = [r for r in casos if r["serie"] == "original"]
        self.assertEqual((len(casos), len(originais), len(filas)), (96, 48, 32))
        self.assertEqual(sum(r["base_perda"] == "1" for r in originais), 18)
        self.assertEqual(sum(r["base_perda"] == "1" and r["base_prazo_ms"] == "15000"
                             for r in originais), 8)
        self.assertEqual(sum(r["prazo_ms"] == "15000" for r in originais), 0)
        for r in casos:
            self.assertEqual(r["perda"], "0" if r["destino"] else "")
        esperadas = {int(i): (r["classe"], r["motivo"])
                     for r in painel.ler("vod-matriz-recusas.csv") for i in r["ids"].split(",")}
        self.assertEqual(len(esperadas), 46)
        self.assertEqual(esperadas, {int(r["id"]): (r["classe_recusa"], r["motivo_recusa"])
                                    for r in casos if not r["destino"]})
        self.assertEqual(Counter(r["apos_erro_na_mesma_sessao"] for r in casos),
                         {"": 82, "sem_destino": 12, "fonte_1": 2})
        self.assertEqual([r["id"] for r in casos if r["apos_erro_na_mesma_sessao"] == "fonte_1"],
                         ["85", "87"])
        for r in painel.ler("vod-matriz-prazos.csv"):
            grupo = [c for c in casos if c["serie"] == r["serie"] and c["prazo_ms"] == r["prazo_ms"]]
            self.assertEqual((len(grupo), sum(bool(c["destino"]) for c in grupo)),
                             (int(r["casos"]), int(r["com_destino"])))
        curtas = [r for r in filas if r["motivo"] == "curta"]
        self.assertEqual(len(curtas), 16)
        self.assertTrue(all((r["sondas"], r["destino"], r["estado_c"]) == ("2", "3", "sem_sonda")
                            for r in curtas))
        self.assertIn("16 de 16", painel.reservas(casos, filas))

    def test_ausencia_e_formato(self):
        for v in ("inf", "-1", "NaN", "?", "", None):
            self.assertIsNone(painel.valor({"t": v}, "t"))
        self.assertEqual(painel.med([{"t": ""}, {"t": 0}, {"t": 1}], "t"), 0.5)
        self.assertIsNone(painel.med([], "t"))
        linha = painel.ler("tcl-aberturas.csv")[0]
        self.assertTrue(painel.tcl_ok(linha))
        for campo, valor in (("estado", "sem_quadro_20s"), ("apresentacao_ms", ""),
                             ("canais", "2"), ("hdr", "hdr10"), ("tamanho", "1280x720")):
            self.assertFalse(painel.tcl_ok({**linha, campo: valor}))

    def test_cliques_android(self):
        dados = painel.ler("tcl-aberturas.csv")
        self.assertEqual(len({r["ensaio"] for r in dados}), 182)
        self.assertEqual(Counter(r["estado"] for r in dados),
                         {"ok": 180, "tecla_ambigua": 1, "sem_quadro_20s": 1})
        self.assertEqual(sum(map(painel.tcl_ok, dados)), 180)
        pilotos = painel.ler("tcl-pilotos.csv")
        self.assertEqual((len(pilotos), sum(r["estado"] == "ok" for r in pilotos)), (28, 22))
        for r in filter(painel.tcl_ok, dados):
            self.assertAlmostEqual(float(r["segunda_ms"]) - float(r["apresentacao_ms"]),
                                   float(r["intervalo_ms"]), delta=0.11)
        for v, total, ok, rapidas in (("A", 27, 25, 8), ("G", 30, 30, 10)):
            bloco = [r for r in dados if r["serie"] == painel.TCL[v]]
            validas = list(filter(painel.tcl_ok, bloco))
            self.assertEqual((len(bloco), len(validas)), (total, ok))
            self.assertEqual(sum(float(r["apresentacao_ms"]) <= 2000 for r in validas), rapidas)
        visual = painel.ler("tcl-visual.csv")
        self.assertEqual(len(visual), 31)
        self.assertEqual(sum(r["estado_camada"] in ("ok", "sem_sequencia") for r in visual), 22)
        for r in visual:
            self.assertTrue(painel.visual_ok(r))
            self.assertLessEqual(int(r["ultimo_negativo_ms"]), int(r["primeira_cena_ms"]))
            self.assertLessEqual(int(r["anterior_nitido_ms"]), int(r["cena_nitida_ms"]))
        texto = painel.destaque(dados, visual)
        self.assertIn("687 ms antes", texto)
        self.assertIn("167 ms depois", texto)
        self.assertNotIn("167 ms", painel.destaque(dados, []))
        meta = painel.ate_dois_segundos(dados, visual)
        self.assertIn("<td>0/6</td><td>0/6</td><td>0/3</td><td>0/3</td>", meta)
        self.assertIn("<td>0/10</td><td>0/12</td><td>—</td><td>—</td>", meta)
        self.assertIn("<td>8/11</td><td>10/12</td><td>1/2</td><td>3/3</td>", meta)
        self.assertEqual(Counter(r["resultado"] for r in painel.ler("tcl-sintel.csv")),
                         {"4k": 6, "queda_1080p": 6, "sem_comparacao": 1})

    def test_volta_com_e_sem_espera(self):
        dados = painel.ler("tcl-aberturas.csv")
        html = painel.tcl_antes_do_ok(dados)
        self.assertEqual(painel.tcl_antes_do_ok([]), "")
        self.assertIn("G</th><td>12/12</td><td>+5231 ms</td><td>−2498 ms</td><td>+2612 ms</td><td>11/12", html)
        self.assertIn("A</th><td>9/11</td><td>+5124 ms</td><td>−3067 ms</td><td>+2091 ms</td><td>9/9", html)
        self.assertEqual(html.count("<td>QW</td>"), 11)
        self.assertEqual(html.count("<td>WQ</td>"), 10)
        self.assertNotIn("PAW26", html)
        self.assertNotIn("PAW31", html)
        campos = {r["ensaio"]: r for r in dados}
        q, w = campos["PGQ11"], campos["PGW11"]
        dupla = [q, w]
        self.assertEqual(painel.tcl_antes_do_ok(dupla), painel.tcl_antes_do_ok([w, q]))
        self.assertEqual(painel.tcl_pares_espera([q, dict(w, espera_ms="")], "G"), (1, []))
        self.assertEqual(painel.tcl_pares_espera([q, dict(w, lote="9")], "G"), (2, []))
        with self.assertRaises(ValueError):
            painel.tcl_pares_espera(dupla + [q], "G")
        with self.assertRaises(ValueError):
            painel.tcl_pares_espera([q, dict(w, ensaio="PGW12")], "G")

    def test_reserva_tcl(self):
        dados = painel.ler("tcl-aberturas.csv")
        grupo = [r for r in dados if r["serie"] == painel.TCL["G"]]
        html = painel.reserva_tcl(dados)
        self.assertEqual(html, painel.reserva_tcl(grupo))
        self.assertEqual(Counter((r["preparo"], r["buffer_ms"]) for r in grupo),
                         {("sem_sinal", ""): 9, ("adotado", "0"): 11, ("adotado", "5760"): 10})
        self.assertTrue(all(r["gesto"] == "W" for r in grupo if r["buffer_ms"] == "5760"))
        for texto in ("0/9", "0/11", "10/10", "5,760 s", "3,099 s", "1,005 s", "0,750 s"):
            self.assertIn(texto, html)
        com = next(r for r in grupo if r["buffer_ms"] == "5760")
        self.assertIn("Reserva desconhecida", painel.reserva_tcl([{**com, "buffer_ms": ""}]))
        self.assertIn("0/1", painel.reserva_tcl([{**com, "apresentacao_ms": ""}]))
        self.assertFalse(painel.reserva_tcl([]))

    def test_contadores_4k(self):
        midia = {r["arquivo"]: r for r in painel.ler("tcl-midia-local.csv")}
        for nome in ("hash_video", "hash_audio"):
            self.assertEqual(midia["avc.mkv"][nome], midia["avc.mp4"][nome])
        self.assertEqual(int(midia["avc.mkv"]["tamanho"]), 68302716)
        for arquivo, total, entregues, erros in (("local", 16, 12635, 0), ("loopback", 6, 4735, 0),
                                                 ("loopback-v3", 6, 3157, 2)):
            grupos = defaultdict(list)
            for r in painel.ler(f"tcl-4k-{arquivo}.csv"):
                grupos[r["n"]].append(r)
            self.assertEqual(len(grupos), total)
            fim = [g[-1] for g in grupos.values()]
            self.assertEqual(sum(r["outcome"] == "error" for r in fim), erros)
            self.assertEqual(sum(int(r["rendered"]) for r in fim if r["outcome"] == "sample"), entregues)
            for grupo in grupos.values():
                ultimo = grupo[-1]
                if ultimo["outcome"] == "error":
                    self.assertEqual((arquivo, len(grupo), ultimo["case"]), ("loopback-v3", 1, "default_loop"))
                    self.assertIsNone(painel.valor(ultimo, "rendered"))
                    continue
                self.assertEqual([r["sec"] for r in grupo], ["5", "10", "15", "20", "25", "30", "fim"])
                for r in grupo:
                    self.assertEqual((r["width"], r["height"]), ("3840", "2160"))
                    for k in ("drop_input", "drop_key", "dropped", "stalls", "pauses"):
                        self.assertEqual(int(r[k]), 0)
                if arquivo == "loopback":
                    self.assertEqual(int(ultimo["read_bytes"]), 68303668)
                    self.assertEqual(ultimo["requests"], ultimo["range206"])
        logico = painel.ler("tcl-laboratorio-4k.csv")
        self.assertEqual(len(logico), 48)
        self.assertIn("<b>0/12</b> tentativas e o corrigido em <b>12/12</b>", painel.laboratorio())
        for r in logico:
            erro = {"before_echo_start": "range", "before_echo_direct": "timeout"}
            esperado = erro.get(r["caso"], "sample") if r["controle"] == "virtual" else "sample"
            self.assertEqual(r["resultado"], esperado)

    def test_tempo_por_etapa(self):
        entradas = [r for r in painel.ler("tizen-trials.csv") if r["group"] == "main"]
        html = painel.fases_tizen(entradas)
        for tempo in ("5,576 s","2,216 s","5,295 s","5,827 s","4,035 s","0,117 s","3/8"):
            self.assertIn(tempo, html)
        self.assertEqual(html.count('class="decompoe"'),4)
        self.assertFalse(painel.fases_tizen([]))
        pronta = next(r for r in entradas if r["scenario"] == "E" and r["build"] == "X"
                      and float(r["ok_high"]) < 2000)
        incerta = painel.fases_tizen([{**pronta,"ok_high":"2100"}])
        self.assertIn("<td>0/1</td><td>1</td>",incerta)
        self.assertFalse(painel.fases_tizen([{**pronta,"ok_prepared":"-1"}]))

    def test_tizen_integracao(self):
        dados = painel.ler("tizen-integracao/tizen-pares.csv")
        self.assertEqual(len(dados), 32)
        self.assertTrue(all(map(painel.tizen_integrado_ok, dados)))
        self.assertEqual(Counter((r["scenario"], r["arm"], r["sequence"]) for r in dados),
                         {(c, a, s): 4 for c in "EL" for a in "RI" for s in ("RI", "IR")})
        html = painel.tizen_pares(dados)
        for duracao in ("5,371 s", "1,927 s", "5,336 s", "5,463 s", "−3362 ms", "+100 ms", "+224 ms"):
            self.assertIn(duracao, html)
        self.assertIn("Prioridade pronta · I</th><td>8/8</td><td>0,006 s</td><td>5/8</td><td>0", html)
        self.assertEqual(painel.tizen_pares([]), "")
        for campo, errado in (("scenario", "Y"), ("fonte_esperada", "2"), ("servida", "2"),
                              ("movimento_ok", "0"), ("largura", "1920"), ("ok_imagem_max_ms", "0"),
                              ("ok_imagem_ms", "inf"), ("gesto_ok", "0")):
            self.assertFalse(painel.tizen_integrado_ok(dict(dados[0], **{campo: errado})), campo)
        with self.assertRaises(ValueError):
            painel.tizen_pares(dados + [dados[0]])
        with self.assertRaises(ValueError):
            painel.tizen_pares([dict(dados[0], sequence="IR")] + dados[1:])
        # Se um lado falha, a mediana perde o par e os dois cliques ficam no denominador.
        parcial = painel.tizen_pares([dict(dados[0], movimento_ok="0")] + dados[1:])
        self.assertEqual(parcial.count('title="Válidas sobre registradas">7/8'), 2)
        self.assertIn("Prioridade pronta · I</th><td>7/7", parcial)

    def test_resumo_aparelhos(self):
        grav = painel.ler("tcl-visual.csv")
        lg = painel.ler("lg-curtas.csv")
        tpk = painel.ler("tizen-estabilidade-rj/tizen-estabilidade-rj.csv")
        resumo = painel.resumo_aparelhos(grav, lg, tpk)
        atual = painel.ler("tizen-estabilidade-uk/tizen-estabilidade-uk.csv")
        destaque = painel.resumo_aparelhos(grav, lg, atual, "UK")
        self.assertIn(destaque, painel.gerar())
        for s in ("1,246 s", "1,415 s", "5,199 s", "1,413 s"):
            self.assertIn("<strong>" + s + "</strong>", destaque)
        self.assertEqual(destaque.count("12/12 em até 2 s"), 2)
        self.assertEqual(destaque.count("8/8 em até 2 s"), 1)
        self.assertEqual(destaque.count("0/8 em até 2 s"), 1)
        for s in ("3,831 s", "3,998 s", "16,230–17,470 s", "10,660–12,100 s"):
            self.assertIn("<strong>" + s + "</strong>", resumo)
        self.assertEqual(resumo.count("0/3 em até 2 s"), 2)
        self.assertEqual(resumo.count("0/6 em até 2 s"), 2)
        self.assertEqual(resumo.count("em até 2 s"), 8)
        for s in ("1,842 s", "2,055 s", "5,966 s", "1,840 s"):
            self.assertIn("<strong>" + s + "</strong>", resumo)
        for dentro in ("5/8", "3–4/8", "0/8", "6/8"):
            self.assertEqual(resumo.count(dentro + " em até 2 s"), 1)
        sem_par = painel.resumo_aparelhos(grav, lg, tpk[:1])
        self.assertEqual(sem_par.count("<strong>—</strong>"), 4)
        self.assertIn("0/1 em até 2 s", sem_par)

    def test_tizen_uk(self):
        dados = painel.ler("tizen-estabilidade-uk/tizen-estabilidade-uk.csv")
        prazos = painel.ler("tizen-estabilidade-uk/tizen-estabilidade-uk-prazos.csv")
        html = painel.tizen_continuidade(dados, prazos, "UK")
        self.assertIn(html, painel.gerar())
        self.assertEqual(len(dados), 40)
        self.assertTrue(all(map(painel.tizen_abertura, dados)))
        self.assertEqual({r["id"] for r in dados if not painel.tizen_estavel(r)}, {"KDY03", "KEY05", "UDY12"})
        for nome, contagens in [
            ("Configuração padrão · U", ("12/12", "12/12", "11/12", "11/12")),
            ("Configuração padrão · K", ("12/12", "12/12", "11/12", "11/12")),
            ("Prioridade pronta · U", ("8/8", "0/8", "8/8", "0/8")),
            ("Prioridade pronta · K", ("8/8", "8/8", "7/8", "7/8")),
        ]:
            self.assertIn(nome + "</th>" + "".join("<td>" + v + "</td>" for v in contagens), html)
        for c, n in (("D", 12), ("E", 8)):
            grupo, total, bons = painel.tizen_grupo(dados, c, painel.tizen_abertura, "UK")
            self.assertEqual((total, len(bons)), (n, n))
            self.assertEqual(Counter(x["sequence"] for x in grupo), {"UK": n, "KU": n})
        for x in ("+169 ms", "−3825 ms", "Comparar prazos e ordem de execução nos 40 cliques"):
            self.assertIn(x, html)
        for lote in (dados[:-1], dados[:-1] + dados[:1], [dict(dados[0], altura="1080")] + dados[1:],
                     [dict(dados[0], gesto_integro="0")] + dados[1:], [dict(dados[0], pair="DY09")] + dados[1:]):
            with self.assertRaises(ValueError):
                painel.tizen_continuidade(lote, prazos, "UK")
        with self.assertRaises(ValueError):
            painel.tizen_continuidade(dados, [dict(prazos[0], estavel_30s_min="99")] + prazos[1:], "UK")
        with self.assertRaises(ValueError):
            painel.tizen_continuidade(dados, prazos, "RJ")

    def test_tizen_medicao_da_camada_uk(self):
        dados = painel.ler("tizen-estabilidade-uk/tizen-estabilidade-uk.csv")
        etapas = painel.tizen_etapas_uk(dados)
        self.assertIn(etapas, painel.gerar())
        self.assertIn("U liberou por prazo inválido</th><td>6/12</td><td>4</td><td>+331 ms</td><td>+253 ms", etapas)
        self.assertIn("U liberou por posição</th><td>6/12</td><td>2</td><td>+78 ms</td><td>+121 ms", etapas)
        self.assertEqual(dados[0]["id"], "UDY01")
        self.assertEqual(dados[0]["espera_contador_ms"], "0")
        for campo, errado in (("disparo_antes_prazo", "0"), ("camada_motivo", "1"), ("tpk_preparo_ms", "-10"),
                              ("comparacao_contador_ms", "3001"), ("ajuste_contador_ms", "0"),
                              ("espera_contador_ms", "-1"), ("tpk_inicio_camada_ms", "")):
            with self.assertRaises(ValueError, msg=campo):
                painel.tizen_etapas_uk([dict(dados[0], **{campo: errado})] + dados[1:])

    def test_tizen_continuidade(self):
        dados = painel.ler("tizen-estabilidade-rj/tizen-estabilidade-rj.csv")
        prazos = painel.ler("tizen-estabilidade-rj/tizen-estabilidade-rj-prazos.csv")
        html = painel.tizen_continuidade(dados, prazos)
        self.assertIn(html, painel.gerar())
        for nome, contagens in [
            ("Configuração padrão · R", ("8/8", "5/8", "7/8", "4/8")),
            ("Configuração padrão · J", ("8/8", "3–4/8", "6/8", "3–4/8")),
            ("Prioridade pronta · R", ("7/8", "0/8", "7/8", "0/8")),
            ("Prioridade pronta · J", ("8/8", "6/8", "8/8", "6/8")),
        ]:
            self.assertIn(nome + "</th>" + "".join("<td>" + v + "</td>" for v in contagens), html)
        self.assertEqual(len(dados), 32)
        for c in "DE":
            grupo, total, bons = painel.tizen_grupo(dados, c, painel.tizen_abertura, "RJ")
            self.assertEqual(total, 8)
            self.assertEqual(Counter(x["sequence"] for x in grupo), {"RJ": 8, "JR": 8})
            for v in "RJ":
                lado = [r for r in grupo if r["arm"] == v]
                self.assertEqual(len(lado), 8)
                self.assertTrue(all(html.count('scope="row">' + r["id"] + '</th>') == 1 for r in lado))
        corrompida = dict(dados[0], pc_max_ms="-5", principal="1")
        sem_emenda = dict(dados[0], depois_emenda_ms="19800", estavel_30s="1")
        prazo_errado = dict(prazos[0], principal_min="20")
        for lote in (dados[:-1], dados[:-1] + dados[:1], [corrompida] + dados[1:], [sem_emenda] + dados[1:]):
            with self.assertRaises(ValueError):
                painel.tizen_continuidade(lote, prazos)
        for lista in (prazos[:-1], prazos[:-1] + prazos[:1], [prazo_errado] + prazos[1:]):
            with self.assertRaises(ValueError):
                painel.tizen_continuidade(dados, lista)

    def test_tizen_limites_30s(self):
        # Casos artificiais, separados dos registros de aparelho.
        caso = dict(scenario="D", arm="J", mode="24", recuperacao_esperada="0", recuperacao="0",
                    complementos="0", provedores_consultados="2", selecionada="1", servida="1",
                    acao="Play", ramo="Play", gesto_integro="1", press_sdl="1", solta_sdl="1",
                    repeat_sdl="0", principal="1", imagem="1", estado="ok", faixa_pixels="8",
                    contador_pixels="2", largura="3840", altura="2160", fps="24", video="h264", audio="2|aac",
                    pc_min_ms="1930", pc_imagem_ms="1965", pc_max_ms="2000", estavel_30s="1", continuidade="ok",
                    capturas_apos="61", inicios="1", sem_padrao="0", pausa="0", erro="0", fim="0", preso="0",
                    recuos="0", duracao_tela_ms="30000", janela_relogio_ms="30000", avanco_ms="29000",
                    max_lacuna_tela_ms="1000", max_lacuna_relogio_ms="1000", estatico_ms="999.9", imovel_ms="0",
                    antes_emenda_ms="19980", depois_emenda_ms="20000")
        incerto = dict(caso, pc_max_ms="2000.1")
        falha = dict(caso, principal="0", imagem="0", estado="imagem", pc_max_ms="")
        pausa = dict(caso, pausa="1", estavel_30s="0", continuidade="eventos")
        self.assertTrue(painel.tizen_estavel(caso))
        self.assertTrue(painel.tizen_abertura(pausa))
        self.assertFalse(painel.tizen_estavel(pausa))
        self.assertEqual(painel.tizen_meta([caso, incerto, falha, pausa], 2000), (2, 3, 1, 2))
        self.assertEqual(painel.tizen_intervalo((1, 2), 4), "1–2/4")
        for k, valor in (("mode", "22"), ("arm", "I"), ("acao", "Fontes"), ("ramo", "Fontes"),
                         ("gesto_integro", "0"), ("repeat_sdl", "1"), ("servida", "2"), ("audio", "1|ac3"),
                         ("largura", "1920"), ("pc_min_ms", "1966"), ("imagem", "0")):
            self.assertFalse(painel.tizen_abertura(dict(caso, **{k: valor})), k)
        for k, valor in (("recuos", "1"), ("estatico_ms", "1000"), ("inicios", "2"), ("erro", "1"),
                         ("imovel_ms", "1000"), ("capturas_apos", "60"), ("max_lacuna_tela_ms", "1001"),
                         ("max_lacuna_relogio_ms", "1001"), ("janela_relogio_ms", "29999"),
                         ("avanco_ms", "28999"), ("antes_emenda_ms", "20000"), ("depois_emenda_ms", "19999"),
                         ("duracao_tela_ms", ""), ("sem_padrao", "1")):
            self.assertFalse(painel.tizen_estavel(dict(caso, **{k: valor})), k)

    def test_tizen_padrao_e_fonte_unica(self):
        dados = painel.ler("tizen-padrao/tizen-controles.csv")
        self.assertEqual(Counter((r["scenario"], r["arm"], r["sequence"]) for r in dados),
                         {(c, a, s): 4 for c in "SD" for a in "RI" for s in ("RI", "IR")})
        self.assertEqual([r["id"] for r in dados if not painel.tizen_controle_ok(r)], ["ID04"])
        html = painel.tizen_controles(dados)
        for linha in ("Configuração padrão · R</th><td>8/8</td><td>5/8",
                      "Configuração padrão · I</th><td>7/8</td><td>0/8",
                      "Uma fonte 4K · R</th><td>8/8</td><td>0/8",
                      "Uma fonte 4K · I</th><td>8/8</td><td>2/8",
                      "ID04</th><td>RI</td><td>Sem imagem", "+679 ms", "−341 ms"):
            self.assertIn(linha, html)
        self.assertEqual(painel.tizen_controles([]), "")
        for campo, erro in (("scenario", "Z"), ("faixa_pixels", "0"), ("servida", "2"),
                            ("contador_pixels", ""), ("largura", "1920"), ("pc_max_ms", "1"),
                            ("pc_imagem_ms", "nan"), ("recuperacao", "0"), ("principal", "0")):
            self.assertFalse(painel.tizen_controle_ok(dict(dados[0], **{campo: erro})), campo)
        with self.assertRaises(ValueError):
            painel.tizen_controles(dados + [dados[0]])
        with self.assertRaises(ValueError):
            painel.tizen_controles([dict(dados[0], sequence="IR")] + dados[1:])
        self.assertEqual(painel.tizen_prazo([{"a": "1900", "b": "2000"}, {"a": "2000", "b": "2001"},
                                             {"a": "2001", "b": "2050"}], "a", "b"), (1, 1))
        with self.assertRaises(ValueError):
            painel.tizen_prazo([{"a": "1950", "b": "0"}], "a", "b")

    def test_tizen_gesto_aplicado(self):
        dados = painel.ler("tizen-integracao/gesto-aplicado/tizen-gesto-ok.csv")
        html = painel.tizen_acao_aplicada(dados)
        self.assertEqual(painel.tizen_acao_aplicada([]), "")
        self.assertIn("11/12 acertos", html)
        self.assertIn("V10EH</th><td>1,103 s</td><td>0,535 s</td><td>0,453 s</td><td>Fontes</td><td>Play", html)
        self.assertIn("Longo</th><td>950 ms</td><td>Fontes</td><td>3/3</td><td>2/3", html)
        self.assertIn("Curto</th><td>950 ms</td><td>Play</td><td>0/3</td><td>3/3", html)

    def test_gesto_tizen(self):
        dados = painel.ler("tizen-gestos/tizen-gestos.csv")
        html = painel.gesto_tizen(dados)
        self.assertEqual(len(dados), 56)
        for s in ("47/48", "48/48", "7/8", "1,033 s", "0,695 s", "G48EH", "G49LC"):
            self.assertIn(s, html)
        self.assertNotIn("G28EC", html)
        self.assertEqual(html.count("7/8"), 2)
        self.assertEqual(painel.gesto_tizen([]), "")
        faltou = [{**r, "tela": ""} if r["id"] == "G28EC" else r for r in dados]
        self.assertIn("46/48", painel.gesto_tizen(faltou))
        controles = painel.ler("tizen-controle/tizen-controle.csv")
        self.assertEqual(len(controles), 12)
        self.assertEqual(sum(painel.acerto_gesto(r, "obtido") for r in controles), 7)
        self.assertEqual(sum(painel.acerto_gesto(r, "sombra_acao") for r in controles), 11)
        self.assertIn("0/3</td><td>3/3", painel.gesto_tizen(dados, controles))

    def test_relogio_tizen(self):
        entradas = painel.ler("tizen-gatilho.csv")
        html = painel.relogio(entradas)
        self.assertEqual(html, painel.relogio([r for r in entradas if r["group"] == "main"]))
        for esperado in ("30/32", "7/15", "0/15", "PEr8", "TEr3", "2,505 s", "1,656 s",
                         "+167 ms", "−149 ms", "5,842 s", "5,688 s", "2,095 s", "2,056 s"):
            self.assertIn(esperado, html)
        self.assertNotIn("30/32", painel.relogio([{**r,"quality":"0"} if r["tag"] == "TEr1"
                                                  else r for r in entradas]))
        self.assertNotIn("30/32", painel.relogio([]))

    def test_lg_inicio(self):
        curtas, longas, sondas = (painel.ler("lg-" + nome + ".csv") for nome in ("curtas", "longas", "inicio"))
        html = painel.lg_etapas(curtas, longas, sondas)
        for trecho in ("2 a 7 ms", "6,436 s", "zero bytes em 18", "2,997 s", "3,044 s", "8,941 s"):
            self.assertIn(trecho, html)
        primeira = next(r for r in sondas if r["rodada"] == "B-Sintel-R1")
        for campo, valor in (("qoe_parada_ms", ""), ("qoe_carga_ms", "9000"),
                             ("sonda_bytes", "4"), ("load_completed_ms", "1"), ("qoe_estimado_ms", "2")):
            with self.assertRaises(ValueError):
                painel.lg_inicio(curtas, longas, [dict(r, **{campo: valor}) if r == primeira else r for r in sondas])
        for incompletas in (sondas[:-1], sondas + [primeira]):
            with self.assertRaises(ValueError):
                painel.lg_inicio(curtas, longas, incompletas)

    def test_lg_espera(self):
        curtas, longas = painel.ler("lg-curtas.csv"), painel.ler("lg-longas.csv")
        html = painel.lg_etapas(curtas, longas)
        self.assertEqual(painel.lg_etapas([], []), "")
        self.assertIn("7 de 8 pausas", html)
        self.assertIn("2,509 s</td><td>0,591 s", html)
        self.assertIn("1,805 s</td><td>0,554 s", html)
        self.assertIn("A-L1</th><td>4K</td><td>0,530–0,550 s</td><td>3,760 s", html)
        self.assertEqual(html.count("<td>1080p</td>"), 3)
        self.assertIn("≥ 8,232 s", html)
        self.assertIn("Em curso", html)
        for coluna in ("quadro_app_ms", "reserva_segunda_espera_s"):
            with self.assertRaises(ValueError):
                painel.lg_etapas([dict(curtas[0], **{coluna: ""})] + curtas[1:], longas)
        for erro in ({"altura": "1080"}, {"ok_ate_resposta_max_ms": "0"}):
            with self.assertRaises(ValueError):
                painel.lg_etapas(curtas, [dict(r, **erro) if r["resultado"] == "video_4K" else r for r in longas])

    def test_outras_plataformas(self):
        lg = painel.ler("lg-curtas.csv")
        self.assertEqual(len(lg), 14)
        self.assertEqual(sum(painel.credito(r)[1] == inf for r in lg), 1)
        for v, limites in (("A", (16230, 17470)), ("B", (10660, 12100))):
            bloco = [r for r in lg if r["versao"] == v and r["entrada"] == "Continue"]
            self.assertEqual(sum(map(painel.lg_ok, bloco)), 6)
            self.assertEqual(painel.med_credito(bloco), limites)
            self.assertEqual(sum(float(r["segunda_espera_ms"] or 0) > 0 or
                                 r["segunda_espera_censurada"] == "1" for r in bloco), 4)
        tizen = [r for r in painel.ler("tizen-trials.csv") if r["group"] == "main"]
        self.assertEqual(Counter(r["scenario"] for r in tizen), {"E": 16, "L": 8, "S": 8, "D": 8, "F": 8})
        self.assertTrue(all(map(painel.tizen_ok, tizen)))
        tardia = next(r for r in tizen if r["scenario"] == "L")
        self.assertFalse(painel.tizen_ok({**tardia, "selected": "1"}))
        self.assertFalse(painel.tizen_ok({**tardia, "moved": "0"}))


if __name__ == "__main__":
    main()
