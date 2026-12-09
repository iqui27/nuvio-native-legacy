// Ver homefil.c.
#ifndef NV_HOMEFIL_H
#define NV_HOMEFIL_H
#include "colecoes.h"
#include "dados.h"
#include "fileiras.h"

// --- "vistos ocultos" por fileira (#366) --------------------------------------
#define OV_MAX 128
int      ov_ativa(const char *chave);
int      ov_alternar(const char *chave);      // devolve o estado NOVO
unsigned ov_revisao(void);
void     ov_definir_perfil(int perfil);
void     ov_esquecer(void);
// Chamado dentro do lote de reconciliacao; o callback persiste o override junto aos demais arquivos.
int ov_reconciliar_lote(int perfil, const FilRemapeamento *mapas, int n,
                        DadosPersistir persistir, void *contexto);

// --- colecao fixada: vira fileira propria -------------------------------------
// Chave da fileira de uma pasta fixada: "colpin_<id qualificado>".
#define CF_MAX 16
#define CF_PREFIXO "colpin_"
#define CF_CONTA_ESC "conta:"
#define CF_ID_MAX (sizeof ((ColFolder *)0)->id + sizeof CF_CONTA_ESC - 1)
int cf_pasta_de_kit(const ColFolder *pasta);
int cf_pin_id_pasta(const ColFolder *pasta, char *dst, size_t tam);
int cf_chave_pasta(const ColFolder *pasta, char *dst, size_t tam);
void cf_decodificar_pin_id(const char *pinId, const char **idOut, int *ehKitOut);
// Na leitura legada, um ID cru presente no arquivo tem precedencia.
const ColFolder *cf_buscar_pasta(const char *pinId);
// Chaves produzidas por cf_id() e cf_pin_id_pasta() ja tem origem explicita.
const ColFolder *cf_buscar_pasta_qualificada(const char *pinId);
// Executa a reconciliacao sob cfTrava -> trava de dados, apos a de fileiras.
int cf_lote_executar(int (*fn)(void *), void *contexto);
int cf_precisa_migrar(void);
enum { CF_KIT_AUSENTE, CF_KIT_LEGIVEL, CF_KIT_ILEGIVEL };
// temKitDisco: 0 ausente, 1 presente, 2 ilegivel. < 0 consulta o arquivo sob a trava de dados.
int cf_migrar_legado(int temKitDisco);
// Sob as travas de colecoes, fileiras, fixacoes e dados, com o kit anterior do disco.
typedef struct {
  const ColFolder *pastas;
  int n, estado;
} CfKitAnterior;
#define CF_CHAVE_MIGRACAO_MAX 256
typedef struct {
  char antesTxt[CF_MAX][CF_CHAVE_MIGRACAO_MAX], depoisTxt[CF_MAX][CF_CHAVE_MIGRACAO_MAX];
  const char *antes[CF_MAX], *depois[CF_MAX];
  int n, mudou;
} CfMigracaoLote;
// Versao adiada: muda a memoria e devolve o remapeamento exato, sem gravar nada.
int cf_preparar_migracao_no_lote(int perfil, int temKitDisco, const ColFolder *pastasKit, int nPastasKit,
                                 int kitIlegivel, CfMigracaoLote *migracao);
void *cf_salvar_estado_lote(void);
void cf_restaurar_estado_lote(void *estado);
void cf_descartar_estado_lote(void *estado);
// Chamado apos a migracao sob as mesmas travas. Preserva a memoria se falhar.
int cf_reconciliar_kit(const FilRemapeamento *mapa, const CfKitAnterior *anterior,
                       const ColFolder *novas, int nNovas, unsigned paresPorId, int removendo,
                       int gravarSempre, DadosPersistir persistir, void *contexto);
int          cf_fixada(const char *pinId);
int          cf_fixada_pasta(const ColFolder *pasta);
int          cf_alternar(const ColFolder *pasta);   // devolve o estado NOVO
unsigned     cf_revisao(void);
int          cf_n(void);
int          cf_id(int i, char *dst, unsigned tam);
const ColFolder *cf_pasta(int i);   // NULL se a conta nao a trouxe mais
void         cf_titulo(int i, char *dst, unsigned tam);
// Titulos das janelas locais, na ordem das fontes e dos catalogos, sem
// duplicatas. 0 se alguma fonte nao esta disponivel ou exige consulta propria:
// a Home conserva o atalho para "Ver tudo", sem buscar dados novos.
int          cf_itens(const ColFolder *pasta, int *indicesCat, int max);
void         cf_definir_perfil(int perfil);
void         cf_esquecer(void);

// --- ocultar / mover uma fileira pela chave (a mesma escolha de Ajustes) -----
int homefil_indice(const char *chave);          // -1 = fora do registro
int homefil_ocultar(const char *chave);         // 1 = ocultou
int homefil_mover(const char *chave, int dir);  // 1 = mudou de lugar

// --- de onde vem a fileira ------------------------------------------------------
// Origem ao lado do titulo de "Continuar assistindo" / "Proximos episodios"
// (home.html, `.org`), em PARTES que quem desenha junta com " · ": "Trakt",
// "Simkl" (nomes proprios) e a chave "Este aparelho" (passa por i18n). `trakt`
// e `simkl` = vinculo ativo nesta TV. O progresso do aparelho sempre existe;
// os proximos episodios so existem com algum rastreador ligado. Devolve quantas
// partes pos em `partes` (precisa de 3 posicoes); 0 = fileira sem origem.
int homefil_origem(const char *chave, int trakt, int simkl, const char *partes[3]);

#endif
