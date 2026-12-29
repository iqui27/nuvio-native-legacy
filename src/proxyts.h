// PROXY DE TS DA LIVE TV (#158). Na LG o motor HLS do uMS nao decodifica
// certos canais ao vivo (C4 do pasha, C9 do dono com "TNT Sports 1 HD": dado
// chega, VDEC concedido, decoder mudo; segmento unico direto da "203 AV Type
// Not Founded"), enquanto um .ts CONTINUO do mesmo provedor toca em 3,4 s.
//
// O proxy e um servidor HTTP em 127.0.0.1 (porta livre) dentro do app. O uMS
// pede http://127.0.0.1:P/live.ts?s=N&k=CHAVE (chave nova por sessao; sem ela,
// 404); o proxy olha a fonte de verdade:
//   - se ela ja e TS continuo (comeca com 0x47), responde 302 para ela — o
//     caminho que ja tocava continua igual, sem o app no meio;
//   - se e playlist HLS (o .m3u8, ou o .ts que o painel responde com
//     #EXTM3U), le a playlist ao vivo, baixa os segmentos em ordem (refresh
//     pelo target duration, sem repetir, perto da ponta) e entrega ao uMS UM
//     fluxo MPEG-TS continuo (video/mp2t, sem Content-Length), com PAT/PMT
//     antes do primeiro pacote de cada segmento.
// Uma sessao por vez: pedir uma URL nova encerra a anterior e cancela o
// download dela (a conta Xtream costuma ter 1 tela). Logs [proxy-ts] sem URL.
// GETs simultaneos do uMS compartilham uma ingestao, com buffer de ate 16MiB;
// fechar uma sonda nao interrompe outro leitor. Sem leitores, encerra apos uma
// folga de 3s para a reabertura do uMS (ou ao terminar o download em curso).
#ifndef NV_PROXYTS_H
#define NV_PROXYTS_H
#include <stddef.h>
#include <stdio.h>
#include <string.h>

// 1 nesta plataforma (webOS, .tpk e Mac; nao no navegador). No Android, so com
// a pausa da TV ao vivo ligada e um pendrive na TV.
int  proxyts_disponivel(void);
// Abre uma sessao para `fonte` e escreve em `saida` (80 bytes ou mais) a URL
// local que o player deve tocar. 0 = o proxy nao subiu (use a fonte direto).
int  proxyts_url(const char *fonte, char *saida, size_t n);
// Encerra a sessao em curso (troca de canal, saida do player).
void proxyts_parar(void);
// A FONTE MARCADA "nvproxy:<url>" (como resolverCanalXtream monta a lista)
// vira a URL local de uma sessao nova; qualquer outra fonte encerra a sessao em
// curso e volta como veio. Chamar logo antes de cada video_tocar.
#define PROXYTS_PREFIXO "nvproxy:"
const char *proxyts_resolver(const char *url, char *buf, size_t n);
// A rede da casa (tailnet.c): o player nativo nao fala com o proxy dela, e recebe a porta local.
void proxyts_definir_local(const char *(*f)(const char *url, char *buf, size_t n));
// 1 quando `url` e uma URL deste proxy.
int  proxyts_e_url(const char *url);
// CABECALHOS DA PROXIMA SESSAO (#283): as linhas "Nome: valor" que o addon
// exigiu (behaviorHints.proxyHeaders.request). O proxy as manda em todo pedido
// a fonte — sonda, playlist e segmentos —, o que o motor HLS do uMS nao faz nos
// pedidos de segmento. Vazio/NULL = nenhum. Vale para a proxima proxyts_url;
// chamar antes de cada fonte, como video_definir_cabecalhos.
void proxyts_definir_cabecalhos(const char *cabs);
// 1 quando a sessao em curso so redirecionou o player para a fonte (ela nao
// era playlist HLS): tocar a mesma fonte direto seria repetir a tentativa.
int  proxyts_redirecionou(void);
// 1 se `url` (sem o prefixo) e candidata ao proxy num canal de addon: http(s)
// e nao arquivo progressivo (.mp4/.mkv). Puro, testavel em qualquer alvo.
int  proxyts_candidata(const char *url, int mp4);

// HLS VOD (#1087): playlist com EXT-X-ENDLIST vira UM TS continuo do comeco
// (ou do segmento que cobre `t`, em segundos), com AES-128 decifrado no proxy
// e o audio de EXT-X-MEDIA muxado no mesmo fluxo. proxyts_url_t e a
// proxyts_url com o ponto de entrada; proxyts_vod_seek_url abre sessao nova da
// MESMA fonte comecando em `t` (o seek do uMS nao anda num TS sem fim). As
// tres ultimas descrevem a sessao em curso: 1 quando a fonte era VOD, o
// deslocamento do primeiro segmento entregue na linha do tempo do filme e a
// duracao total da playlist (-1 = desconhecida). Sao 0/-1 fora de VOD.
int  proxyts_url_t(const char *fonte, double t, char *saida, size_t n);
int  proxyts_vod_seek_url(double t, char *saida, size_t n);
int  proxyts_vod_ativo(void);
double proxyts_vod_deslocamento(void);
double proxyts_vod_duracao(void);

// TIMESHIFT LOCAL (timeshift_regras.h, timeshift_disco.h). So existe quando a
// fonte e HLS e a ingestao e do proxy: TS continuo segue por 302, sem gravar.
// `dir` = pasta gravavel onde a PROXIMA ingestao tambem grava; "" ou NULL = nao
// grava (o padrao). Os arquivos sao apagados ao parar o fluxo.
void proxyts_definir_timeshift(const char *dir);
// Pausa: a ingestao segue sem leitor por ate `segundos` (0 = volta ao normal,
// 3 s sem leitor encerram).
void proxyts_timeshift_segurar(int segundos);
// Sair do canal: encerra a sessao que gravava e apaga a gravacao.
void proxyts_timeshift_encerrar(void);
// Segundos que da para voltar agora no canal em curso; 0 = sem gravacao.
int  proxyts_timeshift_janela_s(void);
// URL da MESMA sessao, `atrasS` segundos atras (0 = ao vivo, do segmento mais
// novo). O player reabre
// com ela; a ingestao nao para. 0 = sem gravacao em curso.
int  proxyts_timeshift_url(int atrasS, char *saida, size_t n);

typedef struct {
  int ativo;
  int concluiu;
  int erro;
  unsigned long long bytes;
  long long inicioEm;
  char url[1024];
  char arquivo[512];
  char erroMsg[160];
  int nPartes;        // arquivos com dados: ver proxyts_dvr_parte
  int durS, feitoS;   // so do arquivo do canal: o trecho pedido e o que ja chegou (0 = nao se sabe)
} ProxytsDvrEstado;

// Captura em segundo plano para DVR agendado (Android TV e Desktop; bloqueada em webOS/Tizen/WASM).
int  proxyts_dvr_iniciar(const char *url, const char *cabs, const char *arquivoSaida, long long fimEpoch);
// Do ARQUIVO do canal: um trecho de `durS` segundos que ja passou, na velocidade da rede.
// Se a conexao cair, continua de onde parou.
int  proxyts_dvr_iniciar_arquivo(const char *url, const char *cabs, const char *arquivoSaida, int durS);
// Onde continuar se o destino falhar (pendrive retirado ou cheio): o caminho
// completo do arquivo de reserva. Chamar logo depois de iniciar.
void proxyts_dvr_reserva(int slot, const char *arquivo);
// A gravacao e dividida em partes que cabem em FAT32 (< 4 GiB), cortadas entre
// pacotes TS. Parte 0 = o arquivo pedido; as outras, "<nome>.p2.ts", ".p3.ts"...
// 1 = existe; `bytes` = tamanho dela. O teto e o tamanho da lista de gravacoes
// de dvr.c: passar dele apagaria as primeiras partes para listar as ultimas.
#define PROXYTS_DVR_PARTES 128
int  proxyts_dvr_parte(int slot, int i, char *out, size_t n, unsigned long long *bytes);
// O nome da parte `n` (1 = a propria `base`). dvr.c o usa para achar no disco,
// depois de um reinicio, as partes que a vaga nova nao abriu.
static inline void proxyts_dvr_nome_parte(const char *base, int n, char *out, size_t cap) {
  size_t l = strlen(base);
  if (n <= 1) { snprintf(out, cap, "%s", base); return; }
  if (l > 3 && !strcmp(base + l - 3, ".ts")) l -= 3;
  snprintf(out, cap, "%.*s.p%d.ts", (int)l, base, n);
}
int  proxyts_dvr_ativo(int slot);
int  proxyts_dvr_estado(int slot, ProxytsDvrEstado *out);
void proxyts_dvr_parar(int slot);

#endif
