// Ritmo 21 · capítulos 05 a 08. As cenas do filme e as demonstrações usam
// a mesma ilustração. Cada etapa pode ser desenhada sem passar pela anterior.
// Primitivas das quatro primeiras cenas, também usadas no índice.
static float rtaTempo(const R21Quadro *q, int passoDemo);
static float rtaTeste(const R21Quadro *q);
static int rtaAto(float a, float b, int passo, float escala);
static void rtaFundo(const R21Quadro *q, const char *foto, float x, float y, float w, float h,
                     float alfa, const float *horizontal, int nh, const float *vertical, int nv);
static void rtaHistoria(float x, float y, float w, float z, const char *titulo,
                        float largura, const char *texto);
static void rtaDireita(float x, float y, float w, float z, int peso, unsigned cor, const char *texto);
static void rtaCartaz(const char *arte, float x, float y, float w, float escala,
                      float alfa, int visto, float andamento);
static float rtaTecla(float x, float cy, int centro, int fina, float limite,
                      const char *icone, const char *nome, unsigned topo, unsigned base, unsigned texto);
static void rtaDigitar(char *destino, size_t capacidade, const char *frase, float parte);
static void rt0Campo(const R21Quadro *q, const char *pedido, float x, float y, float w, float f);

typedef struct {
    float t, a, b;
    int fixo;
} RtbTempo;

static RtbTempo rtbTempo(const R21Quadro *q)
{
    const int demo = q->tela == RT_DEMO;
    const int fixo = q->reduzido || q->manual || demo;
    float t = rtaTempo(q, 2);
    return (RtbTempo){ t, rtRampa(t, 3.94f, 4.45f), rtRampa(t, 7.94f, 8.45f), fixo };
}

static float rtbGesto(RtbTempo t, float inicio, float duracao)
{
    return t.fixo ? (float)(t.t >= inicio) : rtEase(rtLim((t.t - inicio) / duracao));
}

static int rtbEtapa(RtbTempo t, int p)
{
    return rtaAto(t.a, t.b, p, 1);
}

static void rtbTitulo(float y, float tam, const char *titulo, const char *descricao)
{
    rtCentro(90, y, 1740, tam, 700, RT_TEXTO, titulo);
    rtParagrafo(285, y + tam * 1.06f + 18, 1350, 29, 400, RT_SUAVE, descricao, 2, 1);
}

static void rtbBarra(float x, float y, float w, float h, float k, unsigned cor, int cursor)
{
    float p = w * rtLim(k);
    rtCaixa(x, y - h / 2, w, h, h / 2, rtAlfa(RT_BRANCO, .2f));
    if (p > 0) rtCaixa(x, y - h / 2, p, h, h / 2, cor);
    if (cursor) rtCaixa(x + p - 13, y - 13, 26, 26, 13, RT_BRANCO);
}

static void rtbLinha(const R21Quadro *q, int id, float x, float y, float w,
                     const char *icone, const char *rotulo, const char *valor,
                     int foco, int caminho)
{
    const unsigned tinta = RT_RGB(11,12,14);
    const unsigned cor = foco ? tinta : RT_TEXTO;
    const unsigned secundaria = rtAlfa(cor, q->contraste ? 1 : (foco ? .72f : .68f));
    if (id >= 0) rtAlvo(id, x, y, w, 64);
    y -= 2.5f * (id >= 0 ? rtFoco(q, id) : foco);
    if (foco) {
        rtSombra(x, y, w, 64, 24, .28f);
        rtDegrade(x, y, w, 64, 24, 0, RT_BRANCO, RT_RGB(236,238,242));
    } else if (caminho) {
        rtCaixa(x, y, w, 64, 24, rtAlfa(RT_BRANCO, .14f));
    }
    rtIcone(icone, x + 20, y + 18, 28, cor);
    rtTexto(x + 66, y + 16, valor ? w - 370 : w - 124, 26, foco ? 600 : 500, cor, rotulo);
    if (valor) rtaDireita(x + w - 299, y + 18.6f, 237, 22, 500, secundaria, valor);
    if (foco || caminho || valor) rtIcone("chevron-right", x + w - 44, y + 20, 24, secundaria);
}

// 05 · Ajustes. A imagem permanece idêntica durante a comparação.
static void rt4Legenda(float x, float y, float w, float h, float parte, int mini)
{
    const char *frase = i18n("É aqui que tudo começa.");
    const float z = mini ? 25 : 32 + 16 * parte;
    const float caixa = fminf(w - 32, rtLargura(frase, z, 700) + 1.19f * z);
    const float centro = y + h * .748f;
    rtSombra(x, y, w, h, 25, .46f);
    rtFoto("guia20/arrival-hero.jpg", x, y, w, h, 25, 1);
    rtCaixa(x, y, w, h, 25, rtAlfa(RT_RGB(16,19,29), .07f));
    rtDegrade(x, y + h/2, w, h/2, 25, 0, rtAlfa(RT_RGB(6,7,17), 0),
              rtAlfa(RT_RGB(6,7,17), .64f));
    rtCaixa(x + (w - caixa)/2, centro - z*.21f, caixa, z*1.63f, 9, rtAlfa(RT_RGB(6,7,10), .81f));
    rtCentro(x + (w - caixa)/2 + 10, centro, caixa - 20, z, 700, RT_BRANCO, frase);
}

static void rt4Painel(const R21Quadro *q, RtbTempo t)
{
    const char *simbolos[2][4] = {
        {"user-round", "palette", "captions", "volume-2"}, {"type", "text", "pipette", "layers"}
    };
    const char *opcoes[2][4] = {
        {i18n("Perfil"), i18n("Aparência"), i18n("Legendas"), i18n("Áudio")},
        {i18n("Tamanho"), i18n("Fonte"), i18n("Cor"), i18n("Fundo")}
    };
    float etapa = rtbGesto(t, .63f, .71f), previa = rtbGesto(t, 1.35f, .8f);
    rtbTitulo(163, 63, i18n("Seus ajustes, lado a lado."),
              i18n("Escolha uma categoria e veja as opções sem perder a prévia."));
    rtGrupo(143, 358 + 23 * (1 - rtbGesto(t, 0, .6f)), 1, 1);
    rtSombra(0, 0, 1634, 507, 33, .48f);
    rtDegrade(0, 0, 1634, 507, 33, 1, rtAlfa(RT_RGB(27,34,49), q->opaco ? 1 : .95f),
              rtAlfa(RT_RGB(19,22,29), q->opaco ? 1 : .96f));
    rtContorno(0, 0, 1634, 507, 33, 1.3f, rtAlfa(RT_BRANCO, .11f));
    rtCaixa(449, 48, 2, 416, 0, rtAlfa(RT_BRANCO, .105f));
    rtCaixa(966, 48, 2, 416, 0, rtAlfa(RT_BRANCO, .105f));
    for (int j = 0; j < 2; ++j) {
        float w = j ? 443 : 381;
        int ativa = (etapa >= .5f) == j;
        rtGrupo(j ? 484 + 18 * (1 - etapa) : 32, 0, 1, j ? etapa : 1);
        rtTexto(21, 20, w - 37, 33, 700, RT_TEXTO, j ? i18n("Legenda principal") : i18n("Ajustes"));
        for (int i = 0; i < 4; ++i) {
            int selecionada = i == (j ? 0 : 2);
            rtbLinha(q, -1, 1, 117 + i * 91, w - 7, simbolos[j][i], opcoes[j][i], NULL,
                     selecionada && ativa, selecionada && !ativa);
        }
        rtFimGrupo();
    }
    rtGrupo(1011, 32, 1, previa);
    rtTexto(3, 8, 365, 32, 700, RT_TEXTO, i18n("Tamanho"));
    rtaDireita(386, 7, 176, 30, 500, RT_SUAVE, "100%");
    rt4Legenda(0, 86, 568, 288, 0, 1);
    rtbBarra(2, 413, 559, 10, .46f, RT_RGB(182,206,254), 1);
    rtFimGrupo();
    rtFimGrupo();
}

static void rt4Sense(const R21Quadro *q, RtbTempo t)
{
    float pedido = rtbGesto(t, 4.04f, 1.22f), resposta = rtbGesto(t, 5.12f, .67f);
    rtaHistoria(127, 340, 711, 76, i18n("Descreva o que\nestá difícil."), 550,
                i18n("O Sense mostra os ajustes que podem ajudar."));
    rt0Campo(q, i18n("A legenda está muito pequena."), 904.5f, 298, 802, pedido);
    if (resposta <= 0) return;
    rtGrupo(828, 420 + 18 * (1 - resposta), 1, resposta);
    rtSombra(0, 0, 955, 341, 33, .48f);
    rtDegrade(0, 0, 955, 341, 33, 1, RT_RGB(35,35,49), RT_RGB(18,19,22));
    rtContorno(0, 0, 955, 341, 33, 1.3f, rtAlfa(RT_BRANCO, .11f));
    rtConter("ritmo21/fluxo-5.png", 39, 42, 49, 49, 1);
    rtTexto(112, 45, 805, 37, 700, RT_TEXTO, i18n("Legenda fácil de ler"));
    rtParagrafo(44, 123, 824, 29, 400, RT_SUAVE,
                i18n("Experimente aumentar o tamanho da letra ou colocar um fundo na legenda."), 2, 0);
    float x = 40;
    unsigned base = q->opaco || q->contraste ? RT_RGB(39,40,47) : 0;
    x += rtaTecla(x, 264, 0, 1, 272, "type", i18n("Tamanho"),
                  RT_RGB(247,246,243), RT_RGB(234,233,229), RT_TINTA) + 12;
    x += rtaTecla(x, 264, 0, 1, 272, "layers", i18n("Fundo"), 0, base, RT_TEXTO) + 12;
    rtaTecla(x, 264, 0, 1, 272, "circle-dot", i18n("Contorno"), 0, base, RT_TEXTO);
    rtFimGrupo();
}

static void rtCena4(const R21Quadro *q)
{
    RtbTempo t = rtbTempo(q);
    rtCaixa(0, 0, 1920, 1080, 0, RT_RGB(8,9,13));
    rtaFundo(q, "estreia21/novidades/nope-hero.jpg", 0, -65, 2076, 1168, .60f - .45f * t.b,
             (float[]){.88f,.66f,.18f,.19f,.28f}, 5, (float[]){.30f,.02f,.52f,.85f,1}, 5);
    if (rtbEtapa(t, 0)) {
        rt4Painel(q, t);
        rtFimGrupo();
    }
    if (rtbEtapa(t, 1)) {
        rt4Sense(q, t);
        rtFimGrupo();
    }
    if (rtbEtapa(t, 2)) {
        float v = rtbGesto(t, 8.56f, 1.42f);
        if (q->tela == RT_DEMO) {
            float anterior = rtLim(q->valorAnterior / 4.f);
            v = anterior + (rtLim(q->valor / 4.f) - anterior) * rtaTeste(q);
        }
        char tam[16];
        snprintf(tam, sizeof(tam), "%d%%", 100 + (int)roundf(v * 4) * 10);
        rtaHistoria(126, 296, 657, 75, i18n("Veja antes\nde escolher."), 530,
                    i18n("Compare o tamanho da legenda na mesma cena."));
        rtTexto(127, 626, 285, 27, 700, RT_TEXTO, i18n("Tamanho"));
        rtaDireita(427, 626, 198, 27, 500, RT_SUAVE, tam);
        rtbBarra(127, 707, 498, 10, .31f + .5f * v, RT_RGB(182,204,255), 1);
        rt4Legenda(788, 228, 1013, 599, v, 0);
        rtFimGrupo();
    }
}

// 06 · Novo design. Só o quadro de ensaio responde aos ajustes. A seleção
// (marca) não muda quando o foco (aro) percorre as opções de exemplo.
static const unsigned rt5Cores[] = {
    RT_RGB(172,66,119), RT_RGB(161,227,244), RT_RGB(199,187,240),
    RT_RGB(160,233,201), RT_RGB(239,213,141)
};
static const unsigned rt5Bases[] = {
    RT_RGB(158,53,108), RT_RGB(148,214,231), RT_RGB(185,174,223),
    RT_RGB(147,220,188), RT_RGB(226,200,128)
};

static const char *rt5Nome(int indice)
{
    const char *nomes[] = {i18n("Rosa"), i18n("Azul ártico"), i18n("Lavanda"),
                           i18n("Jade"), i18n("Dourado")};
    return nomes[indice];
}

static void rt5Paleta(float x, float y, int cor, float lado, float intervalo)
{
    for (int i = 0; i < 5; ++i) {
        int atual = i == cor;
        float d = lado * (atual ? 1.12f : 1);
        float cx = x + lado * .5f + i * (lado + intervalo), cy = y + lado * .5f;
        if (atual) rtContorno(cx - d/2 - 8, cy - d/2 - 8, d + 16, d + 16, d/2 + 8, 3, RT_TEXTO);
        rtCaixa(cx - d/2, cy - d/2, d, d, d/2, rt5Cores[i]);
        if (atual) rtIcone("check", cx - d*.255f, cy - d*.255f, d*.51f, i ? RT_TINTA : RT_BRANCO);
    }
}

static void rt5Foco(const R21Quadro *q, int discreto, float animacao)
{
    const unsigned cores[] = {RT_RGB(242,205,100), RT_RGB(18,118,206), rt5Cores[2],
                              RT_RGB(155,84,200), RT_RGB(184,90,9)};
    rtGrupo(discreto ? 1019 : 149, 412, 1, 1);
    rtTexto(11, 3, 720, 35, 700, RT_TEXTO, discreto ? i18n("Discreto") : i18n("Claro"));
    rtCaixa(0, 92, 749, 251, 30, rtAlfa(RT_RGB(15,17,24), q->opaco ? 1 : .90f));
    rtContorno(0, 92, 749, 251, 30, 1, rtAlfa(RT_BRANCO, .125f));
    rtTexto(43, 120, 674, 26, 500, RT_SUAVE, i18n("Cor de destaque"));
    for (int i = 0; i < 5; ++i) {
        const float escala = i == 1 ? 1 + .08f * (discreto ? animacao : 1) : 1;
        const float cx = 98.5f + i * 137, cy = 244.5f, r = 39.5f * escala;
        if (i == 1) {
            float b = r + 12 * escala;
            if (discreto) rtCaixa(cx-b, cy-b, 2*b, 2*b, b, rtAlfa(RT_BRANCO, .18f));
            rtContorno(cx-b, cy-b, 2*b, 2*b, b, discreto ? 2 : 5,
                       discreto ? rtAlfa(RT_RGB(227,226,234), .59f) : RT_TEXTO);
        }
        rtCaixa(cx-r, cy-r, r*2, r*2, r, cores[i]);
        if (i == 2) rtIcone("check", cx - 20.5f, cy - 20.5f, 41, RT_TINTA);
    }
    rtTexto(10, 370, 720, 25, 500, RT_SUAVE, i18n("Lavanda ativa   ·   Foco em Oceano"));
    rtFimGrupo();
}

static void rt5Comparar(float ajuste)
{
    rtGrupo(780, 216, 1, 1);
    rtSombra(0, 0, 1016, 627, 34, .48f);
    for (int j = 0; j < 2; ++j) {
        const char *legenda = j ? i18n("Com ajuste") : i18n("Antes");
        float w = fminf(455, ceilf(rtLargura(legenda, 23, 500) + 40));
        unsigned tom = j ? rtMistura(RT_RGB(188,183,196), RT_TEXTO, ajuste) : RT_RGB(197,196,206);
        unsigned base = j ? RT_RGB(36,32,50) : RT_RGB(20,20,27);
        rtGrupo(j * 508, 0, 1, 1);
        // Cantos redondos apenas nas duas pontas externas. A faixa interior
        // completa a imagem até a régua sem alterar o corte da fotografia.
        rtFoto("estreia21/telas/martian-hero.jpg", 0, 0, 508, 627, 34, 1);
        rtClipe(j ? 0 : 473, 0, 35, 627);
        rtFoto("estreia21/telas/martian-hero.jpg", 0, 0, 508, 627, 0, 1);
        rtFimClipe();
        // Quatro paradas. O raio ultrapassa a régua e o recorte preserva
        // a quina reta no centro, inclusive no degradê atrás do título.
        float origem = j ? -34 : 0;
        rtClipe(0, 0, 508, 209);
        rtDegrade(origem, 0, 542, 243, 34, 0, rtAlfa(RT_RGB(20,19,22), .13f),
                  rtAlfa(RT_RGB(17,12,23), .079f));
        rtFimClipe();
        rtDegrade(0, 209, 508, 209, 0, 0, rtAlfa(RT_RGB(17,12,23), .086f),
                  rtAlfa(RT_RGB(25,23,33), .812f));
        rtClipe(0, 418, 508, 209);
        rtDegrade(origem, 384, 542, 243, 34, 0, rtAlfa(RT_RGB(25,23,33), .781f), base);
        rtFimClipe();
        rtCaixa(30, 29, w, 52, 26, rtAlfa(RT_RGB(7,8,10), .72f));
        rtCentro(39, 41, w - 18, 23, 500, RT_TEXTO, legenda);
        rtTexto(31, 453, 452, 41, 700, tom, i18n("Perdido em Marte"));
        rtTexto(33, 526, 450, 24, 500, tom, i18n("Ficção científica   ·   Aventura"));
        rtFimGrupo();
    }
    rtCaixa(506, 0, 4, 627, 0, RT_TEXTO);
    rtCaixa(474, 280, 68, 68, 34, RT_TEXTO);
    rtIcone("arrow-left-right", 490, 296, 36, RT_TINTA);
    rtFimGrupo();
}

static void rt5Calibrar(const R21Quadro *q)
{
    int cor = q->valor >= 0 && q->valor < 5 ? q->valor : 0;
    int luz = q->luz >= 0 && q->luz < 4 ? q->luz : 2;
    int brilho = q->brilho >= 0 && q->brilho < 4 ? q->brilho : 1;
    const float radiancia[] = {.055f, .13f, .265f, .42f};
    const unsigned texto[] = {RT_RGB(190,191,194), RT_RGB(217,217,225), RT_RGB(238,238,242), RT_BRANCO};
    const char *luzes[] = {i18n("Mínimo"), i18n("Mais suave"), i18n("Normal"), i18n("Forte")};
    const char *brilhos[] = {i18n("Mais suave"), i18n("Normal"), i18n("Mais claro"), i18n("Máximo")};
    const char *rotulos[] = {i18n("Cor de destaque"), i18n("Luz do fundo"), i18n("Brilho do texto")};
    const char *valores[] = {rt5Nome(cor), luzes[luz], brilhos[brilho]};
    const char *icones[] = {"palette", "sun", "type"};
    rtCaixa(0, 0, 1920, 1080, 0, RT_FUNDO);
    rtLuz(1455, 496, 2135, 1662, rtAlfa(rt5Cores[cor], radiancia[luz]));
    rtTexto(110, 221, 790, 68, 700, RT_TEXTO, i18n("Calibre o Nuvio."));
    rtParagrafo(112, 326, 578, 29, 400, RT_SUAVE,
                i18n("Ajuste com as setas. O painel da TV continua igual."), 3, 0);
    rtCaixa(99, 462, 684, 252, 36, rtAlfa(RT_RGB(21,22,26), q->opaco ? 1 : .88f));
    for (int i = 0; i < 3; ++i) {
        int id = RT_ACAO + i;
        rtbLinha(q, id, 111, 474 + 82 * i, 660, icones[i], rotulos[i], valores[i], q->foco == id, 0);
    }
    rtSombra(880, 203, 917, 530, 35, .45f);
    rtFoto("estreia21/telas/martian-hero.jpg", 880, 203, 917, 530, 35, 1);
    rtDegrade(880, 373, 917, 360, 35, 0, rtAlfa(RT_RGB(9,8,11), 0), RT_RGB(8,8,11));
    rtDegrade(880, 373, 917, 360, 35, 0, rtAlfa(RT_RGB(9,8,11), 0), rtAlfa(RT_RGB(9,8,11), .80f));
    rtTexto(920, 519, 545, 48, 700, texto[brilho], i18n("Perdido em Marte"));
    rtTexto(923, 599, 539, 26, 500, texto[brilho], i18n("Ficção científica   ·   Aventura"));
    rtaTecla(1504, 602.5f, 0, 0, 256, "play", i18n("Assistir"),
             rt5Cores[cor], rt5Bases[cor], cor ? RT_TINTA : RT_BRANCO);
    rt5Paleta(1119, 768, cor, 54, 41);
}

static void rtCena5(const R21Quadro *q)
{
    if (q->tela == RT_DEMO) {
        rt5Calibrar(q);
        return;
    }
    RtbTempo t = rtbTempo(q);
    rtCaixa(0, 0, 1920, 1080, 0, RT_FUNDO);
    rtaFundo(q, "estreia21/telas/martian-hero.jpg", 270, -62, 1970, 1108, 1 - .85f*t.a + .34f*t.b,
             (float[]){1,1,.76f,.19f,.15f}, 5, (float[]){.37f,.07f,.04f,.14f,.58f,1}, 6);
    if (rtbEtapa(t, 0)) {
        int k = rtbGesto(t, .65f, .78f) < .55f ? 0 : rtbGesto(t, 1.8f, .77f) < .55f ? 1 : 2;
        unsigned tinta = k ? RT_TINTA : RT_BRANCO;
        rtaHistoria(126, 243, 731, 81, i18n("O Nuvio nas\nsuas cores."), 556,
                    i18n("Escolha uma cor de destaque ou deixe cada capa dar o tom."));
        rt5Paleta(138, 612, k, 65, 32);
        rtaTecla(124, 789, 0, 0, 500, "pipette", rt5Nome(k), rt5Cores[k], rt5Bases[k], tinta);
        rtConter("ritmo21/martian-logo.png", 1098, 641, 637, 119, 1);
        rtaTecla(1411, 827, 1, 0, 500, "play", i18n("Assistir"), rt5Cores[k], rt5Bases[k], tinta);
        rtFimGrupo();
    }
    if (rtbEtapa(t, 1)) {
        rtbTitulo(185, 67, i18n("O foco fica do seu jeito."),
                  i18n("Claro ou Discreto? A marca de seleção indica a cor em uso."));
        rt5Foco(q, 0, 1);
        rt5Foco(q, 1, rtbGesto(t, 4.83f, 1.07f));
        rtFimGrupo();
    }
    if (rtbEtapa(t, 2)) {
        float k = rtbGesto(t, 8.57f, 1.37f);
        rtaHistoria(126, 257, 682, 75, i18n("Conforto para\nos seus olhos."), 570,
                    i18n("Compare o brilho do texto e, quando disponível, a luz do fundo."));
        rtTexto(127, 606, 230, 28, 700, RT_TEXTO, i18n("Brilho do texto"));
        rtaDireita(362, 606, 295, 27, 500, RT_TEXTO, k > .6f ? i18n("Mais claro") : i18n("Normal"));
        rtbBarra(128, 681, 531, 10, .42f + .27f*k, RT_RGB(218,197,234), 1);
        rtTexto(127, 778, 608, 25, 500, RT_RGB(223,216,228), i18n("O ajuste vale para o Nuvio nesta TV."));
        rt5Comparar(k);
        rtFimGrupo();
    }
}

// 07 · Assistir Juntos. Uma só posição alimenta as duas TVs da sala e,
// no capítulo seguinte, a barra da TV e o controle do Companion.
static int rtbPosicao(const R21Quadro *q, int segundo, char codigo[16])
{
    if (q->tela == RT_DEMO) segundo = q->segundosDemo;
    if (segundo < 0) segundo = 0;
    if (segundo > 6960) segundo = 6960;
    snprintf(codigo, 16, "%d:%02d:%02d", segundo / 3600, segundo / 60 % 60, segundo % 60);
    return segundo;
}

static const char *const rt6Rostos[] = {"ritmo21/studio-5.png", "ritmo21/studio-3.png", "ritmo21/studio-11.png"};
static const char *const rt6Pessoas[] = {"Lia", "Bia", "Rui"};

static void rt6Votacao(const R21Quadro *q, RtbTempo t)
{
    float p = rtbGesto(t, 1.23f, 1.45f);
    rtaHistoria(125, 284, 759, 74, i18n("Hoje quem escolhe\né a turma."), 575,
                i18n("Cada pessoa vota pelo celular. O filme vencedor aparece na TV."));
    for (int j = 0; j < 3; ++j)
        rtConter(rt6Rostos[j], 125 + j * 56.16f, 631, 72, 72, 1);
    rtTexto(340, 650, 474, 28, 700, RT_TEXTO, i18n("Escolher em grupo"));
    const char *cartazes[] = {"ritmo21/knives-out-poster.jpg", "guia20/interstellar-poster.jpg",
                              "ritmo21/grand-budapest-hotel-poster.jpg"};
    const int ordem[] = {0, 2, 1};
    for (int i = 0; i < 3; ++i) {
        int j = ordem[i], lateral = j != 1;
        float abrir = rtbGesto(t, j * .08f, .86f);
        float x = 901 + 297 * j, y = 266 + 54 * lateral + 32 * (1 - abrir);
        float escala = .94f + (lateral ? -.05f : .15f) * p;
        float angulo = (j - 1) * (7 - 2*p) * .017453293f;
        if (lateral) gfx_girar(angulo, x + 144.5f, y + 217);
        rtaCartaz(cartazes[j], x, y, 289, escala, abrir * (lateral ? 1 - .52f*p : 1), 0, 0);
        if (lateral) gfx_sem_girar();
    }
    int venceu = p > .72f;
    rtaTecla(1348, 833 + 6 * (1-p), 1, 0, 610, venceu ? "trophy" : "vote",
             venceu ? i18n("Interestelar venceu") : i18n("Votação aberta"),
             0, q->opaco || q->contraste ? RT_RGB(39,40,47) : 0, RT_TEXTO);
}

static void rt6Sala(const R21Quadro *q, RtbTempo t)
{
    float criar = rtbGesto(t, 4.66f, .75f), entrar = rtbGesto(t, 5.31f, 1.12f);
    int aberta = criar > .64f, pessoas = entrar > .83f ? 3 : entrar > .3f ? 2 : 1;
    rtaHistoria(127, 235, 784, 74, i18n("Uma sala para\ntodo mundo."), 595,
                i18n("Abra a sala e convide os amigos. Cada pessoa usa uma fonte compatível."));
    rtaTecla(124, 611.5f, 0, 0, 520, aberta ? "check" : "users",
             aberta ? i18n("Sala criada") : i18n("Abrir sala"),
             aberta ? rt5Cores[3] : RT_RGB(247,246,243),
             aberta ? rt5Bases[3] : RT_RGB(234,233,229), RT_TINTA);
    if (criar <= 0) return;
    rtGrupo(1042, 520, 1, criar);
    rtSombra(0, 0, 640, 302, 36, .30f);
    rtCaixa(0, 0, 640, 302, 36, rtAlfa(RT_RGB(14,15,18), q->opaco ? 1 : .93f));
    rtTexto(36, 23, 330, 30, 700, RT_TEXTO, i18n("Na sala"));
    rtaDireita(398, 28, 201, 22, 500, RT_SUAVE,
               pessoas == 3 ? i18n("Todos prontos") : i18n("Aguardando"));
    for (int j = 0; j < 3; ++j) {
        int pronto = j < pessoas;
        rtGrupo(54 + j * 191, 79, 1, pronto ? 1 : .78f);
        rtConter(rt6Rostos[j], 27, 0, 96, 96, 1);
        rtCentro(0, 112, 150, 22, 600, RT_TEXTO, rt6Pessoas[j]);
        rtCentro(0, 156, 150, 18, 500, q->contraste ? RT_TEXTO : RT_META,
                 pronto ? i18n("Na sala") : i18n("Convidado"));
        rtFimGrupo();
    }
    rtFimGrupo();
}

static void rt6Televisao(int j, int tocar, const char *codigo, float posicao)
{
    const float w = 814, h = 814 * .56f;
    char nome[96];
    snprintf(nome, sizeof(nome), i18n("TV de %s"), rt6Pessoas[j]);
    rtGrupo(j ? 980 : 124, 340, 1, 1);
    rtSombra(0, 0, w, h, 26, .45f);
    rtFoto("guia20/interstellar-hero.jpg", 0, 0, w, h, 26, 1);
    rtDegrade(0, 0, w, h, 26, 0, rtAlfa(RT_RGB(9,9,15), .16f), rtAlfa(RT_RGB(9,9,15), .03f));
    rtDegrade(0, h*.36f, w, h*.64f, 26, 0, rtAlfa(RT_RGB(9,9,15), 0), rtAlfa(RT_RGB(7,7,9), .79f));
    rtContorno(0, 0, w, h, 26, 1, rtAlfa(RT_BRANCO, .09f));
    rtCaixa(w/2 - 41, h/2 - 41, 82, 82, 41, rtAlfa(RT_RGB(17,17,22), .75f));
    rtIcone(tocar ? "pause" : "play", w/2 - 20, h/2 - 20, 40, RT_TEXTO);
    rtTexto(39, h - 105, 225, 25, 700, RT_TEXTO, codigo);
    rtbBarra(40, h - 46.5f, w - 80, 7, posicao, RT_TEXTO, 0);
    rtConter(rt6Rostos[j], 3, h + 28, 70, 70, 1);
    rtTexto(97, h + 44, 427, 29, 700, RT_TEXTO, nome);
    rtaDireita(w - 265, h + 46, 258, 25, 500, tocar ? RT_RGB(188,245,205) : RT_TEXTO,
               tocar ? i18n("Reproduzindo") : i18n("Em pausa"));
    rtFimGrupo();
}

static void rtCena6(const R21Quadro *q)
{
    RtbTempo t = rtbTempo(q);
    rtCaixa(0, 0, 1920, 1080, 0, RT_FUNDO);
    rtaFundo(q, "guia20/interstellar-hero.jpg", 0, 0, 1920, 1080, 1 - .84f*t.b,
             (float[]){1,.89f,.57f-.28f*t.a,.14f,.1f}, 5, (float[]){.44f,.02f,.09f,.18f,.75f,1}, 6);
    if (rtbEtapa(t, 0)) {
        rt6Votacao(q, t);
        rtFimGrupo();
    }
    if (rtbEtapa(t, 1)) {
        rt6Sala(q, t);
        rtFimGrupo();
    }
    if (rtbEtapa(t, 2)) {
        int tocar = q->tela == RT_DEMO ? q->tocando : !t.fixo && (t.t < 9.51f || t.t > 11.4f);
        char codigo[16];
        float dt = fminf(1.5f, fmaxf(0, t.t - 8)) + fmaxf(0, t.t - 11.4f);
        int segundo = rtbPosicao(q, 3858 + (int)dt, codigo);
        rtbTitulo(154, 67, i18n("Uma pausa para todos."),
                  i18n("Mesmo em casas diferentes, vocês param e voltam no mesmo instante."));
        rt6Televisao(0, tocar, codigo, segundo/6960.f);
        rt6Televisao(1, tocar, codigo, segundo/6960.f);
        rtFimGrupo();
    }
}

// 08 · Companion. A digitação, o estado da sessão e o tempo vêm das mesmas
// variáveis em ambas as telas. O código de pareamento é sempre ilustrativo.
static void rt7BuscaTV(float x, float y, float w, float parte)
{
    char termo[192];
    rtaDigitar(termo, sizeof(termo), i18n("A Chegada"), parte);
    rtGrupo(x, y, 1, 1);
    rtCaixa(0, 0, w, 72, 36, rtAlfa(RT_BRANCO, .08f));
    rtIcone("search", 26, 22, 28, RT_TEXTO);
    if (termo[0]) {
        rtTexto(70, 20, w - 165, 26, 600, RT_TEXTO, termo);
        rtCaixa(86 + fminf(w - 165, rtLargura(termo, 26, 600)), 20, 3, 32, 1.5f, RT_RGB(217,63,181));
    } else {
        rtTexto(70, 20, w - 150, 26, 500, RT_META, i18n("Filmes, séries, pessoas"));
    }
    rtCaixa(w - 62, 10, 52, 52, 26, rtAlfa(RT_BRANCO, .12f));
    rtIcone("smartphone", w - 48, 24, 24, RT_TEXTO);
    rtFimGrupo();
}

static void rt7Aparelho(int conectado)
{
    unsigned metal = RT_RGB(119,124,137);
    rtSombra(0, 0, 356, 718, 53, .65f);
    rtCaixa(-4, 138, 5, 39, 2.5f, metal);
    rtCaixa(-4, 208, 5, 71, 2.5f, metal);
    rtCaixa(-4, 296, 5, 71, 2.5f, metal);
    rtCaixa(355, 227, 5, 103, 2.5f, RT_RGB(122,130,143));
    rtDegrade(0, 0, 356, 718, 53, 1, RT_RGB(161,165,180), RT_RGB(36,39,50));
    rtCaixa(3, 3, 350, 712, 51, RT_RGB(6,6,8));
    rtDegrade(10, 10, 336, 698, 45, 0, RT_RGB(37,50,70), RT_RGB(11,12,14));
    rtDegrade(10, 10, 336, 698, 45, 0, rtAlfa(RT_RGB(10,11,16), 0), rtAlfa(RT_RGB(10,11,16), .74f));
    rtCaixa(123, 20, 110, 27, 13.5f, RT_PRETO);
    rtTexto(42, 25, 73, 15, 700, RT_TEXTO, "20:45");
    rtIcone("audio-lines", 290, 25, 18, RT_TEXTO);
    rtCaixa(21, 73, 314, 48, 24, rtAlfa(RT_RGB(8,10,15), .79f));
    rtContorno(21, 73, 314, 48, 24, 1, rtAlfa(RT_BRANCO, .13f));
    rtIcone("tv", 39, 85, 23, RT_TEXTO);
    rtTexto(76, 84, 210, 21, 700, RT_TEXTO, i18n("TV da sala"));
    rtCaixa(297, 91, 12, 12, 6, conectado ? RT_RGB(94,231,167) : RT_META);
    rtCaixa(126, 690, 104, 4, 2, rtAlfa(RT_BRANCO, .67f));
}

static void rt7Codigo(float x, float y, float w, float tam, float espaco)
{
    const float diametro = tam * .31f, distancia = diametro + espaco;
    for (int i = 0; i < 6; ++i) {
        float px = x + w/2 + (i - 2.5f)*distancia + (i < 3 ? -1 : 1)*tam*.28f;
        rtCaixa(px - diametro/2, y + tam*.45f, diametro, diametro, diametro/2, RT_TEXTO);
    }
}

static void rt7Pareamento(float ok)
{
    int pronto = ok > .8f;
    rtMarca(114, 161, 128, 1);
    rtCentro(17, 315, 322, 29, 700, RT_TEXTO, pronto ? i18n("Tudo pronto") : i18n("Conectar à TV"));
    rtCentro(25, 371, 306, 22, 500, RT_SUAVE, pronto ? i18n("Perfil de Lia") : i18n("Código da TV"));
    if (ok < 1) {
        rtGrupo(0, 0, 1, 1 - ok);
        rt7Codigo(20, 426, 316, 37, 5);
        rtFimGrupo();
    }
    if (ok > 0) {
        float lado = 66 * (.81f + .19f * ok);
        rtIcone("circle-check", 178 - lado/2, 457 - lado/2, lado, rtAlfa(RT_RGB(149,228,188), ok));
    }
    rtCaixa(38, 537, 280, 64, 32, RT_TEXTO);
    rtCentro(47, 555, 262, 23, 700, RT_TINTA, pronto ? i18n("Abrir controle") : i18n("Conectar"));
}

static void rt7Teclado(float parte)
{
    char termo[192];
    rtaDigitar(termo, sizeof(termo), i18n("A Chegada"), parte);
    rtTexto(28, 158, 300, 36, 700, RT_TEXTO, i18n("Buscar"));
    rtCaixa(24, 232, 308, 59, 29.5f, rtAlfa(RT_BRANCO, .095f));
    rtContorno(24, 232, 308, 59, 29.5f, 1, rtAlfa(RT_BRANCO, .21f));
    rtIcone("search", 39, 250, 24, RT_TEXTO);
    if (termo[0]) rtTexto(78, 247, 227, 23, 500, RT_TEXTO, termo);
    float cursor = termo[0] ? fminf(227, rtLargura(termo, 23, 500)) : 0;
    rtCaixa(81 + cursor, 249, 2, 25, 1, RT_TEXTO);
    rtParagrafo(33, 327, 281, 22, 500, RT_SUAVE,
                i18n("A busca abre na TV e você digita por aqui."), 3, 0);
    const char *teclas[] = {"QWERTYUIOP", "ASDFGHJKL", "ZXCVBNM"};
    for (int j = 0; j < 3; ++j) {
        int n = (int)strlen(teclas[j]);
        for (int i = 0; i < n; ++i) {
            char letra[2] = {teclas[j][i], 0};
            float x = (356 - n*30)/2 + i*30, y = 437 + j*55;
            rtCaixa(x, y, 27, 45, 7, rtAlfa(RT_BRANCO, .13f));
            rtCentro(x, y + 12.5f, 27, 16, 500, RT_TEXTO, letra);
        }
    }
    rtCaixa(90, 606, 176, 42, 9, rtAlfa(RT_BRANCO, .115f));
}

// A mesma busca em escala reduzida aparece na prévia do índice.
static void rt7CelularBusca(float x, float y, float escala, float parte)
{
    rtGrupo(x, y, escala, 1);
    rt7Aparelho(1);
    rt7Teclado(parte);
    rtFimGrupo();
}

static void rt7Controle(int pausado, float recuo, float pulso, const char *codigo, float posicao)
{
    const char *icones[] = {"play", "search", "users", "book-open"};
    const char *abas[] = {i18n("Agora"), i18n("Buscar"), i18n("Juntos"), i18n("Diário")};
    rtFoto("guia20/arrival-hero.jpg", 24, 151, 308, 184, 21, 1);
    rtTexto(27, 363, 246, 30, 700, RT_TEXTO, i18n("A Chegada"));
    rtIcone("bookmark-plus", 290, 362, 29, RT_TEXTO);
    rtbBarra(28, 425, 298, 6, posicao, RT_RGB(156,217,254), 0);
    rtTexto(29, 443, 135, 18, 500, RT_TEXTO, codigo);
    rtaDireita(211, 443, 112, 18, 500, RT_SUAVE, "1:56:00");
    float r = 37 * (1 + .12f*pulso);
    rtCaixa(178 - r, 527 - r, r*2, r*2, r, RT_TEXTO);
    rtIcone(pausado ? "play" : "pause", 161, 510, 34, RT_TINTA);
    rtIcone("rotate-ccw", 46, 508, 37, recuo > .5f ? RT_RGB(170,229,255) : RT_TEXTO);
    rtIcone("rotate-cw", 273, 508, 37, RT_TEXTO);
    rtCentro(51, 519.5f, 29, 13, 700, RT_TEXTO, "10");
    rtCentro(277, 519.5f, 29, 13, 700, RT_TEXTO, "10");
    for (int j = 0; j < 4; ++j) {
        unsigned cor = j ? RT_SUAVE : RT_RGB(155,213,252);
        rtIcone(icones[j], 50 + j*78, 608, 24, cor);
        rtCentro(25 + j*78, 642, 74, 15, 500, cor, abas[j]);
    }
}

static void rtCena7(const R21Quadro *q)
{
    RtbTempo t = rtbTempo(q);
    int demo = q->tela == RT_DEMO;
    float ok = rtRampa(t.t, 1.54f, 2.44f), busca = rtRampa(t.t, 5.02f, 6.73f);
    int pausa = demo ? !q->tocando : t.t >= 9.29f && t.t < 10.48f;
    float recuo = demo ? (q->segundosDemo < 3859) : rtRampa(t.t, 10.55f, 10.88f);
    float dx = rtbGesto(t, 0, .81f);
    float pulso = t.fixo ? 0 : sinf(3.14159265f * rtRampa(t.t, 9.13f, 9.56f));
    char codigo[16];
    int segundo = rtbPosicao(q, recuo > .5f ? 3849 : 3859, codigo);
    float posicao = demo ? segundo / 6960.f : (3859 - 10*recuo) / 6960.f;
    rtCaixa(0, 0, 1920, 1080, 0, RT_FUNDO);
    rtaFundo(q, "guia20/arrival-hero.jpg", 220, -107, 2060, 1198, .27f + .70f*t.b,
             (float[]){.99f,.98f,.67f,.13f,.2f}, 5, (float[]){.33f,0,.07f,.15f,.72f,1}, 6);
    if (t.b < 1 && !q->contraste)
        rtLuz(1461, 414, 1138, 1240, rtAlfa(RT_RGB(73,113,176), .28f * (1 - t.b)));
    if (rtbEtapa(t, 0)) {
        rtaHistoria(127, 250, 881, 79, i18n("Seu celular e a TV,\nconectados."), 644,
                    i18n("Use o QR ou o código da TV. Confirme a conexão em um perfil adulto."));
        if (ok < 1) {
            rtGrupo(128, 643, 1, 1 - ok);
            rtTexto(0, 0, 690, 24, 500, RT_META, i18n("Código da TV"));
            rt7Codigo(0, 43, 185, 53, 10);
            rtFimGrupo();
        }
        if (ok > 0) {
            rtGrupo(0, 17 * (1 - ok), 1, ok);
            rtaTecla(125, 699, 0, 0, 615, "circle-check", i18n("Celular conectado"),
                     rt5Cores[3], rt5Bases[3], RT_TINTA);
            rtFimGrupo();
        }
        rtFimGrupo();
    }
    if (rtbEtapa(t, 1)) {
        rtaHistoria(126, 240, 916, 76, i18n("Digite pelo celular."), 678,
                    i18n("Abra a busca. O texto aparece na TV enquanto você escreve."));
        rt7BuscaTV(126, 518, 701, busca);
        if (busca > 0) {
            rtGrupo(129, 636 + 19 * (1 - busca), 1, busca);
            rtSombra(0, 0, 322, 186, 19, .45f);
            rtFoto("guia20/arrival-hero.jpg", 0, 0, 322, 186, 19, 1);
            rtContorno(0, 0, 322, 186, 19, 1, rtAlfa(RT_BRANCO, .09f));
            rtTexto(356, 39, 500, 37, 700, RT_TEXTO, i18n("A Chegada"));
            rtTexto(358, 98, 492, 25, 500, RT_SUAVE, i18n("Filme   ·   2016"));
            rtFimGrupo();
        }
        rtFimGrupo();
    }
    if (rtbEtapa(t, 2)) {
        rtaHistoria(127, 234, 799, 77, i18n("O controle já\nestá na sua mão."), 593,
                    i18n("Pause, volte dez segundos ou troque o áudio e as legendas."));
        rtIcone(pausa ? "pause" : recuo > .5f ? "rotate-ccw" : "play", 128, 669, 34, RT_TEXTO);
        rtTexto(183, 666, 424, 31, 700, RT_TEXTO, i18n("A Chegada"));
        rtaDireita(623, 667, 196, 29, 500, RT_TEXTO, codigo);
        rtbBarra(128, 741, 691, 6, posicao, RT_RGB(162,223,255), 0);
        rtFimGrupo();
    }
    if (dx <= 0) return;
    rtGrupo(1215.37f, 146.67f + 47 * (1 - dx), 1.026f, dx);
    rt7Aparelho(ok > .8f);
    if (t.a < 1) {
        rtGrupo(0, 0, 1, 1 - t.a);
        rt7Pareamento(ok);
        rtFimGrupo();
    }
    if (t.a > 0 && t.b < 1) {
        rtGrupo(0, 0, 1, t.a * (1 - t.b));
        rt7Teclado(busca);
        rtFimGrupo();
    }
    if (t.b > 0) {
        rtGrupo(0, 0, 1, t.b);
        rt7Controle(pausa, recuo, pulso, codigo, posicao);
        rtFimGrupo();
    }
    rtFimGrupo();
}
