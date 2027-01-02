// AJUSTES · RODADA 2: AS PAGINAS QUE SAEM DO ESTADO. Armazenamento (Y7JXXk, F5ZE4, XfS1C),
// Gravacoes (rqIa8), Acertar a miniatura (oC2ki) e a conta sem add-ons (tNqDM).
#define LG_USB     (-300)   // foco sem opcao (psLink), abaixo dos celulares (CL_LINHA - i)
#define LG_FILMES  (-301)
#define LG_IMAGENS (-302)
#define LG_TESTE   (-303)
#define LG_SINC    (-304)   // sincronizar os add-ons
#define LG_AGENDA  (-400)   // -400 - i: a gravacao agendada i
#define LG_SALVA   (-440)   // -440 - i: a gravacao salva i
#define LG_PROC    (-305)   // procurar NAS na rede
#define LG_PASTAS  (-306)
#define LG_CRIAR   (-307)
#define LG_TN      (-308)   // LG.armado: sair do Tailscale
#define LG_TN_PAR  (-310)   // -310 - i: um aparelho da rede
#define LG_NAS     (-460)   // -460 - i: o NAS i
#define LG_PASTA   (-470)   // -470 - i: a pasta i
#define LG_FOTO    (-490)   // -490 - i: a miniatura i
#define LG_FIM     (-500)
// O30: OS VIDEOS DO PENDRIVE (usbvideos.h). So leitura. No Android so na tela de TV e
// depois da permissao de video, pedida no OK da linha (no celular, como antes); no .wgt
// e no .tpk 4.0-5.5 o player nao abre o arquivo (lista sem foco, como a previa de antes).
#include "usbvideos.h"
#ifdef NV_ANDROID
#define LG_USB_LISTA (!ajustes_interface_mobile())
#else
#define LG_USB_LISTA 1
#endif
#if defined(NV_ANDROID)
#define LG_USB_TOCA LG_USB_LISTA
#elif defined(__EMSCRIPTEN__) || defined(NV_TPK40)
#define LG_USB_TOCA 0
#else
#define LG_USB_TOCA 1
#endif
static int psLink;
static float psTexto(TxtEstilo e, const char *s, float x, float y, float w, float lh, float a, int linhas);   // ajustes_r2_servicos.inc
static struct { int armado, viu; char id[96]; Lugar l[LUGAR_N]; } LG;
static float lgB[4], lgV[4];   // a barra: fracao de cada parte
#if defined(AJUSTES_TESTE) || defined(NV_TESTE_TECLADOCEL)
#include "../tests/ajustes_lugares_falso.inc"
#else
static int lgMedir(Lugar *l) { lugares_medir(0); return lugares_ler(l); }
static int lgApagar(int q) { return lugares_limpar(q); }
static int lgApagando(void) { return lugares_limpando(); }
static int lgTocando(void) { return player_aberto(); }
static int lgVel(int *g, int *l) { return lugares_velocidade(g, l); }
static int lgAgendadas(DvrAgendamento *o, int n) { return dvr_listar_agendados(o, n); }
static int lgSalvas(DvrGravacao *o, int n) { return dvr_listar_gravacoes(o, n); }
static int lgCancelar(const DvrAgendamento *a) { return dvr_cancelar(a->canalId, a->ini); }
static int lgApagarGrav(const char *id) { return dvr_apagar_gravacao(id); }
static int lgProcurar(NasRede *o, int n) { return nasrede_procurar(o, n); }
static int lgPastas(DvrPasta *o, int n, char *e, size_t ne) { return dvr_rede_pastas(o, n, e, ne); }
static int lgFotos(double *p, long *o) { return acertafotos_ler(p, o); }
static double lgFotoT(int i) { return acertafotos_tempo(i); }
static void lgFotoDes(int i, GfxRect r, float raio, float a) { acertafotos_desenhar(i, r, raio, a); }
static int lgCompart(OpenSeekCompartInfo *c) { return openseek_compart_info(c); }
static int lgMover(long ms) { return openseek_compart_ajustar(ms); }
static void tnInfo(TailnetInfo *o) { tailnet_info(o); }
static int tnLigar(void) { return tailnet_conectar(); }
static void tnDesistir(void) { tailnet_cancelar(); }
static void tnDeixar(void) { tailnet_sair(); }
#endif
static int lgPeca(int pag, const char *n) { return pag > 0 && !strcmp(PS_PAGINAS[pag - 1].peca, n); }
static int lgEh(int pag) { return lgPeca(pag, "armazenamento") || lgPeca(pag, "armusos") || lgPeca(pag, "armliberar") || lgPeca(pag, "gravacao") || lgPeca(pag, "gravrede") || lgPeca(pag, "tailnet"); }   // linhas de 70
static int lgVit(int pag) { return lgEh(pag); }
static int adVazio(void) { return sessao_logada() && addons_n() == 0; }
static void lgLer(void) { LG.viu = lgMedir(LG.l); }
static const char *lgTam(uint64_t b, char *o, size_t n) {
  uint64_t dec = b >= (1ull << 40) ? ((b >> 30) * 10 + 512) >> 10 : ((b >> 20) * 10 + 512) >> 10;   // decimos
  if (b >= (1ull << 40)) snprintf(o, n, dec % 10 ? "%u.%u TB" : "%u TB", (unsigned)(dec / 10), (unsigned)(dec % 10));
  else if (b >= (10ull << 30)) snprintf(o, n, "%u GB", (unsigned)(b >> 30));
  else if (b >= (1ull << 30)) snprintf(o, n, dec % 10 ? "%u.%u GB" : "%u GB", (unsigned)(dec / 10), (unsigned)(dec % 10));
  else snprintf(o, n, "%u MB", (unsigned)(b >> 20));
  idioma_decimal_texto(o, ajustes_idioma());
  return o;
}
static const char *lgLivre(const Lugar *l, char *o, size_t n) {
  char a[24], b[24];
  snprintf(o, n, i18n("%s livres de %s"), lgTam(l->livre, a, sizeof a), lgTam(l->total, b, sizeof b));
  return o;
}
static const char *lgResumo(void) {   // o valor da linha
  static char b[80];
  lgLer();
  if (!LG.viu) return i18n("Medindo…");
  return LG.l[LUGAR_TV].existe ? lgLivre(&LG.l[LUGAR_TV], b, sizeof b) : i18n("Indisponível");
}
static uint64_t lgFilmes(void) { return LG.l[LUGAR_TV].filmes + LG.l[LUGAR_USB].filmes; }
static const char *lgDetApagar(int op, uint64_t v, char *o, size_t n) {
  char a[24];
  if (!LG.viu) return "Medindo…";
  if (lgApagando() & (op == LG_FILMES ? LUGAR_FILMES : LUGAR_IMAGENS)) return "Apagando…";
  if (v < (1u << 20)) return "Nada para apagar";
  snprintf(o, n, i18n(LG.armado == op ? "OK de novo apaga %s. Qualquer seta cancela." : "%s, seguro apagar"), lgTam(v, a, sizeof a));
  return o;
}
#define LG_IT(...) p.it[n++] = (PsItem){ __VA_ARGS__ }
static struct { int aberta, dentro, quer, foco, primeiro, saiu; Uint32 saiuEm; float rol, rolV; } lgUsb;   // O30
static const char *lgPendrive(char *b, size_t n) {   // o que a linha do pendrive diz
  P2pmUsbInfo u;
  if (!LG.viu) return "Medindo…";
  if (lgUsb.saiu) return "Nenhum pendrive encontrado";
#ifdef NV_ANDROID
  if (LG_USB_LISTA && !perfil_infantil_ativo()) { const char *a = usbvideos_acesso_linha(SDL_GetTicks()); if (a) return a; }
#endif
  if (LG.l[LUGAR_USB].existe) return lgLivre(&LG.l[LUGAR_USB], b, n);
  p2pmotor_usb_info(&u);
  return u.estado == 2 ? ajUsbRecusa(u.motivo) : "Nenhum pendrive encontrado";
}
static const PsPagina *lgLugares(void) {
  static PsPagina p;
  static char d[2][160];
  int n = 0, g, l, v;
  lgLer(); v = lgVel(&g, &l);
  memset(&p, 0, sizeof p);
  p.peca = "armazenamento"; p.tit = "Armazenamento"; p.res = "Quanto espaço há e o que o Nuvio guarda."; p.chave = -1;
  LG_IT(PS_SUB, -1, -1, "Lugares");
  LG_IT(PS_LINHA, AJ_ARMAZENAMENTO, -1, "Esta TV", NULL, "aj_tv");
  LG_IT(PS_LINHA, LG_USB, -1, "Pendrive", lgPendrive(d[0], sizeof d[0]), "aj_usb");
  if (LG.l[LUGAR_USB].existe) {
    if (v == 2) snprintf(d[1], sizeof d[1], i18n("Gravou a %d Mbps e leu a %d Mbps"), g, l);
    LG_IT(PS_SUB, -1, -1, "Velocidade");
    LG_IT(PS_LINHA, LG_TESTE, -1, "Testar o pendrive", v == 1 ? "Testando…" : v == 2 ? d[1] : v == 3 ? "Não deu para gravar no pendrive." : "Grava, lê e apaga um arquivo de 32 MB", "aj_activity");
  } else if (LG.viu) {
    LG_IT(PS_SUB, -1, -1, "Como conectar um pendrive");
    LG_IT(PS_PASSO, -1, -1, "Use um pendrive com espaço livre", "A partir de 1 GB já serve. 32 GB ou mais é melhor.");
    LG_IT(PS_PASSO, -1, -1, "Ligue na entrada USB da TV", "De preferência a USB 3.0, a azul.");
#ifdef NV_WEBOS
    LG_IT(PS_NOTA, -1, -1, "Na LG, desligue a TV, coloque o pendrive e ligue de novo.", NULL, "aj_circle-alert");
#endif
  }
  LG_IT(PS_VIT, -1, -1);
  return &p;
}
static const PsPagina *lgUsos(void) {
  static PsPagina p;
  int n = 0;
  lgLer();
  memset(&p, 0, sizeof p);
  p.peca = "armusos"; p.tit = "O que vai para onde"; p.res = "Cada tipo de arquivo tem o seu lugar. Vale para o app inteiro."; p.chave = -1;
  LG_IT(PS_SUB, -1, -1, "Gravações da TV ao vivo");
  LG_IT(PS_FUNC, AJ_GRAV_LUGAR, -1);
  LG_IT(PS_SUB, -1, -1, "Cache de filmes");
  LG_IT(PS_FUNC, AJ_P2P_DESTINO, -1); LG_IT(PS_FUNC, AJ_P2P_LIMITE, -1); LG_IT(PS_FUNC, AJ_DIRECT_CACHE_USB, -1);
  LG_IT(PS_SUB, -1, -1, "Cópia dos ajustes");
  LG_IT(PS_FUNC, AJ_COPIA_AJUSTES, -1); LG_IT(PS_LINHA, AJ_COPIA_TRAZER, -1, "Trazer a cópia", NULL, "aj_undo-2");
  LG_IT(PS_VIT, -1, -1);
  return &p;
}
static const PsPagina *lgLiberar(void) {
  static PsPagina p;
  static char d[2][160];
  int n = 0;
  lgLer();
  memset(&p, 0, sizeof p);
  p.peca = "armliberar"; p.tit = "Liberar espaço"; p.res = "Apaga só o que o Nuvio baixa de novo."; p.chave = -1;
  LG_IT(PS_SUB, -1, -1, "Apagar agora");
  LG_IT(PS_LINHA, LG_FILMES, -1, "Cache de filmes", lgDetApagar(LG_FILMES, lgFilmes(), d[0], sizeof d[0]), "aj_film");
  LG_IT(PS_LINHA, LG_IMAGENS, -1, "Imagens e miniaturas", lgDetApagar(LG_IMAGENS, LG.l[LUGAR_TV].imagens, d[1], sizeof d[1]), "aj_image");
  LG_IT(PS_FUNC, AJ_LIMPAR_CACHE, -1);
  LG_IT(PS_SUB, -1, -1, "Sozinho");
  LG_IT(PS_FUNC, AJ_CACHE_AUTO, -1);
  LG_IT(PS_VIT, -1, -1);
  return &p;
}
// --- GRAVACOES: a lista de verdade, com o que fazer em cada uma -----------------------------
#define LG_AG_N 5
#define LG_GR_N 8
static DvrAgendamento lgAg[LG_AG_N];
static DvrGravacao lgGr[LG_GR_N];
static int lgAgN, lgGrN;
static void lgDia(time_t t, char *b, size_t n) {
  time_t h = time(NULL);
  struct tm a, c;
  b[0] = 0;
  if (!localtime_r(&t, &a) || !localtime_r(&h, &c)) return;
  if (a.tm_yday == c.tm_yday && a.tm_year == c.tm_year) snprintf(b, n, "%s", i18n("Hoje")); else strftime(b, n, "%d/%m", &a);
}
static void lgGravLer(void) {   // as salvas, da mais nova
  static Uint32 lido;
  static DvrGravacao *tudo;
  Uint32 t = SDL_GetTicks();
  int n, i, k;
  if (lido && t - lido < 1000u) return;
  lido = t ? t : 1;
  n = lgAgendadas(lgAg, LG_AG_N); lgAgN = n > LG_AG_N ? LG_AG_N : n;
  n = lgSalvas(NULL, 0); lgGrN = 0;
  if (n <= 0 || !(tudo = malloc((size_t)n * sizeof *tudo))) return;
  k = lgSalvas(tudo, n); if (k < n) n = k;
  for (i = n - 1; i >= 0 && lgGrN < LG_GR_N; i--) lgGr[lgGrN++] = tudo[i];
  free(tudo);
}
static const PsPagina *lgGravacoes(void) {
  static PsPagina p;
  static char d[LG_AG_N + LG_GR_N][220], motivo[200];
  int n = 0, i, pode = dvr_suportado(motivo, sizeof motivo);
  char a[32], b[16], e[16], c[24];
  lgLer(); lgGravLer();
  memset(&p, 0, sizeof p);
  p.peca = "gravacao"; p.tit = "Gravações"; p.chave = -1;
  p.res = pode ? "O que está agendado, o que já foi salvo e onde guardar." : motivo;
  if (pode) {
    LG_IT(PS_SUB, -1, -1, "Onde");
    LG_IT(PS_FUNC, AJ_GRAV_LUGAR, -1);
    LG_IT(PS_SUB, -1, -1, lgAgN ? "Agendadas" : "Nada agendado");
    if (!lgAgN) LG_IT(PS_NOTA, -1, -1, "No Guia, escolha um programa e aperte Gravar.", NULL, "aj_calendar-clock");
    for (i = 0; i < lgAgN; i++) {
      int op = LG_AGENDA - i;
      lgDia(lgAg[i].ini, a, sizeof a); pgHm(lgAg[i].ini, b, sizeof b); pgHm(lgAg[i].fim, e, sizeof e);
      if (LG.armado == op) snprintf(d[i], sizeof d[i], "%s", i18n(lgAg[i].estado == DVR_AG_GRAVANDO ? "OK de novo para a gravação. Qualquer seta cancela." : "OK de novo cancela. Qualquer seta desiste."));
      else snprintf(d[i], sizeof d[i], "%s · %s, %s–%s · %s", lgAg[i].canalNome, a, b, e, i18n(lgAg[i].estado == DVR_AG_GRAVANDO ? "Gravando" : lgAg[i].estado == DVR_AG_CONCLUIDO ? "Salva" : lgAg[i].estado == DVR_AG_ERRO ? "Falhou" : "Agendada"));
      LG_IT(PS_LINHA, (short)op, -1, lgAg[i].titulo[0] ? lgAg[i].titulo : lgAg[i].canalNome, d[i], lgAg[i].estado == DVR_AG_GRAVANDO ? "aj_circle-dot" : "aj_calendar-clock");
    }
    if (lgGrN) LG_IT(PS_SUB, -1, -1, "Salvas · OK toca, a seta para a direita apaga");
    for (i = 0; i < lgGrN; i++) {
      int op = LG_SALVA - i;
      char *q = d[LG_AG_N + i];
      lgDia(lgGr[i].ini, a, sizeof a);
      if (LG.armado == op) snprintf(q, sizeof d[0], "%s", i18n("OK apaga este programa. Qualquer seta cancela."));
      else snprintf(q, sizeof d[0], "%s · %s · %s · %s", lgGr[i].canalNome, a, lgTam(lgGr[i].bytes, c, sizeof c),
                    i18n(lgGr[i].smbEstado == DVR_SMB_ENVIADO ? "Copiada na rede" : lgGr[i].smbEstado == DVR_SMB_PENDENTE ? "Envio pendente" : lgGr[i].smbEstado == DVR_SMB_ERRO ? "O envio falhou" : strstr(lgGr[i].arquivoLocal, "/Nuvio/Gravacoes/") ? "No pendrive" : "Só nesta TV"));
      LG_IT(PS_LINHA, (short)op, -1, lgGr[i].titulo[0] ? lgGr[i].titulo : lgGr[i].canalNome, q, "aj_play");
    }
    LG_IT(PS_SUB, -1, -1, "Cópia na rede");
  }
  LG_IT(PS_FUNC, AJ_DVR_SMB_ATIVO, -1);
  LG_IT(PS_VIT, -1, -1);
  return &p;
}
// --- COPIA NA REDE: achar o NAS, entrar e escolher a pasta (OvbNn, i1A1y) -------------------
#define LG_NAS_N 6
#define LG_PASTA_N 10
static struct { atomic_int fio; int achou, listou, n, np, erroP; NasRede nas[LG_NAS_N]; DvrPasta pasta[LG_PASTA_N]; char erro[160]; } LR;   // fio: 1 procurando, 2 listando, 3/4 prontos
static NasRede lrNas[LG_NAS_N];     // so do fio
static DvrPasta lrPasta[LG_PASTA_N];
static int lrN;
static char lrErro[160];
static void *lrProcurar(void *u) { (void)u; lrN = lgProcurar(lrNas, LG_NAS_N); atomic_store(&LR.fio, 3); return NULL; }
static void *lrListar(void *u) { (void)u; lrErro[0] = 0; lrN = lgPastas(lrPasta, LG_PASTA_N, lrErro, sizeof lrErro); atomic_store(&LR.fio, 4); return NULL; }
static void lrPasso(void) {
  int f = atomic_load(&LR.fio);
  if (f == 3) { memcpy(LR.nas, lrNas, sizeof LR.nas); LR.n = lrN; LR.achou = 1; }
  else if (f == 4) { memcpy(LR.pasta, lrPasta, sizeof LR.pasta); LR.np = lrN > 0 ? lrN : 0; LR.erroP = lrN < 0; snprintf(LR.erro, sizeof LR.erro, "%s", lrErro); LR.listou = 1; }
  else return;
  atomic_store(&LR.fio, 0);
}
static void lrIniciar(int qual) {
  pthread_t t;
  if (atomic_load(&LR.fio)) return;
  if (qual == 1) { LR.n = 0; LR.achou = 0; } else { LR.np = 0; LR.listou = 0; }
  atomic_store(&LR.fio, qual);
  if (pthread_create(&t, NULL, qual == 1 ? lrProcurar : lrListar, NULL)) atomic_store(&LR.fio, 0); else pthread_detach(t);
}
static void lrPastaUsar(const char *nome) {   // so a pasta Nuvio e nossa: dentro da escolhida
  char p[128];
  snprintf(p, sizeof p, "%s%sNuvio", nome, nome[0] ? "/" : "");
  if (ajDvrSmbDefinirCampo(1, p)) { LR.np = LR.listou = 0; dvrSmbTesteMsg[0] = 0; uxNotificar("Pasta escolhida. Teste para conferir."); focar(psItemDe(AJ_DVR_SMB_TESTAR)); psLink = 0; }
  else uxNotificar("Não foi possível salvar. O valor anterior foi mantido.");
}
static const PsPagina *lgRede(void) {
  static PsPagina p;
  static char d[LG_NAS_N][120], motivo[200], host[160], share[128];
  int n = 0, i, f = atomic_load(&LR.fio), pode = dvr_suportado(motivo, sizeof motivo);
  host[0] = share[0] = 0;
  ajDvrSmbInfo(host, sizeof host, share, sizeof share, NULL, 0, NULL);
  lgLer();
  memset(&p, 0, sizeof p);
  p.peca = "gravrede"; p.tit = "Cópia na rede"; p.chave = -1;
  p.res = pode ? "Cada gravação ganha uma cópia no seu NAS ou computador." : motivo;
  if (pode) {
    LG_IT(PS_FUNC, AJ_DVR_SMB_ATIVO, -1);
    LG_IT(PS_SUB, -1, -1, "Onde está");
    LG_IT(PS_LINHA, LG_PROC, -1, "Procurar na rede", f == 1 ? "Procurando…" : LR.achou && !LR.n ? "Nada encontrado. Confira se ele está ligado ou digite o endereço." : "Acha os NAS e computadores ligados agora", "aj_radar");
    for (i = 0; i < LR.n; i++) {
      snprintf(d[i], sizeof d[i], "%s", LR.nas[i].url[0] ? LR.nas[i].url : i18n("Este aparelho está sem WebDAV."));
      LG_IT(PS_LINHA, (short)(LG_NAS - i), -1, LR.nas[i].nome, d[i], "aj_server");
    }
    LG_IT(PS_FUNC, AJ_DVR_SMB_HOST, -1); LG_IT(PS_FUNC, AJ_DVR_SMB_USER, -1); LG_IT(PS_FUNC, AJ_DVR_SMB_PASS, -1);
    LG_IT(PS_SUB, -1, -1, "Pasta");
    LG_IT(PS_LINHA, LG_PASTAS, -1, "Escolher a pasta", f == 2 ? "Abrindo o servidor…" : LR.listou && LR.erroP ? LR.erro : LR.listou && !LR.np ? "Nenhuma pasta à vista neste servidor." : share[0] ? share : "Mostra as pastas do servidor", "aj_folder-open");
    if (LR.listou && !LR.erroP) LG_IT(PS_LINHA, LG_CRIAR, -1, "Criar a pasta Nuvio", "Na raiz do servidor", "aj_plus");
    for (i = 0; i < LR.np; i++) LG_IT(PS_LINHA, (short)(LG_PASTA - i), -1, LR.pasta[i].nome, "O Nuvio cria a própria pasta dentro dela", "aj_folder");
    LG_IT(PS_FUNC, AJ_DVR_SMB_SHARE, -1); LG_IT(PS_FUNC, AJ_DVR_SMB_TESTAR, -1);
  }
  LG_IT(PS_VIT, -1, -1);
  return &p;
}
// --- ACERTAR A MINIATURA -------------------------------------------------------------------
static const PsPagina *lgAcertar(void) {
  static PsPagina p;
  static char est[200], ped[160];
  OpenSeekCompartInfo c;
  double pos;
  long off;
  int n = 0, i, tem = lgCompart(&c), nf = tem ? lgFotos(&pos, &off) : 0;
  long s = tem ? -c.offsetMs / 1000 : 0;
  memset(&p, 0, sizeof p);
  p.peca = "acertar"; p.tit = nf > 1 ? "Acertar a miniatura" : "As duas cenas estão iguais?"; p.res = nf > 1 ? "Escolha a cena em que o vídeo parou. Depois acerte os segundos, se precisar." : "Mova até a miniatura mostrar a mesma cena que o vídeo."; p.chave = -1;
  if (!tem) snprintf(est, sizeof est, "%s", i18n("Pause um vídeo com miniaturas compartilhadas e volte aqui."));
  else if (!s) snprintf(est, sizeof est, "%s", i18n("Sem ajuste: a miniatura está no tempo original."));
  else snprintf(est, sizeof est, i18n(s > 0 ? "Miniatura %ld s mais tarde" : "Miniatura %ld s mais cedo"), labs(s));
  if (nf > 1) {
    snprintf(ped, sizeof ped, i18n("Qual destas é a cena em que o vídeo parou, em %d:%02d?"), (int)pos / 60, (int)pos % 60);
    LG_IT(PS_SUB, -1, -1, ped);
    for (i = 0; i < nf; i++) LG_IT(PS_FOTO, (short)(LG_FOTO - i), -1, "");
  }
  LG_IT(PS_SUB, -1, -1, "A miniatura mostra uma cena que ainda vem");
  LG_IT(PS_BOTAO, AJ_OPENSEEK_AJ_M30, -1, "−30 s", NULL, "aj_chevrons-left"); LG_IT(PS_BOTAO, AJ_OPENSEEK_AJ_M5, -1, "−5 s", NULL, "aj_chevron-left"); LG_IT(PS_BOTAO, AJ_OPENSEEK_AJ_M1, -1, "−1 s", NULL, "aj_minus");
  LG_IT(PS_SUB, -1, -1, "A miniatura mostra uma cena que já passou");
  LG_IT(PS_BOTAO, AJ_OPENSEEK_AJ_P1, -1, "+1 s", NULL, "aj_plus"); LG_IT(PS_BOTAO, AJ_OPENSEEK_AJ_P5, -1, "+5 s", NULL, "aj_chevron-right"); LG_IT(PS_BOTAO, AJ_OPENSEEK_AJ_P30, -1, "+30 s", NULL, "aj_chevrons-right");
  LG_IT(PS_SUB, -1, -1, est);
  LG_IT(PS_BOTAO, AJ_OPENSEEK_DESFAZER, -1, "Voltar ao original", NULL, "aj_undo-2"); LG_IT(PS_BOTAO, AJ_OPENSEEK_REJEITAR, -1, "É outro filme", NULL, "aj_ban");
  LG_IT(PS_NOTA, -1, -1, "Vale só para este aparelho e este vídeo.", NULL, "aj_tv");
  return &p;
}
// Quanto as miniaturas ja andaram desde que foram guardadas, em segundos (mais = mais tarde).
static double lgAndou(long off) { OpenSeekCompartInfo c; return lgCompart(&c) ? (double)(off - c.offsetMs) / 1000.0 : 0; }
static void lgFotoEscolher(int i) {
  double pos;
  long off;
  if (i < 0 || i >= lgFotos(&pos, &off)) return;
  if (!lgMover(lround((pos - lgFotoT(i) - lgAndou(off)) * 1000.0))) uxNotificar("Não há fonte compartilhada para ajustar agora");
}
static void lgFoto(int op, GfxRect r, float foco, float a) {   // a imagem, o tempo dela e a marca da que esta valendo
  double pos, m = 1e9;
  long off;
  int i, k = LG_FOTO - op, certa = -1, n = lgFotos(&pos, &off);
  float h = r.w * 9.0f / 16.0f;
  char s[24];
  TxtLinha l;
  for (i = 0; i < n; i++) { double q = fabs(lgFotoT(i) + lgAndou(off) - pos); if (q < m) { m = q; certa = i; } }
  if (foco > 0.01f) foco_papel((GfxRect){ r.x - 5.0f, r.y - 5.0f, r.w + 10.0f, h + 10.0f }, 17, foco * a);
  lgFotoDes(k, (GfxRect){ r.x, r.y, r.w, h }, 13, a);
  snprintf(s, sizeof s, "%d:%02d", (int)lgFotoT(k) / 60, (int)lgFotoT(k) % 60);
  l = txt_linha_bruta(AJ_TEXTO(TXT_AJ_18), s, AJ_TX);
  if (k == certa) gfx_icone((GfxRect){ r.x + r.w * 0.5f - l.w * 0.5f - 28.0f, r.y + h + 13.0f, 20.0f, 20.0f }, "aj_check", GFX_TOK_RGB(NV_C_PRESSURE_OK), a);
  txt_desenhar_alpha(l, r.x + (r.w - l.w) * 0.5f, r.y + h + 23.0f - l.h * 0.5f, (k == certa ? 1.0f : 0.62f) * a);
}
// --- SEM ADD-ONS ---------------------------------------------------------------------------
static const PsPagina *lgSemAddons(void) {
  static PsPagina p;
  int n = 0;
  memset(&p, 0, sizeof p);
  p.peca = "addons"; p.tit = "Nenhum add-on por aqui ainda"; p.res = "Os add-ons trazem os catálogos, as fontes e as legendas."; p.chave = -1;
  LG_IT(PS_PASSO, -1, -1, "Abra a sua conta Nuvio", "No celular ou no computador.");
  LG_IT(PS_PASSO, -1, -1, "Instale os add-ons", "São os mesmos em todas as suas TVs.");
  LG_IT(PS_PASSO, -1, -1, "Sincronize aqui", "Leva alguns segundos.");
  LG_IT(PS_BOTAO, LG_SINC, -1, sync_estado() == SYNC_RODANDO ? "Sincronizando…" : "Sincronizar agora", NULL, "aj_refresh-cw");
  LG_IT(PS_BOTAO, AJ_ADDONS, -1, "Conectar ou importar", NULL, "aj_plus");
  return &p;
}
#include "ajustes_r2_tailnet.inc"
#undef LG_IT
static const PsPagina *psViva(const char *pc) {
  return !strcmp(pc, "armazenamento") ? lgLugares() : !strcmp(pc, "armusos") ? lgUsos() : !strcmp(pc, "armliberar") ? lgLiberar() :
         !strcmp(pc, "gravacao") ? lgGravacoes() : !strcmp(pc, "gravrede") ? lgRede() : !strcmp(pc, "acertar") ? lgAcertar() : !strcmp(pc, "tailnet") ? tnPagina() : !strcmp(pc, "addons") ? lgSemAddons() : NULL;
}
// No fim da linha, o que o OK faz: medir de novo ou apagar.
static const char *lgIcone(int op) { return op == LG_USB && LG_USB_TOCA ? "aj_chevron-right" : op == AJ_ARMAZENAMENTO || op == LG_USB ? "aj_refresh-cw" : op == LG_TESTE ? "aj_activity" : op == LG_FILMES || op == LG_IMAGENS || (op <= LG_AGENDA && op > LG_NAS) ? "aj_trash-2" : op == LG_PROC ? "aj_refresh-cw" : NULL; }
static DvrGravacao lgTocar;
static int lgTocarPediu;
int ajustes_pediu_gravacao(char *id, size_t nid, char *tit, size_t ntit, char *arq, size_t narq) {
  if (!lgTocarPediu) return 0;
  lgTocarPediu = 0;
  snprintf(id, nid, "%s", lgTocar.id); snprintf(tit, ntit, "%s", lgTocar.titulo[0] ? lgTocar.titulo : lgTocar.canalNome); snprintf(arq, narq, "%s", lgTocar.arquivoLocal);
  return 1;
}
// O30: OS VIDEOS DO PENDRIVE no cartao do lado. OK na linha inicia a leitura.
#define LG_USB_PASSO 92.0f

static int lgUsbNaLista(void) { return lgUsb.aberta && lgUsb.dentro; }
static void lgUsbFechar(void) {
  if (!lgUsb.aberta) return;
  lgUsb.aberta = lgUsb.dentro = lgUsb.quer = 0;
  usbvideos_fechar();
}
static void lgUsbAbrir(void) {
  if (!LG_USB_LISTA || perfil_infantil_ativo()) return;
  lgUsb.saiu = 0;
  lgUsb.aberta = 1;
  lgUsb.dentro = 0;
  lgUsb.quer = LG_USB_TOCA;
  lgUsb.foco = lgUsb.primeiro = 0;
  lgUsb.rol = lgUsb.rolV = 0;
  usbvideos_ler();
  usbvideos_vigiar_de_novo();
}
// "Voltar a lista" do player: a pagina ainda esta montada atras dele.
void ajustes_usb_voltar_lista(void) {
  psLink = LG_USB;
  lugares_medir(1);
  lgUsbAbrir();
}
static void lgUsbAtualizar(float dt, int red) {
  int e, n;
  float alvo;
  if (lgUsb.saiu && (!LG.l[LUGAR_USB].existe || SDL_GetTicks() - lgUsb.saiuEm > 4000u)) lgUsb.saiu = 0;
#ifdef NV_ANDROID
  // A resposta do dialogo do sistema: com permissao a lista abre; negada, a linha diz.
  { int r = usbvideos_acesso_passo();
    if (r == USBA_ABRIR && psLink == LG_USB) { lugares_medir(1); lgUsbAbrir(); } }
#endif
  if (!lgUsb.aberta) return;
  if (psLink != LG_USB || perfil_infantil_ativo()) { lgUsbFechar(); return; }
  e = usbvideos_estado();
  n = e == USBV_PRONTA ? usbvideos_n() : 0;
  if (e == USBV_PRONTA) {
    const UsbVideo *v = usbvideos_item(lgUsb.foco);
    // Retirado com a lista aberta: ela fecha, a linha avisa e o foco volta a ela.
    if (usbvideos_sumiu(v ? v->caminho : usbvideos_raiz(), SDL_GetTicks())) {
      lgUsbFechar();
      lgUsb.saiu = 1; lgUsb.saiuEm = SDL_GetTicks();
      lugares_medir(1);
      return;
    }
    if (lgUsb.quer && n > 0) lgUsb.dentro = 1;
  }
  if (e != USBV_LENDO) lgUsb.quer = 0;
  if (lgUsb.foco >= n) lgUsb.foco = n > 0 ? n - 1 : 0;
  alvo = (float)lgUsb.primeiro * LG_USB_PASSO;
  if (red) { lgUsb.rol = alvo; lgUsb.rolV = 0; } else lgUsb.rol = anim_mola2(&lgUsb.rolV, lgUsb.rol, alvo, dt, NV_MOTION_AJ_PAINEL_W);
}

// O subtitulo do cartao. O retorno e quantas linhas ha para desenhar neste quadro.
static int lgVideosResumo(char *s, size_t cap) {
  int e = usbvideos_estado(), n = usbvideos_n(), parcial = usbvideos_parcial();
  if (e == USBV_LENDO) snprintf(s, cap, "%s", i18n("Buscando…"));
  else if (e == USBV_SEM_PENDRIVE) snprintf(s, cap, "%s", i18n("Nenhum pendrive encontrado"));
  else if (e != USBV_PRONTA) snprintf(s, cap, "%s", i18n("Indisponível"));
  else if (!n) snprintf(s, cap, "%s", parcial ? i18n("Parcial") : i18n("Nenhum resultado"));
  else {
    char qtd[64];
    snprintf(qtd, sizeof qtd, n == 1 ? i18n("%d vídeo") : i18n("%d vídeos"), n);
    if (parcial || !LG_USB_TOCA) snprintf(s, cap, "%s · %s", parcial ? i18n("Parcial") : i18n("Prévia"), qtd);
    else snprintf(s, cap, "%s", qtd);
    return n;
  }
  return 0;
}

static void lgUsbPont(int i, int b) {
  (void)b;
  if (!LG_USB_TOCA || perguntaSair() || !lgUsb.aberta || i < 0 || i >= usbvideos_n()) return;
  lgUsb.dentro = 1; lgUsb.foco = i;
}

// As linhas: a mesma placa, o mesmo foco e a mesma mola das linhas da pagina.
static void lgVideosDes(GfxRect c, float y0) {
  int n = usbvideos_n(), vis = (int)((c.y + c.h - y0 - 24.0f + 8.0f) / LG_USB_PASSO), i, de;
  GfxRecorteAnt ra;
  if (vis < 1) vis = 1;
  if (lgUsb.foco < lgUsb.primeiro) lgUsb.primeiro = lgUsb.foco;
  if (lgUsb.foco >= lgUsb.primeiro + vis) lgUsb.primeiro = lgUsb.foco - vis + 1;
  if (lgUsb.primeiro > n - vis) lgUsb.primeiro = n > vis ? n - vis : 0;
  de = (int)(lgUsb.rol / LG_USB_PASSO);
  if (de < 0) de = 0;
  ra = gfx_recorte_dentro(c.x + 8.0f, y0 - 6.0f, c.w - 16.0f, (float)vis * LG_USB_PASSO - 8.0f + 12.0f);
  for (i = de; i < n && i <= de + vis; i++) {
    const UsbVideo *v = usbvideos_item(i);
    GfxRect r = { c.x + 24.0f, y0 + (float)i * LG_USB_PASSO - lgUsb.rol, c.w - 48.0f, 84.0f };
    R2Foco *fo = r2FocoDe(R2F_PAG + 1000 + i, lgUsb.dentro && i == lgUsb.foco);
    float f = 0, yc = r.y + r.h * 0.5f;
    char det[32] = "";
    TxtLinha t;
    if (fo) { f = r2FocoV(fo); r2Erguer(r, fo); r2PlacaDesenhar(r, f); r2Tinta = r2TintaDe(f); }
    acNeutraFunda(r, PN_CARTAO_R / r.h, 1.0f - f);
    ajIcone("aj_film", r.x + 24.0f, yc - 14.0f, 28.0f, 0.88f + 0.12f * f);
    if (v->temporada) snprintf(det, sizeof det, "S%02dE%02d", v->temporada, v->episodio);
    else if (v->episodio) snprintf(det, sizeof det, "E%02d", v->episodio);
    else if (v->ano) snprintf(det, sizeof det, "%d", v->ano);
    t = txt_linha_corta_bruta(AJ_TEXTO(TXT_G23B), v->titulo, AJ_TX, r.w - 150.0f);
    txt_desenhar_alpha(t, r.x + 72.0f, (det[0] ? yc - 14.0f : yc) - t.h * 0.5f, 1.0f);
    if (det[0]) { t = txt_linha_bruta(AJ_TEXTO(TXT_AJ_18), det, AJ_TX); txt_desenhar_alpha(t, r.x + 72.0f, yc + 15.0f - t.h * 0.5f, 0.62f); }
    if (LG_USB_TOCA) ajIcone("aj_play", r.x + r.w - 46.0f, yc - 11.0f, 22.0f, 0.5f + 0.5f * f);
    r2Tinta = 0;
    if (fo) gfx_sem_transformar();
    if (LG_USB_TOCA && triNavPonteiroLivre()) ponteiro_alvo_faixa(r.x, r.y, r.w, r.h, y0, y0 + (float)vis * LG_USB_PASSO, lgUsbPont, NULL, i, 0);
  }
  gfx_recorte_voltar(ra);
}

// 1 = a tecla ja foi. O resto segue o caminho das paginas.
static int lgEvento(SDL_Keycode k) {
  int q = psLink == LG_FILMES ? LUGAR_FILMES : psLink == LG_IMAGENS ? LUGAR_IMAGENS : 0, ok = 1;
  if (psLink == LG_USB && lgUsb.dentro) {   // o foco na lista de videos
    SDL_Keycode seta = pgPnSeta(k);
    if (uxVoltar(k) || seta == SDLK_LEFT) lgUsb.dentro = 0;   // volta a linha Pendrive
    else if (seta == SDLK_UP || seta == SDLK_DOWN) {
      int passo = seta == SDLK_DOWN ? 1 : -1, i = lgUsb.foco + passo;
      if (i >= 0 && i < usbvideos_n()) lgUsb.foco = i; else r2Bater(passo);
    } else if (uxOk(k)) {
      if (!usbvideos_tocar(lgUsb.foco)) uxNotificar("Indisponível");
    } else if (seta != SDLK_RIGHT) return 0;
    return 1;
  }
  if (psLink == LG_USB && lgUsb.aberta && uxVoltar(k)) {
    lgUsbFechar();
    return 1;
  }
  if (!uxOk(k)) {
    int tinha = LG.armado, i = LG_SALVA - psLink;
    LG.armado = 0;
    if (k == SDLK_RIGHT && !tinha && i >= 0 && i < lgGrN) { LG.armado = psLink; snprintf(LG.id, sizeof LG.id, "%s", lgGr[i].id); return 1; }
    return tinha && (uxVoltar(k) || k == SDLK_LEFT);
  }
  // A chave da copia mora em Programas e aparece tambem na Copia na rede: muda aqui mesmo.
  if (psLink == 1000 + AJ_DVR_SMB_ATIVO && !inativa(AJ_DVR_SMB_ATIVO)) { if (!definirValorDireto(AJ_DVR_SMB_ATIVO, lig(AJ_DVR_SMB_ATIVO))) uxNotificar("Não foi possível salvar. O valor anterior foi mantido."); return 1; }
  if (psLink > LG_USB || psLink <= LG_FIM) return 0;
  if (psLink == LG_USB) {
    lugares_medir(1);
#ifdef NV_ANDROID
    if (LG_USB_LISTA) {
      int r = usbvideos_acesso_ok(perfil_infantil_ativo());
      if (r == USBA_ABRIR) lgUsbAbrir();
      else if (r == USBA_NADA) lgUsbFechar();
    }
#else
    lgUsbAbrir();
#endif
    return 1;
  }
  if (psLink <= LG_TN_PAR && psLink > LG_AGENDA) { tnUsar(LG_TN_PAR - psLink); return 1; }
  if (psLink == LG_PROC) { lrIniciar(1); return 1; }
  if (psLink == LG_PASTAS) { if (atomic_load(&LR.fio) != 2) lrIniciar(2); return 1; }
  if (psLink == LG_CRIAR) { lrPastaUsar(""); return 1; }
  if (psLink <= LG_FOTO) { lgFotoEscolher(LG_FOTO - psLink); return 1; }
  if (psLink <= LG_PASTA) { int i = LG_PASTA - psLink; if (i < LR.np) lrPastaUsar(LR.pasta[i].nome); return 1; }
  if (psLink <= LG_NAS) {
    int i = LG_NAS - psLink;
    if (i >= LR.n) return 1;
    if (!LR.nas[i].url[0]) { uxNotificar("Este aparelho está sem WebDAV."); return 1; }
    if (!definirValorDireto(AJ_DVR_SMB_ATIVO, 0) || !ajDvrSmbDefinirCampo(0, LR.nas[i].url)) { uxNotificar("Não foi possível salvar. O valor anterior foi mantido."); return 1; }
    LR.np = LR.listou = 0; dvrSmbTesteMsg[0] = 0;
    uxNotificar("Agora digite o usuário e a senha dele.");
    psLink = 0; focar(psItemDe(AJ_DVR_SMB_USER));
    return 1;
  }
  { int i = LG_SALVA - psLink;   // OK toca; com a seta para a direita, OK apaga
    if (i >= 0 && i < lgGrN && LG.armado != psLink) {
      if (!lgGr[i].arquivoLocal[0] || access(lgGr[i].arquivoLocal, R_OK)) uxNotificar("Arquivo de gravação indisponível");
      else { lgTocar = lgGr[i]; lgTocarPediu = 1; }
      return 1;
    } }
  if (psLink == LG_SINC) { if (sync_estado() != SYNC_RODANDO) sync_iniciar(); return 1; }
  if (psLink == LG_TESTE) {
    if (lgTocando()) uxNotificar("Feche o vídeo antes de testar o pendrive."); else lugares_testar();
    return 1;
  }
  if (q) {
    if (!LG.viu || lgApagando()) return 1;
    if ((q == LUGAR_FILMES ? lgFilmes() : LG.l[LUGAR_TV].imagens) < (1u << 20)) { uxNotificar("Nada para apagar"); return 1; }
    if (q == LUGAR_FILMES && lgTocando()) { uxNotificar("Feche o vídeo antes de apagar o cache de filmes."); return 1; }
  }
  { int ag = LG_AGENDA - psLink, gr = LG_SALVA - psLink;
    char id[96] = "";
    if (gr >= 0 && gr < lgGrN) snprintf(id, sizeof id, "%s", lgGr[gr].id);
    else if (ag >= 0 && ag < lgAgN) snprintf(id, sizeof id, "%.60s@%lld", lgAg[ag].canalId, (long long)lgAg[ag].ini);
    else if (!q) return 1;
    // A lista pode andar entre um OK e outro: o segundo so vale para o mesmo item.
    if (LG.armado != psLink || strcmp(LG.id, id)) { LG.armado = psLink; snprintf(LG.id, sizeof LG.id, "%s", id); return 1; }
    LG.armado = 0;
    ok = q ? lgApagar(q) : gr >= 0 && gr < lgGrN ? lgApagarGrav(id) : lgCancelar(&lgAg[ag]); }
  if (!ok) uxNotificar("Não foi possível agora. Tente novamente.");
  return 1;
}
// O lugar que a vitrine mostra: o que tem o foco, ou onde esta o que vai sair.
static int lgLugar(void) {
  int usb = LG.l[LUGAR_USB].existe;
  if (psLink == LG_TESTE) return LUGAR_USB;
  if (focoOp == AJ_GRAV_LUGAR || lgPeca(psQuer(), "gravacao")) return usb && !valor[AJ_GRAV_LUGAR] ? LUGAR_USB : LUGAR_TV;
  if (psLink == LG_USB) return LUGAR_USB;
  if (psLink == LG_FILMES || focoOp == AJ_P2P_DESTINO || focoOp == AJ_P2P_LIMITE || focoOp == AJ_DIRECT_CACHE_USB)
    if (psLink != LG_IMAGENS && usb && (psLink != LG_FILMES || LG.l[LUGAR_USB].filmes >= LG.l[LUGAR_TV].filmes)) return LUGAR_USB;
  return LUGAR_TV;
}
static uint64_t lgParte(const Lugar *l, int i) {
  uint64_t us = l->total > l->livre ? l->total - l->livre : 0, nosso = l->gravacoes + l->pausa + l->filmes + l->imagens;
  return i == 0 ? l->gravacoes : i == 1 ? l->pausa + l->imagens : i == 2 ? l->filmes : us > nosso ? us - nosso : 0;
}
// --- O MAPA: cada uso ligado ao seu lugar (F5ZE4) -------------------------------------------
enum { LU_GRAV = 0, LU_PAUSA, LU_FILMES, LU_COPIA, LU_N };
static float lgFio[LU_N], lgFioV[LU_N];
static int lgDestino(int u) {   // LUGAR_*, ou -1 = nao guarda
  int usb = LG.l[LUGAR_USB].existe;
  if (u == LU_GRAV) return !dvrSmbSuportado() ? -1 : usb && !valor[AJ_GRAV_LUGAR] ? LUGAR_USB : LUGAR_TV;
  if (u == LU_PAUSA) return usb && ajustes_timeshift_local() ? LUGAR_USB : -1;
  if (u == LU_FILMES) return usb && ajustes_p2p_ligado() && ajustes_p2p_usb() ? LUGAR_USB : LUGAR_TV;
  return usb && lig(AJ_COPIA_AJUSTES) ? LUGAR_USB : -1;
}
static float lgAlvoY(int lugar) { return lugar == LUGAR_USB ? 110.0f : 300.0f; }
static void lgMapaAtualizar(float dt, int red) {
  int i, d;
  for (i = 0; i < LU_N; i++) {
    float a = (d = lgDestino(i)) < 0 ? lgFio[i] : lgAlvoY(d);
    if (red || lgFio[i] <= 0) { lgFio[i] = a > 0 ? a : lgAlvoY(LUGAR_TV); lgFioV[i] = 0; } else lgFio[i] = anim_mola2(&lgFioV[i], lgFio[i], a, dt, NV_MOTION_AJ_PAINEL_W);
  }
}
static void lgMapa(GfxRect r) {
  static const char *const NOME[LU_N] = { "Gravações", "Pausa da TV ao vivo", "Cache de filmes", "Cópia dos ajustes" }, *const IC[LU_N] = { "aj_circle-dot", "aj_rotate-ccw", "aj_film", "aj_settings" };
  static const char *const TXT[LU_N][3] = {
    { "Grava nesta TV. Cabe pouco: um pendrive guarda bem mais.", "Grava direto no pendrive. Se ele sair, continua nesta TV.", "Esta TV não deixa o app gravar programas." },
    { "", "Dá para pausar e voltar o canal. Some quando você troca de canal.", "Para pausar o canal, conecte um pendrive e ligue em TV ao vivo › Se o canal não abre." },
    { "Usa um pouco do espaço desta TV enquanto toca.", "Filmes abrem e avançam mais rápido, sem ocupar esta TV.", "" },
    { "", "Uma cópia por semana, com as quatro últimas. Senhas e chaves não entram.", "Os ajustes ficam só na sua conta." } };
  int foco = focoOp == AJ_GRAV_LUGAR ? LU_GRAV : focoOp == AJ_COPIA_AJUSTES || focoOp == AJ_COPIA_TRAZER ? LU_COPIA : LU_FILMES, i, d;
  float x = r.x + 30.0f, y = r.y + 30.0f, w = r.w - 60.0f, wu = w * 0.45f, wl = w * 0.36f, xl = x + w - wl, h;
  char b[80];
  TxtLinha l;
  acCartaoDes(r, AC_NEUTRO, 1);
  { float gx = pcX0, gy = pcY0, gk = pcK;
    int v;
    pcX0 = x; pcY0 = y; pcK = 1;
    for (v = 0; v < 2; v++) for (i = 0; i < LU_N; i++) {   // o fio em foco por cima
      float a = 44.0f + 94.0f * (float)i, m = (wu + w - wl) * 0.5f;
      if ((i == foco) != v || lgDestino(i) < 0) continue;
      pcTraco(pcD("M%g %gC%g %g %g %g %g %g", (double)wu, (double)a, (double)m, (double)a, (double)m, (double)lgFio[i], (double)(w - wl), (double)lgFio[i]), PC_C(NV_C_GLASS_FG), v ? 4.0f : 3.0f, v ? 1.0f : 0.24f);
    }
    pcX0 = gx; pcY0 = gy; pcK = gk; }
  for (i = 0; i < LU_N; i++) {
    GfxRect q = { x, y + 10.0f + 94.0f * (float)i, wu, 68.0f };
    int v = i == foco, off = lgDestino(i) < 0;
    float a = off && !v ? 0.45f : 1.0f;
    if (v) foco_papel(q, 18, 1); else gfx_cor(q, 18.0f / q.h, 1, 1, 1, 0.08f);
    gfx_icone((GfxRect){ q.x + 16.0f, q.y + 22.0f, 24.0f, 24.0f }, IC[i], GFX_TOK_RGB(v ? foco_tinta() : NV_C_GLASS_FG), a);
    l = v ? txt_linha_corta_bruta(AJ_TEXTO(TXT_G21B), i18n(NOME[i]), GFX_TOK_BYTES(foco_tinta()), 255, wu - 64.0f) : txt_linha_corta_bruta(AJ_TEXTO(TXT_AJ_SUB), i18n(NOME[i]), AJ_TX, wu - 64.0f);
    txt_desenhar_alpha(l, q.x + 52.0f, q.y + 34.0f - l.h * 0.5f, a);
  }
  for (i = 0; i < LUGAR_N; i++) {
    int k = i ? LUGAR_TV : LUGAR_USB, on = lgDestino(foco) == k, tem = LG.l[k].existe;
    GfxRect q = { xl, y + lgAlvoY(k) - 38.0f, wl, 76.0f };
    gfx_cor(q, 18.0f / q.h, 1, 1, 1, on ? 0.20f : 0.08f);
    gfx_icone((GfxRect){ q.x + 16.0f, q.y + 26.0f, 24.0f, 24.0f }, k == LUGAR_USB ? "aj_usb" : "aj_tv", GFX_TOK_RGB(NV_C_GLASS_FG), tem ? 1 : 0.45f);
    l = ajTxtC(TXT_G21B, k == LUGAR_USB ? "Pendrive" : "Esta TV", wl - 64.0f); txt_desenhar_alpha(l, q.x + 52.0f, q.y + (tem ? 26.0f : 38.0f) - l.h * 0.5f, tem ? 1 : 0.45f);
    if (tem) { char t[24]; snprintf(b, sizeof b, i18n("%s livres"), lgTam(LG.l[k].livre, t, sizeof t)); l = txt_linha_corta_bruta(AJ_TEXTO(TXT_AJ_18), b, AJ_TX, wl - 64.0f); txt_desenhar_alpha(l, q.x + 52.0f, q.y + 52.0f - l.h * 0.5f, 0.66f); }
  }
  d = lgDestino(foco);
  { const char *t = TXT[foco][d < 0 ? 2 : d];
    h = txt_bloco(TXT_AJ_SUB, i18n(t), 0, 0, 0, 0, -4000, w, 28, 0, 3);
    snprintf(b, sizeof b, "%s", i18n(NOME[foco]));
    l = txt_linha_corta_bruta(AJ_TEXTO(TXT_G30B), b, AJ_TX, w);
    txt_desenhar_alpha(l, x, r.y + r.h - 30.0f - h - 46.0f, 1);
    psTexto(TXT_AJ_SUB, i18n(t), x, r.y + r.h - 30.0f - h, w, 28.0f, 0.78f, 3); }
}
static void lgAtualizar(float dt, int red) {
  const Lugar *l;
  int i;
  lgUsbAtualizar(dt, red);
  lgMapaAtualizar(dt, red);
  if (!lgEh(psQuer())) { memset(lgB, 0, sizeof lgB); memset(lgV, 0, sizeof lgV); LG.armado = 0; return; }
  l = &LG.l[lgLugar()];
  for (i = 0; i < 4; i++) {
    float a = l->existe && l->total ? (float)((double)lgParte(l, i) / (double)l->total) : 0;
    if (red) { lgB[i] = a; lgV[i] = 0; } else lgB[i] = anim_mola2(&lgV[i], lgB[i], a, dt, NV_MOTION_AJ_PAINEL_W);
  }
}
static void lgVitrine(GfxRect r) {
  int vg, vl, ve = lgVel(&vg, &vl), grav = lgPeca(psPag, "gravacao");
  static const unsigned COR[] = { NV_C_GLASS_FG, NV_C_AJ_PECA_8FB8FF, NV_C_AJ_PECA_B79CFF, NV_C_AJ_PECA_5C6270 };
  if (lgPeca(psPag, "armusos")) { lgMapa(r); return; }
  if (lgPeca(psPag, "tailnet")) { tnVitrine(r); return; }
  if (lgPeca(psPag, "gravrede")) {
    int ok = lig(AJ_DVR_SMB_ATIVO) && ajDvrSmbInfo(NULL, 0, NULL, 0, NULL, 0, NULL);
    tnPonte(r, "aj_server", ok, "A TV grava, o NAS guarda", "Precisa do WebDAV ligado. No Synology, instale o WebDAV Server. No QNAP, ligue em Painel de Controle.");
    return;
  }
  int q = lgLugar(), i, sai = psLink == LG_FILMES ? 2 : psLink == LG_IMAGENS ? 1 : -1;
  const Lugar *l = &LG.l[q];
  const char *const NOME[] = { "Gravações", q == LUGAR_USB ? "Pausa da TV ao vivo" : "Imagens e miniaturas", "Cache de filmes", "Outros arquivos" };
  const char *tit, *txt;
  char a[24], c[24], s[120], t[120];
  float x = r.x + 30.0f, w = r.w - 60.0f, y = r.y + 30.0f, bx;
  TxtLinha n;
  acCartaoDes(r, AC_NEUTRO, 1);
  gfx_cor((GfxRect){ x, y, 76.0f, 76.0f }, 0.26f, 1, 1, 1, 0.08f);
  gfx_icone((GfxRect){ x + 20.0f, y + 20.0f, 36.0f, 36.0f }, q == LUGAR_USB ? "aj_usb" : "aj_tv", GFX_TOK_RGB(NV_C_GLASS_FG), 1);
  n = ajTxtC(TXT_G30B, q == LUGAR_USB ? "Pendrive" : "Esta TV", w - 100.0f);
  txt_desenhar_alpha(n, x + 96.0f, y + 22.0f - n.h * 0.5f, 1);
  int previa = psLink == LG_USB && lgUsb.aberta && !perfil_infantil_ativo();
  int videos = 0;
  if (previa) videos = lgVideosResumo(s, sizeof s);
  else if (!LG.viu) snprintf(s, sizeof s, "%s", i18n("Medindo…"));
  else if (!l->existe) snprintf(s, sizeof s, "%s", i18n("Nenhum pendrive encontrado"));
  else snprintf(s, sizeof s, i18n("%s usados de %s"), lgTam(l->total - l->livre, a, sizeof a), lgTam(l->total, c, sizeof c));
  n = txt_linha_corta_bruta(AJ_TEXTO(TXT_AJ_SUB), s, AJ_TX, w - 100.0f);
  txt_desenhar_alpha(n, x + 96.0f, y + 56.0f - n.h * 0.5f, 0.78f);
  y += 98.0f;
  if (previa) {
    if (videos) lgVideosDes(r, r.y + 130.0f);
    return;
  }
  gfx_cor((GfxRect){ x, y, w, 40.0f }, 0.30f, 1, 1, 1, 0.08f);
  { GfxRecorteAnt ra = gfx_recorte_dentro(x, y, w, 40.0f);
    for (bx = x, i = 0; i < 4; i++) {
      float bw = lgB[i] * w;
      if (bw < 0.5f) continue;
      if (bw < 4.0f) bw = 4.0f;
      gfx_cor((GfxRect){ bx, y, bw, 40.0f }, fminf(12.0f / 40.0f, 0.5f * bw / 40.0f), GFX_TOK_RGB(COR[i]), sai == i ? 0.35f : 1);
      bx += bw + 3.0f;
    }
    gfx_recorte_voltar(ra); }
  y += 62.0f;
  if (LG.viu && l->existe) for (i = 0; i < 4; i++) {
    uint64_t v = lgParte(l, i);
    if (v < (1u << 20) && i < 3) continue;
    gfx_cor((GfxRect){ x, y + 16.0f, 16.0f, 16.0f }, 0.31f, GFX_TOK_RGB(COR[i]), 1);
    n = ajTxtC(TXT_AJ_SUB, NOME[i], w - 220.0f); txt_desenhar_alpha(n, x + 30.0f, y + 24.0f - n.h * 0.5f, 1);
    lgTam(v, a, sizeof a);
    if (sai == i) snprintf(t, sizeof t, i18n("vai sair, %s"), a); else snprintf(t, sizeof t, "%s", a);
    n = txt_linha_bruta(AJ_TEXTO(TXT_G21B), t, AJ_TX); txt_desenhar_alpha(n, x + w - n.w, y + 24.0f - n.h * 0.5f, 1);
    y += 48.0f;
  }
  if (!LG.viu) return;
  if (!l->existe) { tit = i18n("Conecte um pendrive"); 
#ifdef NV_ANDROID
    txt = "Com ele, dá para guardar o cache de filmes sem ocupar esta TV.";
#else
    txt = "Com ele, dá para pausar a TV ao vivo e guardar filmes sem ocupar esta TV. Na LG, conecte antes de ligar a TV.";
#endif
  }
  else if (sai >= 0) { tit = i18n("Pode apagar sem medo"); txt = "O Nuvio baixa de novo quando precisar. Contas, progresso e gravações ficam."; }
  else if (psLink == LG_TESTE && ve == 2) {
    tit = i18n(vl >= 120 ? "Rápido o bastante para 4K" : vl >= 40 ? "Bom para filmes em HD" : "Lento para guardar filmes");
    txt = vg >= 12 ? "Também acompanha a pausa e a gravação de um canal em HD." : "Para pausar ou gravar a TV ao vivo, use um pendrive mais rápido.";
  }
  else if (grav && dvrSmbSuportado()) {   // 8 Mbps por hora de canal em HD: 3,4 GB
    int hr = (int)(l->livre / (3600ull << 20));
    snprintf(t, sizeof t, i18n("Cabem %d horas em HD"), hr); tit = hr ? t : i18n("Cabe menos de 1 hora");
    txt = q == LUGAR_USB ? "Grava direto no pendrive. Se ele sair, continua nesta TV." : "Um pendrive guarda bem mais. O que já foi gravado fica onde está.";
  }
  else {
    snprintf(s, sizeof s, i18n("%s livres"), lgTam(l->livre, a, sizeof a)); tit = s;
    txt = q == LUGAR_USB ? "Tire o pendrive só quando nada estiver tocando ou gravando nele."
        : l->livre < (1ull << 30) ? "Pouco espaço. Vale apagar o cache ou usar um pendrive." : "Espaço de sobra para imagens e para o cache.";
  }
  { float h = txt_bloco(TXT_AJ_SUB, i18n(txt), 0, 0, 0, 0, -4000, w, 28, 0, 3);
    n = txt_linha_corta_bruta(AJ_TEXTO(TXT_G30B), tit, AJ_TX, w);
    txt_desenhar_alpha(n, x, r.y + r.h - 30.0f - h - 46.0f, 1);
    psTexto(TXT_AJ_SUB, i18n(txt), x, r.y + r.h - 30.0f - h, w, 28.0f, 0.78f, 3); }
}
// --- A COPIA DOS AJUSTES (XUBxJ): so escolhas e numeros que a conta ja leva. Nada de senha ----
static char *lgCopiaTexto(void) {
  size_t cap = 64 + (size_t)AJ_N * 64, n;
  char *t = malloc(cap);
  int op;
  if (!t) return NULL;
  n = (size_t)snprintf(t, cap, "NUVIO-AJUSTES 1\n");
  for (op = 0; op < AJ_N && n + 80 < cap; op++) if (ajustePortavel(op)) n += (size_t)snprintf(t + n, cap - n, "%s %d\n", CHAVE[op], valor[op]);
  return t;
}
static char *lgCopiaLinha(char **resto) {
  char *s = *resto, *fim;
  if (!s) return NULL;
  fim = strchr(s, '\n');
  if (fim) {
    *fim = '\0';
    *resto = fim + 1;
  } else {
    *resto = NULL;
  }
  return s;
}
static int lgCopiaAplicar(char *t) {   // quantos mudaram; -1 = nao e uma copia
  int mudou = 0, v, op;
  char *l, *q = t, c[80];
  if (strncmp(t, "NUVIO-AJUSTES 1\n", 16)) return -1;
  for (lgCopiaLinha(&q); (l = lgCopiaLinha(&q)); ) {
    if (sscanf(l, "%79s %d", c, &v) != 2) continue;
    for (op = 0; op < AJ_N; op++) if (ajustePortavel(op) && !strcmp(CHAVE[op], c)) {
      if (valor[op] != v && v >= 0 && limita(op, v) == v && definirValorDireto(op, v)) mudou++;
      break;
    }
  }
  return mudou;
}
static const char *lgCopiaData(void) {
  static char b[40];
  char d[16];
  int a, m, dia;
  if (!lugares_copia_data(d, sizeof d) || sscanf(d, "%d-%d-%d", &a, &m, &dia) != 3) return i18n("Nenhuma cópia no pendrive");
  snprintf(b, sizeof b, i18n("Cópia de %02d/%02d/%d"), dia, m, a);
  return b;
}
static void lgTrazer(void) {
  char d[16], m[120], *t = lugares_copia_ler(d, sizeof d);
  int n;
  if (!t) { uxNotificar("Nenhuma cópia no pendrive"); return; }
  if (perfil_infantil_ativo() || pfTravado()) { free(t); uxNotificar("Indisponível em perfil infantil."); return; }
  n = lgCopiaAplicar(t); free(t);
  if (n < 0) uxNotificar("Esta cópia não pode ser lida.");
  else if (!n) uxNotificar("Esta TV já está igual à cópia.");
  else { snprintf(m, sizeof m, i18n("%d ajustes trazidos da cópia"), n); uxNotificar(m); }
}
void ajustes_abrir_no_armazenamento(void) { ajustes_abrir_opcao(AJ_COPIA_AJUSTES); }
int ajustes_lugares_passo(Uint32 agora, int ocupado) {
  static Uint32 copiou;
  int ev;
  dvrTesteRecolher(); lrPasso();
  dvr_definir_so_tv(valor[AJ_GRAV_LUGAR] == 1);
  ev = lugares_passo(agora, lig(AJ_CACHE_AUTO), ocupado);
  // Uma vez por hora pergunta; lugares.c so escreve se a ultima tem uma semana.
  if (lig(AJ_COPIA_AJUSTES) && !ocupado && !edPerfil && agora > 60000u && (!copiou || agora - copiou > 3600000u || ev > 0)) {
    char *t = lgCopiaTexto();
    copiou = agora;
    if (t) { lugares_copiar(t, 0); free(t); }
  }
  return ev;
}
