// Idiomas de MIDIA: nome legivel, comparacao tolerante a variante, e a
// preferencia de audio/legenda da pessoa.
//
// POR QUE ISTO EXISTE. O port nasceu com os idiomas CRAVADOS: addons.c tinha
// duas listas ("pob","pt-br",... e "eng","en",...) e um comentario dizendo "o
// usuario pediu explicitamente estes dois grupos". Toda legenda que nao fosse
// portugues ou ingles era DESCARTADA em silencio. Isso funcionava para uma
// casa; para quem instalar o pacote e falar espanhol, significa abrir o player
// e nao encontrar legenda nenhuma, sem explicacao.
//
// DE ONDE VEM A PREFERENCIA, nesta ordem:
//   1. Ajustes desta TV, quando a pessoa escolheu explicitamente.
//   2. A CONTA. O blob de ajustes traz, sob `player_settings`:
//        subtitle_preferred_language, subtitle_secondary_language,
//        preferred_audio_language, secondary_preferred_audio_language
//      MEDIDO no app web (profileSettingsSyncService.js:1066). Os valores sao
//      codigos ISO minusculos ("en", "pt"), mais as sentinelas "none"/"off"
//      para legenda e "DEVICE"/"DEFAULT"/"ORIGINAL" para audio.
//   3. NADA. E aqui esta a regra que importa: sem preferencia, NAO SE FILTRA.
//      Mostrar tudo e a resposta honesta para "nao sei o que voce quer"; um
//      filtro chutado esconde a legenda que a pessoa procurava e ela nao tem
//      como saber que houve filtro. (Vale para ling_casa. A lista de legendas
//      dos ADDONS e outra regra: idioma escolhido + ingles, ver addons.c.)
#ifndef NV_LINGUAS_H
#define NV_LINGUAS_H

// Codigo de idioma como o player Samsung .tpk o devolve -> codigo normal.
// Hoje so "der" -> "de" (#1289). Use SO na leitura das faixas do player; os
// codigos do MKV/addon nao passam por aqui ("der" la e deori).
const char *ling_do_player_tizen(const char *codigo);

// Nome para a tela ("pob" -> "Português (BR)"). Sem correspondencia, devolve o
// codigo em MAIUSCULAS, que ao menos identifica.
const char *ling_nome(const char *codigo);
// 1 when the code is a language of the name table (itself or its family):
// "pl", "pol", "pt-BR" yes; a word from a track title ("Commentary") no.
int ling_tem_nome(const char *codigo);

// FAIXA SO DE LETREIROS: "Signs", "Songs", "Signs & Songs", "Forced" no nome,
// ou a FlagForced do Matroska. Ela traduz placas e musicas, nao o dialogo — e
// escolhida por engano parece "a legenda some no meio da cena".
int ling_letreiro(const char *nome, int forcado);

// TIPO DA LEGENDA (#287): o que a lista mostra ao lado de "Embutida" e o que
// a escolha automatica pesa. `nome` e o Name da faixa (MKV) ou o label do
// player; `forcado` a FlagForced / SELECTION_FLAG_FORCED; `sdh` a
// FlagHearingImpaired / ROLE_FLAG_DESCRIBES_MUSIC_AND_SOUND.
//   FORCADA   = so as falas em lingua estrangeira (flag ou "Forced" no nome)
//   LETREIROS = "Signs", "Songs", "Signs & Songs" (placas e musicas)
//   SDH       = para surdos ("SDH", "CC", "Hearing Impaired")
//   COMPLETA  = o nome diz ("Full", "Complete", "Dialogue")
// ling_letreiro(n, f) == (tipo FORCADA ou LETREIROS), sempre.
#define LING_LEG_COMUM     0
#define LING_LEG_FORCADA   1
#define LING_LEG_LETREIROS 2
#define LING_LEG_SDH       3
#define LING_LEG_COMPLETA  4
int ling_tipo_legenda(const char *nome, int forcado, int sdh);
// Rotulo curto do tipo, ainda em portugues (passar por i18n). NULL no COMUM.
const char *ling_tipo_legenda_rotulo(int tipo);

// Idioma que o NOME da faixa diz com todas as letras ("Português", "English",
// "Español", "Brazilian Portuguese"). NULL quando o nome nao cita idioma, ou
// cita dois de familias diferentes — ai nao ha como saber qual vale, e
// inventar e pior que ficar com a etiqueta do arquivo.
const char *ling_do_nome(const char *nome);

// O codigo casa com a preferencia? Tolera variante e as duas familias ISO:
// pedir "pt" aceita "por", "pob", "pt-BR", "ptb". Preferencia vazia casa com
// TUDO — e o modo sem filtro.
int ling_casa(const char *codigo, const char *pref);
void ling_normalizar(const char *raw, char *out, unsigned tam);
const char *ling_selo(const char *cod);
int ling_afinidade(const char *cod, const char *pref);
int ling_prefere_regional(const char *pref);
#define LING_REG_LATAM 1
#define LING_REG_CAST  2
#define LING_REG_BR    4
#define LING_REG_PT    8
int ling_regioes_rotulo(const char *rotulo);
int ling_regiao_rotulo(const char *rotulo);
int ling_regiao_pref(const char *pref);
/* Afinidade x4 com o desempate regional do NOME da faixa (#777): a mesma regra
 * do audio valendo para qualquer escolha — etiqueta exata acima do nome certo,
 * nome certo acima da familia neutra, neutra acima do nome contraditorio,
 * etiqueta regional errada no fundo. Sem variante regional na preferencia, a
 * afinidade crua. */
int ling_nota_regional(const char *cod, const char *rotulo, const char *pref);
/* A mesma, descontando as palavras de regiao que tambem estao no NOME DO
 * VIDEO que toca: ai elas sao o titulo do filme ou a marca de audio do
 * release, nao a variante da legenda. Para o rotulo de addon, que carrega o
 * nome do arquivo de release. */
int ling_nota_regional_midia(const char *cod, const char *rotulo, const char *pref, const char *midia);
int ling_regioes_rotulo_exceto(const char *rotulo, const char *midia);
/* 1 quando o rotulo traz QUALQUER palavra de regiao da familia da preferencia
 * (mesmo contraditoria), descontado o nome do video: a pista existe e manda —
 * vazio de pista e que deixa olhar o nome do arquivo da legenda (#777). */
int ling_rotulo_prova_regiao(const char *rotulo, const char *pref, const char *midia);

// Preferencias em vigor. Devolvem "" quando nao ha preferencia (sem filtro) e
// "none" quando a pessoa pediu explicitamente NENHUMA legenda.
const char *ling_legenda(void);
const char *ling_legenda2(void);
const char *ling_audio(void);
void ling_preferir_original(int ligado);
int ling_prefere_original(void);
const char *ling_audio_preferido(void);
// Raw primary preference: preserves All/Original for per-title resolvers.
const char *ling_audio_preferencia(void);
// Segundo idioma de audio (audioescolha.h): ling_legenda2, a mesma regra.
const char *ling_audio2(void);

// Optional source-sheet audio filter. Explicit audio language wins; otherwise
// use the resolved interface/device language supplied by the caller. "All"
// stays unfiltered and local "Original" still resolves only from this title.
// This does not change playback's automatic track-selection preferences.
const char *ling_audio_fonte(const char *padrao);

// So a parte da CONTA, sem a escolha local por cima (para o log, #378).
const char *ling_conta_legenda_valor(void);
const char *ling_conta_legenda2_valor(void);
const char *ling_conta_audio_valor(void);
const char *ling_conta_audio2_valor(void);

// Vindas da CONTA (blob de ajustes). Nao sobrescrevem escolha local.
void ling_conta_legenda(const char *v);
void ling_conta_legenda2(const char *v);
void ling_conta_audio(const char *v);
void ling_conta_audio2(const char *v);

// Vindas dos AJUSTES desta TV. "" volta a seguir a conta.
void ling_local_legenda(const char *v);
// Second subtitle language chosen on THIS TV (F04). "" = follow the account.
void ling_local_legenda2(const char *v);
void ling_local_audio(const char *v);
void ling_local_audio2(const char *v);   // "" = segue a conta

// Lista fixa oferecida em Ajustes. O indice 0 e "seguir a conta" e o 1 e "sem
// filtro"; do 2 em diante sao codigos ISO.
// IDIOMA ORIGINAL DO TITULO ABERTO. Quem abre um titulo avisa qual e (vem de
// extras_idioma_original, que le o `original_language` do TMDB); a opcao
// "Original" da tela de Ajustes resolve para ele.
//
// Sem aviso, ou com aviso vazio, "Original" se comporta como "nao trocar de
// faixa" — que e o que o app sempre fez. Chutar um idioma seria pior: a pessoa
// ouviria dublagem sem saber que foi o app que escolheu.
void        ling_definir_original(const char *cod);
const char *ling_original(void);

// Indice de "Original do titulo" dentro da lista de opcoes. E FIXO, nao o
// ultimo: o ajustes.txt grava indice, nao codigo, entao mover o "~" troca a
// lingua de quem ja tem ajuste salvo, e inserir no meio reinterpreta o
// arquivo (ver a nota em linguas.c). Idiomas novos entram DEPOIS dele.
#define LING_OPC_ORIGINAL 30
int         ling_opcao_n(void);
const char *ling_opcao_codigo(int i);   // "" para conta, "*" para sem filtro

// LEGENDA QUE LIGA SOZINHA quando o video comeca (#129).
//
// Antes disto a preferencia de legenda so FILTRAVA e ordenava a lista de
// legendas dos addons: nada era ligado, embutida ou externa. "Escolhi ingles e
// o filme nao abre com legenda em ingles" era o comportamento do codigo, nao
// um defeito de gravacao — e do sofa as duas coisas parecem a mesma.
//
// Esta e so a DECISAO, sem video nem rede, para o teste alcancar. Quem a chama
// (faixas.c) diz o que ja se sabe: o idioma de cada faixa embutida ("" quando
// o arquivo nao etiqueta ou a sonda do MKV ainda nao voltou) e de cada legenda
// de addon, e se cada lista ja esta FECHADA (nao vai mudar mais). Devolve o
// indice na lista combinada da folha de faixas — embutidas primeiro, depois as
// de addon — ou uma das duas marcas abaixo.
#define LING_AUTO_ESPERA (-2)   // ainda pode aparecer uma que case
#define LING_AUTO_NADA   (-1)   // nao ha o que ligar: fica como o arquivo abriu
int ling_legenda_auto(const char *pref,
                      const char *const *emb, int nEmb, int embFechado,
                      const char *const *add, int nAdd, int addFechado);

// A MESMA decisao sabendo o TIPO de cada embutida (#287) e o idioma do AUDIO
// que toca. `tipoEmb` = LING_LEG_* por faixa (NULL = todas comuns); `audio` =
// idioma da faixa de audio atual ("" = nao se sabe).
//   - `forcadaAuto` ligado e audio no idioma da legenda: a pessoa entende o
//     dialogo, so precisa das falas estrangeiras e placas. Liga a FORCADA (ou,
//     sem ela, a de LETREIROS) desse idioma; sem nenhuma, NADA. Nunca a de addon.
//   - fora disso: a legenda inteira. Forcada e letreiros nunca ligam como
//     principal; entre as que servem, SDH so se nao houver outra.
int ling_legenda_auto_tipo(const char *pref, const char *audio, int forcadaAuto,
                           const char *const *emb, const int *tipoEmb, int nEmb, int embFechado,
                           const char *const *add, int nAdd, int addFechado);
// A mesma com `evitaSdh` (#743): 1 = faixa SDH/CC nunca liga na automatica
// (nem como ultimo recurso embutido; a de addon segue disponivel).
int ling_legenda_auto_tipo2(const char *pref, const char *audio, int forcadaAuto, int evitaSdh,
                            const char *const *emb, const int *tipoEmb, int nEmb, int embFechado,
                            const char *const *add, int nAdd, int addFechado);

// #743: 1 = o nome (rotulo ou arquivo) marca a legenda como SDH/CC. Serve
// para a filtragem das legendas de addon, que nao carregam a flag de tipo.
int ling_nome_sdh(const char *nome);

// FORMATO DA EMBUTIDA (06/11, dono): entre as faixas do mesmo idioma e tipo,
// ASS/SSA primeiro, depois texto (SRT/WebVTT), depois imagem (PGS/VobSub). A
// ASS traz o estilo do lancamento; o texto segue tamanho/opacidade da pessoa;
// a imagem nao segue nada. Com `forcadaAuto` e o audio no idioma: letreiros
// ASS, forcada ASS, forcada nos outros formatos, letreiros nos outros. O
// casamento exato de familia (#205) continua vindo antes do formato.
// `fmtEmb` = LING_FMT_* por faixa (NULL = todas iguais: a decisao de antes).
#define LING_FMT_ASS    0
#define LING_FMT_TEXTO  1
#define LING_FMT_IMAGEM 2
int ling_formato_legenda(const char *codecMkv);   // CodecID do Matroska -> LING_FMT_*
int ling_legenda_auto_fmt2(const char *pref, const char *audio, int forcadaAuto, int evitaSdh,
                           const char *const *emb, const int *tipoEmb, const int *fmtEmb,
                           int nEmb, int embFechado,
                           const char *const *add, int nAdd, int addFechado);
int ling_legenda_auto_fmt(const char *pref, const char *audio, int forcadaAuto,
                          const char *const *emb, const int *tipoEmb, const int *fmtEmb,
                          int nEmb, int embFechado,
                          const char *const *add, int nAdd, int addFechado);
// fmt3 (#777): o NOME de cada faixa (`rotEmb` embutidas, `rotAdd` addons;
// NULL = sem nomes, a decisao do fmt2). Com preferencia regional e etiqueta
// generica, o nome desempata a regiao como no audio. `midia` e o nome do
// video que toca: nas legendas de addon, palavra de regiao que tambem esta
// nele e titulo do filme ou marca do release, nao a variante (NULL = sem
// desconto, como na embutida cujo titulo nao carrega release).
int ling_legenda_auto_fmt3(const char *pref, const char *audio, int forcadaAuto, int evitaSdh,
                           const char *const *emb, const int *tipoEmb, const int *fmtEmb,
                           const char *const *rotEmb,
                           int nEmb, int embFechado,
                           const char *const *add, const char *const *rotAdd, int nAdd, int addFechado,
                           const char *midia);

#endif
