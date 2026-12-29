// Camadas das pranchas D00. A arte de fundo contém somente as ondas de
// luz. Marca, véus, comparador, cartões, QR e conteúdo vêm do app.
void estreia21_ui_fundo(const E21Quadro *q) {
  static const float y[] = {0, .48f, 1}, x[] = {0, .30f, .58f, 1}, fim[] = {0, .46f, 1};
  static const unsigned ar[] = NV_E21_AMBIENTE, contraste[] = NV_E21_CONTRASTE, base[] = NV_E21_LEITURA;
  const char *caminho = q->atualizacao ? E21_ARTE "veu-ambar.png" : E21_ARTE "veu-azul.png";
  GLuint t = recurso(caminho, 960, NULL);
  if (t) {
    int opaca = gfx_arte_opaca_atual;
    gfx_arte_opaca_atual = 1;
    gfx_rect(E21_TELA, t, GFX_ARTE, 0, 0, 0, 0, GFX_TOK_RGBA(NV_E21_BRANCO));
    gfx_arte_opaca_atual = opaca;
  } else chapa(E21_TELA, 0, NV_E21_BASE, 1);
  gfx_degrade_par(E21_TELA, 0, 4, x, contraste, 3, y, ar);
  luz((GfxRect){708, 0, 1212, 1080}, .62f, .45f, 1.17f, 1.12f,
      q->atualizacao ? NV_E21_LUZ_AMBAR : NV_E21_LUZ_AZUL, 1);
  gfx_degrade(E21_TELA, 0, 0, 3, fim, base);
}

static void cabecalho(const E21Quadro *q) {
  int p = painel(q), m = q->tela == E21_MIGRANDO;
  float t = tempo(q), entrada = q->reduzido || q->manual ? 1 :
    curva(0, 310, m ? t * 1000 : q->tempoTela);
  float dy = (1 - entrada) * 16, a = entrada;
  login_logo_desenhar_em((GfxRect){64, 51, 64, 64}, 1);
  texto("Nuvio Legacy", TXT_VOD_30S, .95f, 145, 84, 320, ESQ, NV_E21_BRANCO, 1);
  texto(q->selo, TXT_VOD_21M, 1, 1010, 85, 795, DIR,
        q->atualizacao ? NV_E21_SELO : NV_E21_APOIO, 1);
  estreia21_ui_titulo(q->titulo, p ? 117 : 119, (p ? 178 : m ? 188 : 212) + dy, p ? 65 : 72,
                     p ? 1040 : m ? 879 : instalacao(q) ? 782 : 919, a);
  if (m && !manual(q) && t > 2.79f && t < 3.49f) {
    float passo = t < 3.06f ? curva(2.79f, 3.06f, t) : curva(3.06f, 3.49f, t);
    a = t < 3.06f ? 1 - passo : passo;
    dy = t < 3.06f ? -6 * passo : 9 * (1 - passo);
  }
  if (!tem(q->apoio) || a <= .002f) return;
  float w = instalacao(q) ? 779 : m ? 870 : p ? 862 : 946;
  float x = p ? 122 : 124, y = (p ? 256 : m ? 267.5f : 296.5f) + dy;
  TxtEstilo estilo = p ? TXT_VOD_26R : TXT_VOD_28R;
  float k = p ? 1 : .9643f;
  if (txt_largura(estilo, q->apoio) * k * escala() * .961f > w * 1.19f) {
    // Considere também nomes extensos e traduções que precisam da segunda linha.
    GfxTransforma antes = gfx_transforma_ler();
    float z = k * fminf(1.14f, escala());
    gfx_transformar_sobre(x, y, z, 0, 0);
    txt_bloco_corta_bruto(estilo, q->apoio, GFX_TOK_BYTES(NV_E21_APOIO),
                         x, y - 27, w / z, 34, a, 2);
    gfx_transforma_por(antes);
  } else texto(q->apoio, estilo, k, x, y, w, ESQ, NV_E21_APOIO, a);
}

static void rodape(const E21Quadro *q) {
  int erro = tem(q->erro);
  const char *s = erro ? q->erro : q->nota;
  if (!tem(s)) return;
  float y = q->tela == E21_MIGRANDO ? 1024 : painel(q) ? 1000 : 960.75f;
  unsigned c = erro ? NV_E21_ALERTA : NV_E21_SUAVE;
  icone(erro ? "aj_circle-alert" : q->atualizacao ? "aj_user" : "aj_info", 140.5f, y, 23, c, 1);
  texto(s, TXT_VOD_21M, 1, 165, y, erro ? 1540 : 1160, ESQ, c, 1);
}

static void comparar(const E21Quadro *q) {
  int antigo = q->tela == E21_COMPARAR && q->foco == E21_BOTOES + 1;
  float k = troca(q, NV_E21_ANTERIOR_MS);
  float peso = q->tela == E21_COMPARAR && q->focoAnterior == E21_BOTOES + 1 ? 1 - k : 0;
  if (antigo) peso = k;
  luz((GfxRect){1165, 189, 676, 652}, .59f, .50f, .97f, .97f, NV_E21_LUZ_STUDIO, 1);
  luz((GfxRect){951, 284, 378, 479}, .46f, .48f, 1, 1, NV_E21_LUZ_ORIGINAL, 1);
  imagem(q, E21_ANTERIOR, (GfxRect){970, 349, 287, 287}, .86f + .14f * peso, 0);
  GfxRect seta = {1280, 456, 68, 68};
  chapa(seta, 34, NV_E21_SETINHA, 1);
  gfx_anel(seta, .5f, 1, GFX_TOK_RGBA(NV_E21_ARO_SETINHA));
  icone("aj_arrow-right", 1314, 490, 32, NV_E21_ANTERIOR, 1);
  if (q->semPrevia) {
    GfxRect espaco = {1456, 338, 287, 287};
    chapa(espaco, 143.5f, NV_E21_SETINHA, 1);
    gfx_anel(espaco, .5f, 1, GFX_TOK_RGBA(NV_E21_ARO_SETINHA));
    icone("aj_user", 1599.5f, 481.5f, 108, NV_E21_ANTERIOR, .78f);
  } else imagem(q, E21_NOVO, (GfxRect){1362, 244, 475, 475}, 1 - .24f * peso, 0);
  texto(i18n("Anterior"), antigo ? TXT_VOD_26S : TXT_VOD_26M, 1, 954, 758, 320,
        CENTRO, antigo ? NV_E21_BRANCO : NV_E21_APOIO, 1);
  texto(q->semPrevia ? i18n("Indisponível") : q->editado ? i18n("Personalizado") : i18n("Novo avatar"),
        antigo ? TXT_VOD_26M : TXT_VOD_26S, 1, 1383, 758, 421,
        CENTRO, antigo ? NV_E21_APOIO : NV_E21_BRANCO, 1);
  chapa((GfxRect){1566 - 479 * peso, 794, 54, 4}, 2, NV_E21_ANTERIOR, 1);
}

static void ajuste(const E21Quadro *q) {
  static const float pos[] = {0, .63f, 1};
  static const unsigned c[] = {NV_C_FLOW00_TRANSPARENT, NV_C_FLOW00_TRANSPARENT, NV_E21_LEGENDA};
  GfxRect r = {1009, 272, 790, 445};
  GLuint t = recurso(E21_ARTE "martian-hero.jpg", r.w, NULL);
  if (!t) t = recurso("12.jpg", r.w, NULL);
  if (t) gfx_arte_cover_veu(r, t, 16.f / 9, 28, 1, 0, r.h, 3, pos, c);
  else chapa(r, 28, NV_E21_TV_ARO, 1);
  int leg = tem(q->exemploLegenda);
  if (leg) {
    Letra l = medir(q->exemploLegenda, TXT_VOD_30S, .964f, 714);
    float w = fminf(746, fmaxf(296, l.w + 56)), h = fmaxf(55, l.h + 16);
    chapa((GfxRect){1404 - w / 2, 645.5f - h / 2, w, h}, 8,
          q->solido ? NV_E21_TV_ARO : NV_E21_TARJA, 1);
    pintar(l, 1404 - l.w / 2, 644, NV_E21_BRANCO, 1);
  }
  icone("aj_audio-lines", 1032, 767, 26, NV_E21_APOIO, 1);
  texto(q->exemploAudio, TXT_VOD_25M, .96f, 1062, 766, 492, ESQ, NV_E21_APOIO, 1);
  texto(leg ? i18n("Prévia") : i18n("Sem legendas"), TXT_VOD_23M, 1, 1560, 766, 224, DIR, NV_E21_SUAVE, 1);
}

static void cartazes(const E21Quadro *q) {
  GfxRect frente = {1244, 285, 324, 489};
  luz((GfxRect){986, 208, 839, 645}, .52f, .48f, .95f, .98f, NV_E21_LUZ_CARTAZ, 1);
  arte("guia20/arrival-poster.jpg", (GfxRect){1012, 346, 247, 371}, 21, 1);
  arte("guia20/dune-part-two-poster.jpg", (GfxRect){1552, 346, 247, 371}, 21, 1);
  if (!gfx_efeitos_minimos()) gfx_sombra_caixa(frente, 26, 0, 23, 53, NV_E21_CARTAZ_SOMBRA);
  arte("guia20/interstellar-poster.jpg", frente, 26, 1);
  texto(q->atualizacao ? i18n("Continue de onde parou") : i18n("Prévia do catálogo"),
        TXT_VOD_25S, 1, 984, 824, 846, CENTRO, NV_E21_APOIO, 1);
}

// O mesmo par de texturas alimenta a televisão e a tela de 390×844.
// A moldura fica na escala da TV para conservar os chanfros de 2 px.
static void programa(int vinculo, int pequeno) {
  static const float contraste[] = {0, .26f, .64f, 1};
  static const unsigned veu[] = NV_E21_TV_CONTRASTE;
  GfxRect r = pequeno ? (GfxRect){16, 104, 358, 201} : (GfxRect){1027, 192, 790, 443};
  float asp;
  GLuint t = recurso(vinculo ? "guia20/andor-hero.jpg" : "guia20/severance-hero.jpg", 790, &asp);
  if (t) gfx_arte_cover_veu(r, t, asp, pequeno ? 20 : 13, 1, 0, r.h, 4, contraste, veu);
  t = recurso(vinculo ? "guia20/andor-logo.png" : "guia20/severance-logo.png", 344, &asp);
  if (t && asp > 0) {
    float maxW = pequeno ? (vinculo ? 124 : 180) : (vinculo ? 325 : 344);
    float maxH = pequeno ? (vinculo ? 38 : 32) : (vinculo ? 82 : 70);
    float w = fminf(maxW, maxH * asp), h = w / asp;
    float x = pequeno ? 32 : (vinculo ? 1606.5f : 1593) - w / 2;
    gfx_logo((GfxRect){x, pequeno ? 289 - h : 560 - h / 2, w, h}, t, 1);
  }
}
static void atalho(const char *ic, const char *s, float cy, unsigned c) {
  chapa((GfxRect){16, cy - 27, 358, 54}, 27, c, 1);
  Letra l = medir(s, TXT_VOD_16S, 1 / escala(), 290);
  float x = 195 - (l.w + 30) / 2;
  icone(ic, x + 10, cy, 20, NV_E21_BRANCO, 1);
  pintar(l, x + 30, cy, NV_E21_BRANCO, 1);
}
static void remoto(float ms, int pausa) {
  float k = 1 / escala();
  texto("Woe’s Hollow", TXT_VOD_22B, k, 16, 338, 294, ESQ, NV_E21_BRANCO, 1);
  char numero[48], episodio[80];
  snprintf(numero, sizeof numero, i18n("T%d E%d"), 2, 4);
  snprintf(episodio, sizeof episodio, "Severance, %s", numero);
  texto(episodio, TXT_VOD_14M, k, 16, 363, 294, ESQ, NV_E21_SUAVE, 1);
  chapa((GfxRect){330, 327, 44, 44}, 22, NV_E21_ATALHO, 1);
  icone("aj_bookmark", 352, 349, 18, NV_E21_BRANCO, 1);
  chapa((GfxRect){16, 392, 358, 44}, 15, NV_E21_ATALHO, 1);
  const float p[] = {0, .318f, .322f, 1};
  const unsigned c[] = {NV_E21_DIVISAO, NV_E21_DIVISAO, NV_C_FLOW00_TRANSPARENT, NV_C_FLOW00_TRANSPARENT};
  gfx_degrade((GfxRect){16, 392, 358, 44}, 15, 1, 4, p, c);
  chapa((GfxRect){129, 392, 4, 44}, 0, NV_E21_CURSOR, 1);
  texto("16:20", TXT_VOD_13B, k, 16, 454, 94, ESQ, NV_E21_BRANCO, 1);
  texto("−34:40", TXT_VOD_13M, k, 282, 454, 92, DIR, NV_E21_SUAVE, 1);
  for (int i = 0; i < 2; i++) {
    float x = 16 + 184 * i, cx = 91 + 208 * i;
    chapa((GfxRect){cx - 32, 494, 64, 64}, 32, NV_E21_ATALHO, 1);
    icone(i ? "aj_rotate-cw" : "aj_rotate-ccw", cx, 526, 25, NV_E21_BRANCO, 1);
    chapa((GfxRect){x, 590, 174, 60}, 19, NV_E21_ATALHO, 1);
    icone(i ? "aj_volume-2" : "aj_captions", x + 28, 620, 22, NV_E21_BRANCO, 1);
    texto(i ? i18n("Áudio") : i18n("Legendas"), TXT_VOD_14M, k, x + 52, 609, 112, ESQ, NV_E21_SUAVE, 1);
    texto(i ? i18n("Inglês") : i18n("Português"), TXT_VOD_16S, k, x + 52, 630, 112, ESQ, NV_E21_BRANCO, 1);
  }
  chapa((GfxRect){151, 482, 88, 88}, 44, NV_E21_APLICATIVO, 1);
  icone(pausa ? "pl_play-f" : "pl_pause-f", 195, 526, 34, NV_E21_TELA_CELULAR, 1);
  float toque = (ms - (pausa ? 2050 : 3470)) / 455;
  if (toque > 0 && toque < 1) {
    float r = 43 + 23 * toque;
    float a = curva(0, .23f, toque) * (1 - curva(.23f, 1, toque));
    gfx_anel((GfxRect){195 - r, 526 - r, 2*r, 2*r}, .5f, 3, GFX_TOK_RGBA(NV_E21_CURSOR) * a);
  }
  atalho("aj_users", i18n("Assistir junto"), 697, NV_E21_ATALHO);
}
static void tvLivre(void) {
  float k = 1 / escala();
  texto(i18n("Tela inicial"), TXT_VOD_14S, k, 32, 240, 290, ESQ, NV_E21_BRANCO, 1);
  atalho("aj_search", i18n("Buscar"), 348, NV_E21_TECLA);
  texto(i18n("Agora"), TXT_VOD_22B, k, 16, 404, 354, ESQ, NV_E21_BRANCO, 1);
  chapa((GfxRect){16, 432, 358, 137}, 23, NV_E21_ATALHO, 1);
  chapa((GfxRect){70, 500, 304, 1}, 0, NV_E21_DIVISAO, 1);
  for (int i = 0; i < 2; i++) {
    int cy = 466 + 69 * i;
    icone(i ? "aj_users" : "aj_vote", 44, cy, 22, NV_E21_BRANCO, 1);
    texto(i ? i18n("Assistir Juntos") : i18n("Abrir votação"), TXT_VOD_17M, k, 70, cy, 176, ESQ, NV_E21_BRANCO, 1);
    texto(i ? i18n("Entrar") : i18n("Votar"), TXT_VOD_14S, k, 254, cy, 77, DIR, NV_E21_BRANCO, 1);
    icone("aj_chevron-right", 351, cy, 15, NV_E21_SUAVE, 1);
  }
  const char *nomes[] = {i18n("Digitar"), i18n("Falar"), i18n("Resenhas")};
  const char *icones[] = {"aj_keyboard", "aj_mic", "aj_book-open"};
  for (int i = 0; i < 3; i++) {
    float x = 16 + 122.5f * i;
    chapa((GfxRect){x, 585, 113, 84}, 20, NV_E21_ATALHO, 1);
    icone(icones[i], x + 56.5f, 614, 23, NV_E21_BRANCO, 1);
    texto(nomes[i], TXT_VOD_14S, k, x + 4, 644, 105, CENTRO, NV_E21_BRANCO, 1);
  }
}
static void aplicativo(int vinculo, float ms, int pausa) {
  static const float pos[] = {0, .32f, .61f};
  static const unsigned frio[] = NV_E21_CENARIO_AZUL, quente[] = NV_E21_CENARIO_RUBI;
  float k = 1 / escala();
  gfx_degrade((GfxRect){0, 0, 390, 844}, 36, 0, 3, pos, vinculo ? quente : frio);
  texto("Nuvio", TXT_VOD_16B, k, 28, 29, 120, ESQ, NV_E21_BRANCO, 1);
  icone("aj_wifi", 326, 28, 17, NV_E21_BRANCO, 1);
  gfx_anel((GfxRect){342, 22, 18, 12}, .18f, 1, GFX_TOK_RGBA(NV_E21_BRANCO));
  chapa((GfxRect){344, 24, 11, 8}, 1, NV_E21_BRANCO, 1);
  chapa((GfxRect){361, 25, 2, 6}, 1, NV_E21_BRANCO, 1);
  chapa((GfxRect){16, 50, 189, 44}, 22, NV_E21_TELA_CELULAR, .79f);
  chapa((GfxRect){28, 68, 8, 8}, 4, vinculo ? NV_E21_OK : NV_E21_GELO_A, 1);
  texto("Companion", TXT_VOD_14S, k, 44, 72, 79, ESQ, NV_E21_BRANCO, 1);
  texto(vinculo ? i18n("Pareado") : i18n("Prévia"), TXT_VOD_14M, k, 126, 72, 68, ESQ, NV_E21_SUAVE, 1);
  arte("marcas/companion-512.png", (GfxRect){330, 50, 44, 44}, 22, 1);
  programa(vinculo, 1);
  if (vinculo) tvLivre();
  else remoto(ms, pausa);
  chapa((GfxRect){16, 758, 358, 62}, 31, NV_E21_ATALHO, .32f);
  gfx_anel((GfxRect){16, 758, 358, 62}, .5f, 1, GFX_TOK_RGBA(NV_E21_FIO));
  chapa((GfxRect){21, 763, 70, 52}, 26, NV_E21_DIVISAO, 1);
  const char *icones[] = {"aj_circle-play", "aj_search", "aj_users", "aj_book-open", "aj_tv"};
  const char *nomes[] = {i18n("Agora"), i18n("Buscar"), i18n("Juntos"), i18n("Diário"), i18n("TV")};
  for (int i = 0; i < 5; i++) {
    float x = 56 + 69.5f * i;
    unsigned c = i ? NV_E21_SUAVE : NV_E21_BRANCO;
    icone(icones[i], x, 781, 20, c, 1);
    texto(nomes[i], i ? TXT_VOD_13M : TXT_VOD_13B, .90f * k, x - 32, 803, 64, CENTRO, c, 1);
  }
}
static void aparelho(int vinculo, float ms, int pausa) {
  static const float aco[] = {0, .28f, .57f, 1}, vidro[] = {0, .20f, .79f, 1};
  static const unsigned metal[] = NV_E21_ACO, acabamento[] = NV_E21_MOLDURA;
  GfxRect capa = {927, 204, 355, 746};
  if (!gfx_efeitos_minimos()) gfx_sombra_caixa(capa, 46, 0, 38, 64, NV_E21_TV_SOMBRA);
  gfx_degrade((GfxRect){923, 339, 8, 36}, 3, 0, 4, aco, metal);
  gfx_degrade((GfxRect){923, 400, 8, 68}, 3, 0, 4, aco, metal);
  gfx_degrade((GfxRect){1278, 403, 8, 90}, 3, 0, 4, aco, metal);
  gfx_degrade(capa, 46, 0, 4, aco, metal);
  gfx_degrade((GfxRect){929, 206, 351, 742}, 44, 0, 4, vidro, acabamento);
  chapa((GfxRect){931, 208, 347, 738}, 42, NV_E21_VIDRO_CELULAR, 1);
  gfx_transformar_sobre(0, 0, .86f, 937, 214);
  aplicativo(vinculo, ms, pausa);
}

static void controle(const E21Quadro *q) {
  static const float aro[] = {0, .16f, .91f, 1};
  static const unsigned metal[] = NV_E21_ALUMINIO;
  int vinculo = q->pareado;
  GfxRect tv = {1019, 184, 806, 459};
  luz((GfxRect){964, 120, 873, 783}, .57f, .5f, .98f, .96f,
      vinculo ? NV_E21_LUZ_PAREADO : NV_E21_LUZ_CONTROLE, 1);
  GfxTransforma anterior = gfx_transforma_ler();
  float a = gfx_opacidade_grupo;
  float ms = q->reduzido ? 0 : q->tempoFoco;
  int pausa = !vinculo && ms >= 2050 && ms < 3470;
  float tvEntra = q->reduzido ? 1 : curva(25, 460, ms);
  gfx_transformar_sobre(0, 0, 1, 0, 15 * (1 - tvEntra));
  gfx_opacidade_grupo = a * limitar(tvEntra * 1.35f);
  if (!gfx_efeitos_minimos()) gfx_sombra_caixa(tv, 20, 0, 55, 90, NV_E21_TV_SOMBRA);
  gfx_degrade(tv, 20, 0, 4, aro, metal);
  chapa((GfxRect){1021, 186, 802, 455}, 19, NV_E21_TV_ARO, 1);
  programa(vinculo, 0);
  if (!vinculo && ms >= 2050 && ms < 3630) {
    float op = curva(2050, 2210, ms) * (1 - curva(3470, 3630, ms));
    chapa((GfxRect){1512, 371, 74, 74}, 37, NV_E21_TARJA, op);
    icone("aj_pause", 1549, 408, 36, NV_E21_BRANCO, op);
  }
  chapa((GfxRect){1401, 638, 42, 2}, 1, NV_E21_TV_FRISO, 1);
  gfx_transforma_por(anterior);
  float celEntra = q->reduzido ? 1 : curva(90, 650, ms);
  gfx_transformar_sobre(0, 0, 1, 0, 35 * (1 - celEntra));
  gfx_opacidade_grupo = a * limitar(celEntra * 1.3f);
  aparelho(vinculo, ms, pausa);
  gfx_transforma_por(anterior);
  gfx_opacidade_grupo = a;
  if (vinculo) {
    GfxRect chip = {1425, 705, 251, 70};
    chapa(chip, 35, NV_E21_VINCULO, 1);
    gfx_anel(chip, .5f, 1, GFX_TOK_RGBA(NV_E21_DIVISAO));
    chapa((GfxRect){1443, 719, 42, 42}, 21, NV_E21_OK, 1);
    icone("aj_check", 1464, 740, 24, NV_E21_TINTA, 1);
    texto(i18n("Pareado"), TXT_VOD_24S, 1, 1502, 740, 155, ESQ, NV_E21_BRANCO, 1);
  }
}

static void perfil(const E21Quadro *q) {
  luz((GfxRect){933, 97, 913, 882}, .5f, .5f, .96f, .96f, NV_E21_LUZ_PERFIL, 1);
  imagem(q, E21_NOVO, (GfxRect){1144, 230, 489, 489}, 1, 0);
  texto(q->nome, TXT_VOD_42S, 1, 1013, 772, 753, CENTRO, NV_E21_BRANCO, 1);
  texto(q->infantil ? i18n("Perfil infantil") : q->previaPerfil ? i18n("Prévia do Studio") :
        q->conectado ? i18n("Conta conectada") : i18n("Prévia do perfil"),
        TXT_VOD_25M, .96f, 1003, 837, 775, CENTRO, q->conectado ? NV_E21_OK : NV_E21_APOIO, 1);
}

static void celular(const E21Quadro *q) {
  if (q->qr && q->imagem) {
    GfxRect placa = {1172, 223, 451, 451};
    sombra(placa, 28, 1);
    chapa(placa, 28, NV_E21_BRANCO, 1);
    // Zona silenciosa branca de 44 px fora da textura do código.
    imagem(q, E21_QR, (GfxRect){1216, 267, 363, 363}, 1, 0);
    if (tem(q->codigo)) {
      float w = txt_tracking(TXT_VOD_42S, q->codigo, 255, 255, 255, -1, 0, 0, 3.2f);
      if (w <= 617) txt_tracking(TXT_VOD_42S, q->codigo, 255, 255, 255, 1395.5f - w / 2, 716, 1, 3.2f);
      else texto(q->codigo, TXT_VOD_42S, 1, 1089, 742, 617, CENTRO, NV_E21_BRANCO, 1);
    }
    texto(i18n("Aponte a câmera do celular para entrar."), TXT_VOD_25M, 1, 1034, tem(q->codigo) ? 810 : 769,
          727, CENTRO, NV_E21_APOIO, 1);
  } else if (tem(q->codigo)) {
    luz((GfxRect){1030, 120, 735, 760}, .5f, .5f, 1, 1, NV_E21_LUZ_AZUL, 1);
    icone("aj_hash", 1397.5f, 352, 61, NV_E21_GELO_A, 1);
    texto(q->codigo, TXT_VOD_112S, 1, 1028, 494, 739, CENTRO, NV_E21_BRANCO, 1);
    texto(i18n("Entrar com o celular"), TXT_VOD_30S, 1, 1040, 615, 715, CENTRO, NV_E21_APOIO, 1);
  } else {
    // Sem sessão de login não há QR nem números na TV.
    luz((GfxRect){1065, 132, 665, 665}, .5f, .5f, 1, 1, NV_E21_LUZ_AZUL, 1);
    gfx_anel((GfxRect){1199, 266, 397, 397}, .5f, 2, GFX_TOK_RGBA(NV_E21_GELO_A) * .32f);
    chapa((GfxRect){1241, 308, 313, 313}, 156.5f, NV_E21_GELO_A, .09f);
    icone("aj_smartphone", 1397.5f, 464.5f, 153, NV_E21_GELO_A, 1);
    texto(i18n("Entrar com o celular"), TXT_VOD_42S, 1, 1009, 742, 777, CENTRO, NV_E21_BRANCO, 1);
    texto(i18n("Selecione Entrar com o celular para gerar o código."), TXT_VOD_25M, 1, 999, 810,
          797, CENTRO, NV_E21_APOIO, 1);
  }
  float y = tem(q->codigo) ? q->qr ? 856 : 680 : q->qr ? 815 : 856;
  texto(q->statusQR, TXT_VOD_20M, 1, 1102, y, 591, CENTRO, NV_E21_SUAVE, 1);
}

static void previa(const E21Quadro *q) {
  if (q->tela == E21_COMPARAR || q->tela == E21_PENDENTE) comparar(q);
  else if (q->tela == E21_AJUSTES) ajuste(q);
  else if (q->tela == E21_BIBLIOTECA) cartazes(q);
  else {
    float anterior = gfx_opacidade_grupo;
    int fila = q->foco >= 0 && q->foco < q->nLinhas;
    if (fila || q->focoAnterior < E21_BOTOES) gfx_opacidade_grupo *= .12f + .88f * troca(q, 160);
    if (q->foco == 3) controle(q);
    else if (q->foco == 2) cartazes(q);
    else if (q->foco == 1) ajuste(q);
    else if (q->conectado || q->tela == E21_CONECTADA || q->foco == 0) perfil(q);
    else celular(q);
    gfx_opacidade_grupo = anterior;
  }
}
