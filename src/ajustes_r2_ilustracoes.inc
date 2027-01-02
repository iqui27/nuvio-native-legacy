// Fluxo 08 · páginas de serviço. As imagens são as do catálogo de Ajustes da TV.
static void afAvatar(GfxRect r, int i, float a);
static void psCabecalho(GfxRect b, const char *tit, const char *res, float w, float a);
static void psLegenda(TxtEstilo estilo, const char *s, float x, float cy, float w, float a, int centro) {
  TxtLinha t = txt_linha_corta_bruta(AJ_TEXTO(estilo), s, AJ_TX, w);
  txt_desenhar_alpha(t, x + (centro ? (w - t.w) * 0.5f : 0), cy - t.h * 0.5f, a);
}
static void psAvatar(GfxRect r, float a) {
  int i;
  GfxRect foto = { r.x + 14, r.y + 16, 112, 112 };
  for (i = 0; i < perfis_n(); i++) if (perfis_item(i)->indice == perfis_ativo()) break;
  if (i < perfis_n()) afAvatar(foto, i, a);
  else {
    gfx_cor(foto, 0.5f, GFX_TOK_RGB(NV_C_AVATAR_VIOLET), a);
    ajIcone("aj_user-round", foto.x + 30, foto.y + 30, 52, a);
  }
}
static void psIdentidade(GfxRect r, float foco, float a) {
  int estado = sync_estado(), completo = sync_resumo_completo();
  float x = r.x + 10, w = r.w - 20;
  unsigned cor = completo ? NV_C_PRESSURE_OK : estado == SYNC_FALHOU || sync_servidor_fora() ? NV_C_PRESSURE_CRIT :
                 estado == SYNC_RODANDO || estado == SYNC_PRONTO ? NV_C_PRESSURE_WARN : NV_C_GLASS_FG_38;
  psLegenda(TXT_VOD_38B, textoLeitura(AJ_PERFIL_ATIVO), x, r.y + 39, w, a, 0);
  gfx_cor((GfxRect){x, r.y + 75, 10, 10}, 0.5f, GFX_TOK_RGB(cor), estado == SYNC_PRONTO || estado == SYNC_FALHOU || estado == SYNC_RODANDO ? a : 0.35f*a);
  psLegenda(TXT_AJ_18, completo && foco < 0.5f ? i18n("Tudo sincronizado com a sua conta") :
            textoLeitura(AJ_SYNC), x + 20, r.y + 80, w - 20, a, 0);
  psLegenda(TXT_AJ_TEXTO, i18n("Para trocar de perfil, volte à tela de perfis."), x, r.y + 114, w, 0.8f * a, 0);
}
static void psArte(GfxRect r, int n, float raio, float a) {
  char rel[48], caminho[1100];
  snprintf(rel, sizeof rel, "ajustes/%d.jpg", n);
  gfx_arte_caminho(rel, caminho, sizeof caminho);
  ajImg(caminho, r, raio, a);
}
static void psVotos(GfxRect r, float a) {
  float k = fminf(1, r.w / 1020), x = r.x + (r.w - 880*k)*0.5f, y = r.y + (r.h - 288*k)*0.5f;
  int i;
  acNeutraFunda(r, 26 / r.h, a);
  for (i = 0; i < 2; i++) {
    float l = x + 198*k*i;
    gfx_cor((GfxRect){l,y,144*k,288*k}, 0.095f, 0,0,0, a);
    psArte((GfxRect){l+8*k,y+9*k,128*k,209*k}, 1, 19*k, a);
    gfx_icone((GfxRect){l+24*k,y+237*k,29*k,29*k}, "aj_x", GFX_TOK_RGB(NV_C_GLASS_FG), .62f*a);
    gfx_icone((GfxRect){l+88*k,y+236*k,30*k,30*k}, "aj_heart", GFX_TOK_RGB(NV_C_PRESSURE_OK), a);
  }
  ajIcone("aj_arrow-right", x+378*k, y+124*k, 40*k, .82f*a);
  psArte((GfxRect){x+450*k,y+23*k,430*k,242*k}, 0, 18*k, a);
}
static void psCompararPont(int i, int b) { (void)b; psCompararFoco = i; }
static void psComparar(GfxRect b, float a) {
  static const char *const linhas[][3] = {
    {"Marca o que você viu", "Sim", "Sim"},
    {"Continua de onde parou", "Sim", "Sim"},
    {"Lista para ver depois", "Watchlist", "Plan to Watch"},
    {"Animes", "Junto com as séries", "Em uma lista separada"}
  };
  int i, j, ops[3], n = psCompararAcoes(ops);
  float x = b.x + 40, y = b.y + 158, w = b.w - 80, col = w/3;
  float passo = fminf(86, (b.h - 450) / 4);
  psCabecalho(b, i18n("Trakt ou Simkl?"), "Os dois guardam o que você assiste. Se já tem conta em um, fique com ele.", w, a);
  for (i = 0; i < 2; i++) {
    float l = x + (i+1)*col;
    acCorFunda((GfxRect){l,y,col-10,74}, 0.26f, AC_MARCAS[AC_TRAKT+i].cor, 0, a);
    acMarcaDes((GfxRect){l+20,y+17,40,40}, AC_TRAKT+i, a);
    psLegenda(TXT_G23B, i ? "Simkl" : "Trakt", l+76, y+37, col-94, a, 0);
  }
  y += 84;
  for (i = 0; i < 4; i++, y += passo) {
    gfx_cor((GfxRect){x,y+passo-1,w,1}, 0, 1,1,1, .1f*a);
    for (j = 0; j < 3; j++) {
      float l = x + j*col + (j ? 20 : 0);
      if (i < 2 && j) {
        gfx_icone((GfxRect){l,y+passo/2-13,26,26}, "aj_check", GFX_TOK_RGB(NV_C_PRESSURE_OK), a);
        l += 36;
      }
      psLegenda(j ? TXT_AJ_TEXTO : TXT_G23B, i18n(linhas[i][j]), l, y+passo/2, x+(j+1)*col-l-12, a, 0);
    }
  }
  psTexto(TXT_AJ_TEXTO, i18n("Pode conectar os dois. Em Fonte da biblioteca você escolhe de qual vem a sua lista."), x,y+24,w,29,.84f*a,2);
  if (psCompararFoco >= n) psCompararFoco = n-1;
  for (i = 0; i < n; i++) {
    PsItem bt = { PS_BOTAO, -1, -1, ops[i] < 0 ? "Voltar" : ops[i] == AJ_SIMKL ? "Conectar o Simkl" : "Conectar o Trakt", NULL, ops[i] < 0 ? "aj_arrow-left" : "aj_link" };
    float bw = fminf(col-14, txt_largura(AJ_TEXTO(TXT_G21B), i18n(bt.a))+92);
    GfxRect r = { x,b.y+b.h-102,bw,58 };
    PsAl item = { &bt, -1 };
    psDesenharItem(&item, r, i == psCompararFoco, a);
    if (triNavPonteiroLivre()) ponteiro_alvo_faixa(r.x,r.y,r.w,r.h,b.y,b.y+b.h,psCompararPont,NULL,i,0);
    x += bw+14;
  }
}
// Faixas das duas respostas de introdução: origem, serviço, tela.
static void psDiagrama(float x, float y, float w, int servidor, float a) {
  float col = w / 3, centro = x + w/2;
  const char *const ic[] = {"aj_puzzle","aj_clapperboard","aj_library"};
  int i;
  for (i = 0; i < 3; i++) {
    float l = x + col/2 - 67 + i*34;
    if (servidor) psArte((GfxRect){l,y+12-i*4,64,90}, 3-i, 8, a);
    else {
      unsigned cor = i == 0 ? NV_C_AVATAR_VIOLET : i == 1 ? NV_C_AJ_MARCA_TORBOX : NV_C_AJ_MARCA_TRAKT;
      gfx_cor((GfxRect){l,y+26+i%2*10,56,56}, .25f, GFX_TOK_RGB(cor), .86f*a);
      ajIcone(ic[i], l+14, y+40+i%2*10, 28, a);
    }
  }
  for (i = 1; i <= 2; i++) ajIcone("aj_arrow-right", x+i*col-16, y+38, 32, .8f*a);
  gfx_cor((GfxRect){centro-54,y+2,108,104}, .22f, GFX_TOK_RGB(NV_C_PRESSURE_WARN), a);
  gfx_icone((GfxRect){centro-29,y+25,58,58}, servidor ? "aj_server" : "aj_cloud", GFX_TOK_RGB(NV_C_AJ_FOCO_TINTA), a);
  psArte((GfxRect){centro+col-76,y+9,152,86}, 0, 10, a);
  for (i = 0; i < 3; i++) {
    const char *rot = i == 0 ? servidor ? "Seus arquivos" : "A fonte" : i == 1 ? servidor ? "O servidor" : "O debrid" : "A sua TV";
    const char *sub = i == 0 ? servidor ? "no computador" : "oferece o vídeo" : i == 1 ? servidor ? "organiza e envia" : "baixa e envia" : "só toca";
    psLegenda(TXT_G21B, i18n(rot), x+i*col, y+132, col, a, 1);
    psLegenda(TXT_AJ_18, i18n(sub), x+i*col, y+160, col, .7f*a, 1);
  }
}
