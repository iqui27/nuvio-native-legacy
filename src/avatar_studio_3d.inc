// Coleção Studio 3D. As setas mostram uma prévia, OK escolhe a peça e só
// "Usar avatar" publica a receita. A transformação usa o mesmo caminho, mas
// recebe a cópia pronta para confirmar depois, sem escrever no perfil.
enum { S3_TOPO, S3_ABA, S3_GRADE, S3_OPCAO, S3_EXTRA, S3_ACAO, S3_DIALOGO, S3_TOTAL };
enum { S3_ROSTO, S3_CABELO, S3_OCULOS, S3_BRINCO, S3_REACAO, S3_ABAS };
enum { S3_VER, S3_SORTEAR, S3_COMPARAR, S3_DESFAZER, S3_CANCELAR, S3_USAR, S3_ACOES };
enum { S3_PREVIAS = 4, S3_HIST = 32 };
_Static_assert(AVATAR_3D_ROSTOS >= AVATAR_3D_OCULOS && AVATAR_3D_ROSTOS >= AVATAR_3D_BRINCOS,
               "As miniaturas e o foco devem comportar a maior grade");

typedef struct {
  GLuint tex;
  unsigned ctx;
  float aspecto;
  int tentou;
} ImagemStudio3D;

typedef struct {
  ImagemStudio3D imagem;
  NvLook3D look;
  int expressao;
  Uint64 uso;
} PreviaStudio3D;

static PreviaStudio3D previas3D[S3_PREVIAS];
static Uint64 uso3D;
static NvLook3D resultado3D;
static int temResultado3D;

static struct {
  NvLook3D entrada, atual, variacoes[AVATAR_3D_ROSTOS], historico[S3_HIST];
  int rascunho, doClassico, nHist, aba, linha, coluna, comparar, dialogo, descartar;
  int pagina[S3_ABAS];
  int pausar, quadroFixo, erro, fundo;
  Uint32 agora, inicio, sorteio;
  float foco[S3_TOTAL][AVATAR_3D_ROSTOS], velocidade[S3_TOTAL][AVATAR_3D_ROSTOS];
  ImagemStudio3D mini[AVATAR_3D_ROSTOS], veu;
  GfxMini fundoPronto;
  unsigned fundoCtx;
  int fundoId, fundoFalhou;
  GfxRect fundoRosto;
} s3;

static int igual3D(NvLook3D a, NvLook3D b) {
  return a.id == b.id && a.cut == b.cut && a.skin == b.skin && a.tint == b.tint &&
         a.iris == b.iris && a.frame == b.frame && a.lens == b.lens && a.jewel == b.jewel &&
         a.side == b.side && a.gesture == b.gesture && a.speed == b.speed && a.pose == b.pose;
}

static void soltarImagem3D(ImagemStudio3D *i) {
  if (i->tex && i->ctx == gfx_ctx_geracao()) gfx_tex_rgba_destruir(i->tex);
  memset(i, 0, sizeof *i);
}

static void criarImagem3D(ImagemStudio3D *i, SDL_Surface *s) {
  soltarImagem3D(i);
  i->ctx = gfx_ctx_geracao();
  i->tentou = 1;
  if (!s) return;
  if (s->pixels && s->w > 0 && s->h > 0 && s->pitch == 4*s->w) {
    i->tex = gfx_tex_rgba_criar(s->w,s->h,s->pixels);
    i->aspecto = s->w/(float)s->h;
  }
  SDL_FreeSurface(s);
}

unsigned avatar_studio_previa_3d(NvLook3D look, int expressao) {
  if (!avatar_kit_valido_3d(look) || (unsigned)expressao >= AVATAR_3D_QUADROS) return 0;
  unsigned ctx = gfx_ctx_geracao();
  // Reação e andamento escolhem o instante, não os pixels do quadro.
  look.gesture = look.speed = 0;
  PreviaStudio3D *slot = &previas3D[0];
  for (int i = 0; i < S3_PREVIAS; i++) {
    PreviaStudio3D *p = &previas3D[i];
    if (p->imagem.ctx != ctx) {
      soltarImagem3D(&p->imagem);
      p->uso = 0;
    }
    if (p->imagem.tentou && p->expressao == expressao && igual3D(look,p->look)) {
      p->uso = ++uso3D;
      return p->imagem.tex;
    }
    if (p->uso < slot->uso) slot = p;
  }
  criarImagem3D(&slot->imagem, avatar_kit_compor_3d(NULL,look,expressao));
  slot->look = look;
  slot->expressao = expressao;
  slot->uso = ++uso3D;
  return slot->imagem.tex;
}

void avatar_studio_liberar_previas(void) {
  for (int i = 0; i < S3_PREVIAS; i++) soltarImagem3D(&previas3D[i].imagem);
  memset(previas3D,0,sizeof previas3D);
  uso3D = 0;
  avatar_kit_liberar_cache();
}

int avatar_studio_resultado_3d(NvLook3D *out) {
  if (!temResultado3D || !out) return 0;
  *out = resultado3D;
  return 1;
}

static void limparGrade3D(void) {
  for (int i = 0; i < AVATAR_3D_ROSTOS; i++) soltarImagem3D(&s3.mini[i]);
}

static void limparStudio3D(void) {
  modo3D = temResultado3D = 0;
  limparGrade3D();
  soltarImagem3D(&s3.veu);
  if (s3.fundoCtx == gfx_ctx_geracao()) gfx_mini_liberar(&s3.fundoPronto);
  avatar_studio_liberar_previas();
  memset(&s3,0,sizeof s3);
}

static void iniciarStudio3D(NvLook3D look, Uint32 agora, int rascunho, int doClassico) {
  if (!avatar_kit_valido_3d(look)) return;
  liberarPrevia();
  avatar_kit_liberar_cache();
  aberto = modo3D = 1;
  s3.entrada = s3.atual = look;
  s3.inicio = s3.agora = agora;
  s3.sorteio = agora ^ SDL_GetTicks() ^ (Uint32)(look.id+1);
  s3.rascunho = rascunho;
  s3.doClassico = doClassico;
  s3.linha = S3_GRADE;
  s3.coluna = look.id;
  for (int i = 0; i < S3_ABAS; i++) s3.pagina[i] = 0;
  s3.pagina[S3_ROSTO] = look.id/8;
  s3.foco[S3_GRADE][look.id] = 1;
  s3.fundo = -1;
  for (int i = 0; i < AVATAR_3D_ROSTOS; i++)
    s3.variacoes[i] = i == look.id ? look : avatar_kit_exemplo_3d(i);
}

static void abrirNovoStudio3D(int indice, const char *nome, NvLook3D look, Uint32 agora, int rascunho) {
  avatar_studio_fechar();
  if (!rascunho && !definirAlvo(indice)) return;
  snprintf(nomePerfil,sizeof nomePerfil,"%s",nome ? nome : "");
  iniciarStudio3D(look,agora,rascunho,0);
}

void avatar_studio_abrir_3d(int indice, const char *nome, NvLook3D look, Uint32 agora) {
  abrirNovoStudio3D(indice,nome,look,agora,0);
}

void avatar_studio_abrir_rascunho(const char *nome, NvLook3D look, Uint32 agora) {
  abrirNovoStudio3D(0,nome,look,agora,1);
}

static int movimentoReduzido3D(void) {
  return anim_politica_reduzida || ajustes_animacoes_reduzidas();
}

static const float ritmo3D[] = {.71f,1,1.28f};

unsigned avatar_studio_reacao_perfil(int indice, Uint32 focoMs) {
  // Atraso curto evita decodificar folhas ao varrer a lista com as setas.
  // O repouso sempre vem do PNG local, inclusive em uma TV sem a coleção.
  NvLook3D look;
  if (focoMs < 180 || focoMs >= 1580 || movimentoReduzido3D() ||
      !avatar_store_3d_em_cache(indice,&look)) return 0;
  float t = (focoMs-180)*ritmo3D[look.speed];
  if (t >= 940) return 0;
  if (look.gesture == 1)
    return t >= 168 && t < 365 ? avatar_studio_previa_3d(look,AVATAR_3D_ACENO) : 0;
  if (look.gesture == 2 && t < 135) return avatar_studio_previa_3d(look,AVATAR_3D_ACENO);
  int expr = look.gesture == 3 && t >= 146 && t < 475 ? AVATAR_3D_PISCADA : AVATAR_3D_SORRISO;
  return avatar_studio_previa_3d(look,expr);
}

static int quantidade3D(int linha) {
  static const int tamanhos[] = {AVATAR_3D_ROSTOS,AVATAR_3D_CORTES,AVATAR_3D_OCULOS,
                                 AVATAR_3D_BRINCOS,AVATAR_3D_REACOES};
  NvLook3D v = s3.atual;
  switch (linha) {
    case S3_TOPO: return movimentoReduzido3D() ? 1 : 2;
    case S3_ABA: return S3_ABAS;
    case S3_GRADE: return tamanhos[s3.aba];
    case S3_OPCAO:
      if (s3.aba == S3_ROSTO) return AVATAR_3D_TONS;
      if (s3.aba == S3_CABELO) return avatar_kit_sem_cabelo_3d(v) ? 0 : AVATAR_3D_TONS;
      if (s3.aba == S3_OCULOS) return v.frame && v.frame != 10 ? AVATAR_3D_LENTES : 0;
      if (s3.aba == S3_BRINCO) return v.jewel ? 3 : 0;
      return 3;
    case S3_EXTRA: return s3.aba == S3_ROSTO ? AVATAR_3D_IRIS : s3.aba == S3_REACAO ? 3 : 0;
    case S3_ACAO: return S3_ACOES;
    case S3_DIALOGO: return 2;
    default: return 0;
  }
}

static int selecionado3D(int linha) {
  NvLook3D v = s3.atual;
  const int principal[] = {v.id,v.cut,v.frame,v.jewel,v.gesture};
  const int opcao[] = {v.skin,v.tint,v.lens,v.side,v.pose};
  switch (linha) {
    case S3_TOPO: return 1;
    case S3_ABA: return s3.aba;
    case S3_GRADE: return principal[s3.aba];
    case S3_OPCAO: return opcao[s3.aba];
    case S3_EXTRA: return s3.aba == S3_ROSTO ? v.iris : v.speed;
    case S3_ACAO: return S3_USAR;
    default: return 0;
  }
}

static int ativo3D(int linha, int coluna) {
  if (coluna < 0 || coluna >= quantidade3D(linha)) return 0;
  if (linha != S3_ACAO) return 1;
  if (coluna == S3_DESFAZER) return s3.nHist > 0;
  if (coluna == S3_COMPARAR) return !igual3D(s3.entrada,s3.atual);
  return 1;
}

static NvLook3D opcao3D(int linha, int coluna) {
  NvLook3D v = s3.atual;
  if (linha == S3_GRADE) {
    if (s3.aba == S3_ROSTO) return s3.variacoes[coluna];
    if (s3.aba == S3_CABELO) {
      v.cut = coluna;
      if (avatar_kit_tecido_3d(v) != avatar_kit_tecido_3d(s3.atual) || avatar_kit_sem_cabelo_3d(v))
        v.tint = 0;
    }
    if (s3.aba == S3_OCULOS) { v.frame = coluna; if (!coluna || coluna == 10) v.lens = 0; }
    if (s3.aba == S3_BRINCO) { v.jewel = coluna; if (!coluna) v.side = 0; }
    if (s3.aba == S3_REACAO) v.gesture = coluna;
  } else if (linha == S3_OPCAO) {
    if (s3.aba == S3_ROSTO) v.skin = coluna;
    if (s3.aba == S3_CABELO) v.tint = coluna;
    if (s3.aba == S3_OCULOS) v.lens = coluna;
    if (s3.aba == S3_BRINCO) v.side = coluna;
    if (s3.aba == S3_REACAO) v.pose = coluna;
  } else if (linha == S3_EXTRA) {
    if (s3.aba == S3_ROSTO) v.iris = coluna;
    if (s3.aba == S3_REACAO) v.speed = coluna;
  }
  return v;
}

static NvLook3D visual3D(void) {
  return s3.comparar ? s3.entrada : opcao3D(s3.linha,s3.coluna);
}

static int semMovimento3D(void) {
  return s3.pausar || movimentoReduzido3D();
}

static void reagir3D(int manual) {
  s3.inicio = s3.agora;
  s3.quadroFixo = manual && semMovimento3D() && !s3.quadroFixo;
}

// Na TV as coleções grandes ficam em páginas de duas fileiras. A página é
// uma janela da mesma grade: os índices v3, o item salvo e o toque não mudam.
static int gradePaginada3D(void) {
  return layout_tv_ativo() &&
         (s3.aba == S3_ROSTO || s3.aba == S3_OCULOS || s3.aba == S3_BRINCO);
}

// Controle e toque compartilham as mesmas colunas. Na última fileira
// incompleta, o deslocamento mantém os itens centralizados no painel.
static int colunasGrade3D(void) {
  static const int colunas[S3_ABAS] = {6,2,4,6,4};
  return gradePaginada3D() ? 4 : colunas[s3.aba];
}

static int itensPaginaGrade3D(void) {
  return gradePaginada3D() ? colunasGrade3D()*2 : AVATAR_3D_ROSTOS;
}

static int paginasGrade3D(int n) {
  int por = itensPaginaGrade3D();
  return (n+por-1)/por;
}

static int inicioPaginaGrade3D(void) {
  return gradePaginada3D() ? s3.pagina[s3.aba]*itensPaginaGrade3D() : 0;
}

static int fimPaginaGrade3D(int n) {
  int fim = inicioPaginaGrade3D()+itensPaginaGrade3D();
  return fim < n ? fim : n;
}

static void paginaDoItem3D(int coluna) {
  int n = quantidade3D(S3_GRADE), por = itensPaginaGrade3D();
  int paginas = paginasGrade3D(n), pagina = coluna/por;
  if (pagina >= paginas) pagina = paginas-1;
  if (pagina < 0) pagina = 0;
  s3.pagina[s3.aba] = pagina;
}

static void focar3D(int linha, int coluna) {
  if (!modo3D || !aberto || !ativo3D(linha,coluna)) return;
  if (s3.dialogo) {
    if (linha == S3_DIALOGO) s3.descartar = coluna;
    return;
  }
  if (linha == S3_DIALOGO || (linha == s3.linha && coluna == s3.coluna)) return;
  NvLook3D anterior = visual3D();
  s3.comparar = 0;
  if (linha == S3_ABA && coluna != s3.aba) {
    limparGrade3D();
    s3.aba = coluna;
    paginaDoItem3D(selecionado3D(S3_GRADE));
  }
  if (linha == S3_GRADE) paginaDoItem3D(coluna);
  s3.linha = linha;
  s3.coluna = coluna;
  if (!igual3D(anterior,visual3D())) reagir3D(0);
}

static int margemGrade3D(int i, int n, int colunas) {
  int resto = n % colunas;
  return i >= n-resto ? (colunas-resto)/2 : 0;
}

static int indiceFileira3D(int col, int inicio, int n, int largura) {
  int x = col%largura + margemGrade3D(col,n,largura) - margemGrade3D(inicio,n,largura);
  int alvo = inicio + (x < 0 ? 0 : x);
  return alvo < n ? alvo : n-1;
}

static void moverHorizontalGrade3D(int dx, int lin, int col, int largura) {
  int n = quantidade3D(lin);
  if (!gradePaginada3D()) {
    int alvo = col+dx;
    while (alvo >= 0 && alvo < n && !ativo3D(lin,alvo)) alvo += dx;
    if (col/largura != alvo/largura) return;
    focar3D(lin,alvo);
    return;
  }
  int por = itensPaginaGrade3D(), inicio = s3.pagina[s3.aba]*por;
  int fim = fimPaginaGrade3D(n), local = col-inicio;
  int x = local%largura;
  int virar = dx < 0 ? x == 0 : x == largura-1 || col+1 >= fim;
  if (!virar) {
    focar3D(lin,col+dx);
    return;
  }
  int pagina = s3.pagina[s3.aba]+dx;
  if (pagina < 0 || pagina >= paginasGrade3D(n)) return;
  int novoInicio = pagina*por, novoFim = novoInicio+por;
  if (novoFim > n) novoFim = n;
  int alvo = novoInicio+(local/largura)*largura+(dx > 0 ? 0 : largura-1);
  if (alvo >= novoFim) alvo = novoFim-1;
  focar3D(lin,alvo);
}

static void mover3D(int dx, int dy) {
  if (s3.dialogo) {
    if (dx) s3.descartar = dx > 0;
    return;
  }
  int lin = s3.linha, col = s3.coluna;
  int largura = colunasGrade3D();
  if (dx) {
    if (lin == S3_GRADE) moverHorizontalGrade3D(dx,lin,col,largura);
    else {
      int alvo = col+dx;
      while (alvo >= 0 && alvo < quantidade3D(lin) && !ativo3D(lin,alvo)) alvo += dx;
      focar3D(lin,alvo);
    }
    return;
  }
  if (lin == S3_GRADE) {
    int n = quantidade3D(lin);
    if (gradePaginada3D()) {
      int inicioPagina = inicioPaginaGrade3D(), fim = fimPaginaGrade3D(n);
      int total = fim-inicioPagina, local = col-inicioPagina;
      int fileiras = (total+largura-1)/largura, fileira = local/largura+dy;
      if (fileira >= 0 && fileira < fileiras) {
        int inicio = fileira*largura;
        focar3D(lin,inicioPagina+indiceFileira3D(local,inicio,total,largura));
        return;
      }
    } else {
      int inicio = (col/largura+dy)*largura;
      if (inicio >= 0 && inicio < n) {
        focar3D(lin,indiceFileira3D(col,inicio,n,largura));
        return;
      }
    }
  }
  do { lin += dy; } while (lin >= S3_TOPO && lin <= S3_ACAO && !quantidade3D(lin));
  if (lin < S3_TOPO || lin > S3_ACAO) return;
  col = selecionado3D(lin);
  if (lin == S3_GRADE && dy < 0) {
    int n = quantidade3D(lin);
    if (gradePaginada3D()) {
      int por = itensPaginaGrade3D(), pagina = col/por;
      int inicioPagina = pagina*por, fim = inicioPagina+por;
      if (fim > n) fim = n;
      int total = fim-inicioPagina, local = col-inicioPagina;
      int inicio = ((total-1)/largura)*largura;
      col = inicioPagina+indiceFileira3D(local,inicio,total,largura);
    } else {
      int inicio = ((n-1)/largura)*largura;
      col = indiceFileira3D(col,inicio,n,largura);
    }
  }
  if (col >= quantidade3D(lin)) col = quantidade3D(lin)-1;
  focar3D(lin,col);
}

static void mudar3D(NvLook3D look, int guardar) {
  if (!igual3D(look,s3.atual)) {
    if (guardar) {
      if (s3.nHist == S3_HIST) {
        memmove(s3.historico,s3.historico+1,(S3_HIST-1)*sizeof look);
        s3.nHist--;
      }
      s3.historico[s3.nHist++] = s3.atual;
    }
    if (s3.aba == S3_CABELO || s3.aba == S3_REACAO) limparGrade3D();
    s3.atual = s3.variacoes[look.id] = look;
    s3.erro = 0;
  }
  s3.comparar = 0;
  reagir3D(0);
}

static int aleatorio3D(int n) {
  s3.sorteio = s3.sorteio*1664525u+1013904223u;
  return (int)((s3.sorteio>>8)%(Uint32)n);
}

static void sortear3D(void) {
  int id = (s3.atual.id+1+aleatorio3D(AVATAR_3D_ROSTOS-1))%AVATAR_3D_ROSTOS;
  NvLook3D v = avatar_kit_exemplo_3d(id);
  v.cut = aleatorio3D(AVATAR_3D_CORTES);
  v.iris = aleatorio3D(AVATAR_3D_IRIS);
  v.tint = avatar_kit_sem_cabelo_3d(v) ? 0 : aleatorio3D(AVATAR_3D_TONS);
  v.frame = aleatorio3D(AVATAR_3D_OCULOS);
  v.lens = v.frame && v.frame != 10 ? aleatorio3D(AVATAR_3D_LENTES) : 0;
  v.jewel = aleatorio3D(AVATAR_3D_BRINCOS);
  v.side = 0;
  v.pose = aleatorio3D(3);
  v.gesture = aleatorio3D(AVATAR_3D_REACOES);
  mudar3D(v,1);
  focar3D(S3_ACAO,S3_SORTEAR);
}

static int cancelar3D(void) {
  if (s3.doClassico) {
    limparStudio3D();
    liberarPrevia();
    return 0;
  }
  avatar_studio_fechar();
  return -1;
}

static int sairStudio3D(void) {
  if (s3.dialogo) { s3.dialogo = 0; return 0; }
  if (s3.comparar) { s3.comparar = 0; return 0; }
  if (igual3D(s3.entrada,s3.atual)) return cancelar3D();
  s3.dialogo = 1;
  s3.descartar = 0;
  return 0;
}

static int aceitarStudio3D(void) {
  NvLook3D look = s3.atual;
  if (!s3.rascunho && !publicarAvatar(&look)) {
    s3.erro = 1;
    return 0;
  }
  avatar_studio_fechar();
  resultado3D = look;
  temResultado3D = 1;
  return 1;
}

static int eventoStudio3D(const SDL_Event *e) {
  if (e->type != SDL_KEYDOWN) return 0;
  SDL_Keycode k = e->key.keysym.sym;
  if (k == SDLK_RIGHT || k == SDLK_LEFT || k == SDLK_DOWN || k == SDLK_UP) {
    mover3D((k==SDLK_RIGHT)-(k==SDLK_LEFT),(k==SDLK_DOWN)-(k==SDLK_UP));
    return 0;
  }
  if (e->key.repeat) return 0;
  if (nv_tecla_voltar(e)) return sairStudio3D();
  int ok = k == SDLK_RETURN || k == SDLK_KP_ENTER || k == SDLK_SELECT || k == SDLK_SPACE;
  if (s3.dialogo) {
    if (ok && s3.descartar) return cancelar3D();
    if (ok) s3.dialogo = 0;
    return 0;
  }
  if (ok && s3.linha == S3_ABA) {
    focar3D(S3_GRADE,selecionado3D(S3_GRADE));
    return 0;
  }
  if (ok && s3.linha == S3_TOPO) {
    if (s3.coluna == 0) return sairStudio3D();
    k = SDLK_m;
  }
  if (ok && s3.linha >= S3_GRADE && s3.linha <= S3_EXTRA) {
    mudar3D(opcao3D(s3.linha,s3.coluna),1);
    return 0;
  }
  int acao = ok && s3.linha == S3_ACAO ? s3.coluna : -1;
  if (k == SDLK_m && !movimentoReduzido3D()) { s3.pausar = !s3.pausar; reagir3D(0); }
  if (k == SDLK_p || acao == S3_VER) reagir3D(1);
  if (acao == S3_SORTEAR) sortear3D();
  if ((k == SDLK_c || acao == S3_COMPARAR) && ativo3D(S3_ACAO,S3_COMPARAR)) {
    s3.comparar = !s3.comparar;
    reagir3D(0);
  }
  if ((k == SDLK_z || acao == S3_DESFAZER) && s3.nHist) {
    mudar3D(s3.historico[--s3.nHist],0);
    if (s3.linha != S3_ACAO || !ativo3D(s3.linha,s3.coluna))
      focar3D(S3_GRADE,selecionado3D(S3_GRADE));
  }
  if (acao == S3_CANCELAR) return sairStudio3D();
  if (acao == S3_USAR) return aceitarStudio3D();
  return 0;
}

static void atualizarStudio3D(float dt, Uint32 agora) {
  s3.agora = agora;
  if (s3.linha == S3_TOPO && movimentoReduzido3D()) s3.coluna = 0;
  int reduzido = semMovimento3D();
  for (int l = 0; l < S3_TOTAL; l++) {
    for (int c = 0; c < AVATAR_3D_ROSTOS; c++) {
      int ativo = s3.dialogo ? l == S3_DIALOGO && c == s3.descartar
                             : l == s3.linha && c == s3.coluna;
      float *foco = &s3.foco[l][c], *vel = &s3.velocidade[l][c];
      if (reduzido) { *foco = (float)ativo; *vel = 0; }
      else anim_mola_exata(foco,vel,(float)ativo,dt,22,ativo ? .72f : 1);
    }
  }
}

#ifdef NV_AVATAR_STUDIO_SHOT
int avatar_studio_teste_estado_3d(int *linha, int *coluna, int *aba, int *pagina) {
  if (!modo3D || !aberto) return 0;
  if (linha) *linha = s3.linha;
  if (coluna) *coluna = s3.coluna;
  if (aba) *aba = s3.aba;
  if (pagina) *pagina = s3.pagina[s3.aba];
  return 1;
}
#endif

#include "avatar_studio_3d_ui.inc"
