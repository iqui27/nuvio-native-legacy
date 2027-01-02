// Fluxo 11, estudo 08. A mesma cápsula do relógio, no canto livre do vídeo.
// A fonte, a faixa e o painel de estatísticas podem mudar com o OSD ainda aberto.
static void osdnMarcas(float x, float y, float largura, int estat, float a) {
  const float h = FORMATO_PIL_H, logo = 36.0f, maxLogo = 74.0f, intervalo = 17.0f;
  const float inicio = 22.0f, fim = 20.0f, cy = y + h * 0.5f;
  typedef struct { int marca; const char *texto; TxtEstilo estilo; } Selo;
  Selo p[4];  // resolução, vídeo, áudio e quadros por segundo
  float w[4], altura[4], total = inicio + fim;
  FormatoMarca imagem[2];
  int n = 0, ni = formatoImagem(imagem), temHdr = 0, idxTaxa = -1;
  char audio[56], taxa[32];
  const char *hdr = video_hdr();
  const VideoFaixa *f = video_audio(video_audio_atual());
  const char *codec = f && ajustes_plr_codec() ? audioinfo_codec(f->codec) : "";
  int som = video_tem_atmos() ? FMT_ATMOS : marcaDtsAtual();
  if (som < 0 && codec[0]) som = marca_som(codec);
  for (int i = 0; i < ni; i++) {
    const char *nome = marca_formato_nome(imagem[i]);
    if (marca_resolucao(nome) >= 0) p[n++] = (Selo){ -1, nome, TXT_PAPEL_T22B };
    else { p[n++] = (Selo){ imagem[i], NULL, 0 }; temHdr = 1; }
  }
  // Igual a Informações. Em aparelhos que não medem HDR, "desconhecido" não é SDR.
  // Na LG, "none" antes do videoInfo ainda é "não se sabe".
  if (!temHdr && video_pronto() && video_decoder_anunciou() && hdr &&
      (!strcasecmp(hdr, "none") || !strcasecmp(hdr, "SDR")))
    p[n++] = (Selo){ FMT_SDR, NULL, 0 };
  if (som >= 0) p[n++] = (Selo){ som, NULL, 0 };
  else {
    const char *ch = f ? audioinfo_canais(f->canais) : "";
    snprintf(audio, sizeof audio, "%s%s%s", codec, codec[0] && ch[0] ? " " : "", ch);
    if (audio[0]) p[n++] = (Selo){ -1, audio, TXT_G22M };
  }
  if (estat) {
    VideoInfo info;
    video_informacoes(&info);
    if (isfinite(info.fps) && info.fps > 0) {
      snprintf(taxa, sizeof taxa, "%.2f fps", info.fps);
      plrui_decimal(taxa);
      idxTaxa = n;
      p[n++] = (Selo){ -1, taxa, TXT_G20M };
    }
  }
  // Ao abrir uma folha grande, ceder itens inteiros antes de encostar nela.
  for (int i = 0; i < n; i++) {
    if (p[i].texto) w[i] = (float)txt_largura(p[i].estilo, p[i].texto);
    else {
      // As marcas mais largas, como HDR10, cabem na caixa de 74 × 36 sem distorção.
      altura[i] = logo;
      w[i] = marca_formato_largura((FormatoMarca)p[i].marca, logo);
      if (w[i] > maxLogo) {
        altura[i] *= maxLogo / w[i];
        w[i] = marca_formato_largura((FormatoMarca)p[i].marca, altura[i]);
      }
    }
    float antes = i == 0 ? 0 : (i == idxTaxa ? 2.0f : 1.0f) * intervalo;
    if (total + antes + w[i] > largura) { n = i; break; }
    total += antes + w[i];
  }
  if (!n) return;
  plrui_material_plano((GfxRect){ x, y, total, h }, h * 0.5f, a);
  x += inicio;
  for (int i = 0; i < n; i++) {
    if (i && i == idxTaxa) { plrui_sep(x, cy, a); x += intervalo; }
    if (p[i].texto) osdnTexto(p[i].estilo, p[i].texto, x, cy, w[i], 0, a);
    else marca_formato((FormatoMarca)p[i].marca, x, cy - altura[i] * 0.5f, altura[i], GFX_TOK_RGB(NV_C_GLASS_FG), a);
    x += w[i] + intervalo;
  }
}

static void osdnSelos(Uint32 agora, float a) {
  int estilo = ajustes_plr_formato();
  if (a <= 0.004f || estilo == PLR_FMT_OFF) return;
  int abaixo = ajustes_plr_formato_pos() == PLR_POS_ABAIXO;
  int estat = estatvivo_aberto() || estatvivo_fixado();
  float x = NV_ILHA_MARGEM_D, fim = NV_VTELA_W - NV_ILHA_MARGEM_D;
  float y = abaixo ? PLR_BARRA_Y - 20.0f - FORMATO_PIL_H : REL_TOPO / gfx_escala_txt() + (REL_H - FORMATO_PIL_H) * 0.5f;
  GfxRect ilha;
  if (abaixo) fim = NV_VTELA_W * 0.5f - NV_SP_ITEMS;
  if (plrilha_rect(&ilha) && ilha.y < y + FORMATO_PIL_H && ilha.y + ilha.h > y)
    fim = fminf(fim, ilha.x - NV_SP_ITEMS);
  if (estat) {
    float painel[4];
    estatvivo_retangulo_atual(painel);
    if (painel[1] + painel[3] > y) {
      if (ajustes_estat_lado()) x = fmaxf(x, painel[0] + painel[2] + NV_SP_ITEMS);
      else fim = fminf(fim, painel[0] - NV_SP_ITEMS);
    }
  }
  if (fim - x < FORMATO_PIL_H) return;
  if (estilo == PLR_FMT_MARCAS) osdnMarcas(x, y, fim - x, estat, a);
  else {
    // Texto, pílulas e pacote de selos preservam a aparência escolhida em Ajustes.
    float w, h = fileiraFormato(agora, x, y, a, 1, &w);
    if (h <= 0) return;
    GfxRecorteAnt rec;
    if (w > fim - x) rec = gfx_recorte_dentro(x, y, fim - x, FORMATO_PIL_H);
    fileiraFormato(agora, x, y + (FORMATO_PIL_H - h) * 0.5f, a, 0, NULL);
    if (w > fim - x) gfx_recorte_voltar(rec);
  }
}
