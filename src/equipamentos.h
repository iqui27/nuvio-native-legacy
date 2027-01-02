#ifndef NV_EQUIPAMENTOS_H
#define NV_EQUIPAMENTOS_H

#include <stddef.h>
#include <stdint.h>

// Fluxo 08 · Equipamentos e capacidades (EQ A1..L6).
// Nucleo puro de estado, deteccao, matriz de formatos, preferencias locais desta TV,
// persistencia por saida e geracao/maquina de estados do teste de canais de audio.

enum {
  EQUIP_SAIDAS_MAX   = 8,
  EQUIP_FORMATOS_N   = 7,
  EQUIP_ACESS_MAX    = 12,
  EQUIP_RES_MAX      = 8,
  EQUIP_CANAIS_MAX   = 8
};

typedef enum {
  EQUIP_PLAT_DESKTOP = 0,
  EQUIP_PLAT_ANDROID_TV,
  EQUIP_PLAT_WEBOS,
  EQUIP_PLAT_TIZEN,
  EQUIP_PLAT_IOS
} EquipPlataforma;

typedef enum {
  EQUIP_CON_DESCONHECIDA = 0,
  EQUIP_CON_INTERNA,
  EQUIP_CON_HDMI_EARC,
  EQUIP_CON_HDMI_ARC,
  EQUIP_CON_HDMI,
  EQUIP_CON_OPTICA,
  EQUIP_CON_BLUETOOTH,
  EQUIP_CON_USB_DAC,
  EQUIP_CON_FIO          // fone com fio (Android informa o tipo)
} EquipConexao;

typedef enum {
  EQUIP_ORIG_DESCONHECIDA = 0,
  EQUIP_ORIG_SISTEMA,
  EQUIP_ORIG_REPRODUCAO,
  EQUIP_ORIG_MODELO,
  EQUIP_ORIG_USUARIO
} EquipOrigem;

typedef enum {
  EQUIP_FMT_PCM20 = 0,
  EQUIP_FMT_PCM51,
  EQUIP_FMT_AC3,
  EQUIP_FMT_EAC3,
  EQUIP_FMT_TRUEHD,
  EQUIP_FMT_DTS,
  EQUIP_FMT_DTSHD
} EquipFmtId;

typedef enum {
  EQUIP_APP_DECODIFICA = 0,
  EQUIP_APP_DIRETO,
  EQUIP_APP_CONVERTE_AC3,
  EQUIP_APP_SEM_DADOS
} EquipAppModo;

typedef enum {
  EQUIP_SUP_SEM_DADOS = 0,
  EQUIP_SUP_SIM,
  EQUIP_SUP_NAO,
  EQUIP_SUP_ESTIMADO,
  EQUIP_SUP_CONFIRMADO
} EquipSuporte;

typedef enum {
  EQUIP_ACESS_CONTROLE = 0,
  EQUIP_ACESS_CELULAR,
  EQUIP_ACESS_GAMEPAD,
  EQUIP_ACESS_USB,
  EQUIP_ACESS_AUDIO_EXT
} EquipAcessTipo;

typedef enum {
  EQUIP_MODO_AUTO = 0,
  EQUIP_MODO_COMPAT,
  EQUIP_MODO_DIRETO,
  EQUIP_MODO_N
} EquipModoAudio;

typedef enum {
  EQUIP_FALHA_PCM = 0,
  EQUIP_FALHA_AVISAR,
  EQUIP_FALHA_N
} EquipAoFalhar;

typedef enum {
  EQUIP_AVISO_ILHA = 0,
  EQUIP_AVISO_PROBLEMAS,
  EQUIP_AVISO_DESLIGADO,
  EQUIP_AVISO_N
} EquipAvisosConexao;

typedef enum {
  EQUIP_FONES_PAUSAR = 0,
  EQUIP_FONES_CONTINUAR,
  EQUIP_FONES_N
} EquipAoPerderFones;

typedef enum {
  EQUIP_TESTE_ESTEREO = 0,
  EQUIP_TESTE_51,
  EQUIP_TESTE_71,
  EQUIP_TESTE_FORMATO,
  EQUIP_TESTE_N
} EquipTesteTipo;

typedef enum {
  EQUIP_TS_INATIVO = 0,
  EQUIP_TS_PREPARAR,      // EQ F2: aviso de volume baixo antes de iniciar
  EQUIP_TS_TOCANDO,       // EQ F3/F4/L4: sinal no canal atual, 12 s
  EQUIP_TS_RESULTADO,     // EQ F6/L5: conclusao normal
  EQUIP_TS_INTERROMPIDO   // EQ G3/G4/G5/G6: tempo esgotado, cancelado, saida mudou ou erro
} EquipTesteEstado;

typedef enum {
  EQUIP_INT_NENHUMA = 0,
  EQUIP_INT_CANCELADO,
  EQUIP_INT_TEMPO_ESGOTADO,
  EQUIP_INT_SAIDA_MUDOU,
  EQUIP_INT_AUDIO_INDISPONIVEL
} EquipInterrupcao;

typedef struct {
  char id[64];
  char nome[96];
  EquipConexao conexao;
  EquipOrigem origem;
  int ativa;
} EquipSaida;

typedef struct {
  EquipFmtId id;
  EquipAppModo nuvio;
  EquipSuporte saidaTv;
  EquipSuporte receptor;
  int envioDiretoAtual;   // 1 se em reproducao ativa com envio direto deste formato
  int envioPcmAtual;      // 1 se em reproducao ativa convertendo para PCM
} EquipFormato;

typedef struct {
  EquipAcessTipo tipo;
  char id[64];
  char nome[96];
  char estado[96];
  char conexao[64];
  char atividade[64];
  int conectado;
  int revogavel;
} EquipAcessorio;

typedef struct {
  EquipModoAudio modoAudio;
  EquipAoFalhar aoFalhar;
  EquipAvisosConexao avisosConexao;
  EquipAoPerderFones aoPerderFones;
} EquipPrefs;

typedef struct {
  char saidaChave[64];
  char saidaNome[96];
  char dataTexto[32];
  int estereoOuvidos, estereoTotal;
  int c51Ouvidos, c51Total;
  int c71Ouvidos, c71Total;
  char formatoNome[32];
  int formatoOuvido;   // -1 nao testado, 0 nao ouvi, 1 ouvi
} EquipResultadoSaida;

typedef struct {
  EquipPlataforma plataforma;
  char platRotulo[96];
  int telaW, telaH, telaHz;
  int uiW, uiH;
  int hdr10, dolbyVision, hevc, vp9, av1;   // 1 sim, 0 nao, -1 sem dados
  int capTruehd, capDts, capDtshd, capEac3, capAc3;
  int passthrough, bitTruehd, bitDtshd, bitEac3, dtsAc3, dtsOriginal;
  int tocando, pausado;
  char faixaCodec[48];
  int faixaCanais, faixaHz;
  int saidasN;
  EquipSaida saidas[EQUIP_SAIDAS_MAX];
  int rotaIncerta;
  int acessN;
  EquipAcessorio acess[EQUIP_ACESS_MAX];
} EquipSonda;

typedef struct {
  EquipTesteEstado estado;
  EquipTesteTipo tipo;
  EquipInterrupcao motivo;
  int canalIdx;
  int canaisTotal;
  int ouvidos[EQUIP_CANAIS_MAX];   // -1 pendente, 0 nao ouvi, 1 ouvi
  int totalOuvidos;
  int totalNaoOuvidos;
  float tempoRestante;
  int pausouPlayer;
  int estavaPausado;
  char saidaIniChave[64];
  char saidaIniNome[96];
  int saidasIniN;          // o conjunto de saídas no começo, para quando não há rota
  char saidasIni[EQUIP_SAIDAS_MAX][64];
  int sinalAtivo;
} EquipTeste;

typedef struct {
  int detectando;
  int etapa;           // 0..4 (tela, saida, formatos, acessorios)
  float etapaTimer;
  int temAnterior;
  char ultimaLeitura[32];
  EquipSonda sonda;
  EquipFormato formatos[EQUIP_FORMATOS_N];
  EquipPrefs prefs;
  int resN;
  EquipResultadoSaida res[EQUIP_RES_MAX];
  EquipTeste teste;
  char ultimaSaidaChave[64];
  EquipConexao ultimaConexao;
} EquipEstado;

// Inicializacao e preferencias locais desta TV.
void equip_iniciar(EquipEstado *e);
void equip_prefs_padrao(EquipPrefs *p);
void equip_restaurar_padroes(EquipEstado *e);

// Aplica uma sonda real (ou simulada em teste) e recalcula a matriz de formatos.
void equip_aplicar_sonda(EquipEstado *e, const EquipSonda *sonda, const char *horaTexto);

// Deteccao progressiva em 4 etapas (EQ A6 / I1-I6).
void equip_detectar_iniciar(EquipEstado *e);
int  equip_detectar_passo(EquipEstado *e, float dt, const EquipSonda *novaSonda, const char *horaTexto);

// Consulta da saida ativa e resumo curto para a linha/subtitulo.
const EquipSaida *equip_saida_ativa(const EquipEstado *e);
const EquipResultadoSaida *equip_resultado_atual(const EquipEstado *e);
int  equip_formatos_informados(const EquipEstado *e);

// Rotulos em portugues (chaves i18n) para enums e canais.
const char *equip_conexao_nome(EquipConexao c);
const char *equip_origem_nome(EquipOrigem o);
const char *equip_formato_nome(EquipFmtId id);
const char *equip_app_modo_nome(EquipAppModo m);
const char *equip_suporte_nome(EquipSuporte s);
const char *equip_modo_audio_nome(EquipModoAudio m);
const char *equip_ao_falhar_nome(EquipAoFalhar f);
const char *equip_avisos_nome(EquipAvisosConexao a);
const char *equip_fones_nome(EquipAoPerderFones f);
const char *equip_teste_tipo_nome(EquipTesteTipo t);
const char *equip_teste_sinal_nome(EquipTesteTipo t);
int         equip_teste_canais(EquipTesteTipo t);
const char *equip_canal_nome(EquipTesteTipo t, int idx);
const char *equip_canal_sigla(EquipTesteTipo t, int idx);

// Persistencia local desta TV (nao sincronizada com a conta).
int equip_salvar_arquivo(const EquipEstado *e, const char *caminho);
int equip_carregar_arquivo(EquipEstado *e, const char *caminho);

// Maquina de estados do teste de audio (EQ F1..G6 / L4..L6).
void equip_teste_preparar(EquipEstado *e, EquipTesteTipo tipo, int playerTocando, int playerPausado);
int  equip_teste_comecar(EquipEstado *e);
void equip_teste_responder(EquipEstado *e, int ouviu, const char *horaTexto);
void equip_teste_repetir(EquipEstado *e);
void equip_teste_cancelar(EquipEstado *e);
void equip_teste_fechar(EquipEstado *e);
int  equip_teste_passo(EquipEstado *e, float dt, const char *saidaAtualChave);

// Geracao pura de PCM float32 intercalado (48 kHz) para um canal especifico.
// Devolve o numero de quadros gerados. Canal alvo recebe tom suave (-18 dBFS);
// todos os demais canais ficam estritamente em 0.0f.
int equip_gerar_tom_pcm(float *dst, int quadros, int canais, int canalAlvo, int taxaHz);

// Politica de avisos durante reproducao (EQ E1..E6 / J4 / L1..L2).
// Devolve 1 se deve mostrar aviso na ilha, 0 se silenciado pela preferencia.
int equip_deve_avisar(const EquipPrefs *p, int ehProblema);

// Saida de audio SDL para tocar o sinal real do teste (noop seguro se EQUIP_SEM_SDL).
int  equip_audio_tocar_canal(EquipTesteTipo tipo, int canalIdx);
void equip_audio_parar(void);

#endif
