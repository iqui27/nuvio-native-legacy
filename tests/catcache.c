// Cache em disco do catalogo: ONDE ele e gravado e DE QUEM ele e.
//
// Os dois defeitos que este arquivo cobre eram invisiveis no Mac e fatais no
// Tizen e depois de um logout, respectivamente:
//
//   (a) o cache ia para a pasta do PACOTE (`dirArte`). No Tizen /app/art vem de
//       --preload-file, ou seja MEMFS: RAM apagada a cada recarga. A escrita
//       nao falha, o arquivo simplesmente nao existe na proxima abertura, e o
//       app pagava de novo os 14,5 s de rede medidos na TV.
//
//   (b) o cabecalho validava so a ESTRUTURA (magia, versao, sizeof, contagens).
//       Depois de trocar de conta ou de perfil, a home nascia com o catalogo da
//       ANTERIOR — e cada CatFileira leva `base[600]`, campo desse tamanho
//       porque o Xperience embute um JWT no CAMINHO. O arquivo e credencial.
//
// So src/catalogo.c e linkado, com dubles para tudo o resto: o cache nao
// depende de SDL, de rede nem da descoberta, e linkar o app inteiro aqui
// tornaria o teste lento e fragil (mesma razao de tests/catordem.sh).
#include <assert.h>
int ajustes_cw_concluido(void) { return 80; }
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>
#include "../src/catalogo.h"
#include "../src/progresso.h"
#include "nvtmp.h"

// Keep the interface English while metadata language changes independently.
int ajustes_idioma_ingles(void) { return 1; }
int ajustes_idioma(void) { return 1; }
int ajustes_fonte_biblioteca(void) { return 0; }
static const char *metadataLanguage = "pt-BR";
const char *desc_tmdb_idioma(void) { return metadataLanguage; }
// cat_carregar traduz o rotulo do tipo do catalogo do pacote por aqui. Devolver
// a entrada e o que i18n faz em portugues, que e o idioma deste teste.
const char *i18n(const char *s) { return s; }
const char *idioma_mes_data(int mes, const char *nomePt) { (void)mes; return nomePt; }

// --- DUBLES ------------------------------------------------------------------
// A pasta gravavel e a identidade sao entradas do teste, nao do ambiente: e
// mexendo nelas que se exercita a regra.
static char  dirDados[512];
static char  usuarioAtual[64];
static int   perfilAtual = 1;

const char *dados_dir(void)     { return dirDados; }
const char *sessao_usuario(void){ return usuarioAtual; }
int         perfis_ativo(void)  { return perfilAtual; }

const char *desc_genero_pt(const char *g) { return g; }
int prog_ler(ProgRegistro *saida, int max) { (void)saida; (void)max; return 0; }
int prog_gravar_local(const char *imdb, int t, int e, double p, double d, int tocou) {
  (void)imdb; (void)t; (void)e; (void)p; (void)d; (void)tocou; return 0;
}
int prog_gravar_local_video(const char *imdb, int t, int e, double p, double d, int tocou, const char *videoId) {
  (void)videoId; return prog_gravar_local(imdb, t, e, p, d, tocou);
}

// --- APOIO -------------------------------------------------------------------
static int existe(const char *dir, const char *nome) {
  char c[700]; struct stat st;
  snprintf(c, sizeof c, "%s/%s", dir, nome);
  return stat(c, &st) == 0;
}

// Nos blocos de IDENTIDADE nao interessa em qual das duas pastas o arquivo caiu
// — interessa se ele existe. Olhar so uma delas faria o resultado depender do
// bloco anterior em vez da regra sob teste.
static int cacheEmDisco(const char *a, const char *b) {
  return existe(a, "catalogo-rede.bin") || existe(b, "catalogo-rede.bin");
}

static int falhas;
static void confere(const char *o_que, int ok) {
  printf("  %-58s %s\n", o_que, ok ? "ok" : "FALHOU");
  if (!ok) falhas++;
}

// Um catalogo minimo mas REALISTA: a fileira leva uma `base` com cara de URL de
// addon com token no caminho, que e o dado cujo vazamento o teste (b) impede.
static void semearCatalogo(const char *marca) {
  CatItem *itens = calloc(4, sizeof *itens);
  CatFileira fil;
  int i;
  assert(itens);
  for (i = 0; i < 4; i++) {
    snprintf(itens[i].imdb, sizeof itens[i].imdb, "tt%d%s", 1000 + i, marca);
    snprintf(itens[i].titulo, sizeof itens[i].titulo, "Titulo %d de %s", i, marca);
  }
  memset(&fil, 0, sizeof fil);
  snprintf(fil.chave, sizeof fil.chave, "addon_movie_top");
  snprintf(fil.titulo, sizeof fil.titulo, "Top de %s", marca);
  snprintf(fil.tipo, sizeof fil.tipo, "movie");
  snprintf(fil.base, sizeof fil.base,
           "https://xperience.invalid/manifest/pid-%s/jwt-do-%s", marca, marca);
  snprintf(fil.catId, sizeof fil.catId, "top");
  fil.ini = 0; fil.n = 4;
  cat_definir_tudo(itens, 4, &fil, 1);
  free(itens);
}

int main(void) {
  char raiz[512], dirPacote[600];
  snprintf(raiz, sizeof raiz, "%snuvio-catcache-%d",
           nvt("/"), (int)getpid());
  snprintf(dirDados, sizeof dirDados, "%s/dados", raiz);
  snprintf(dirPacote, sizeof dirPacote, "%s/pacote", raiz);
  mkdir(raiz, 0755); mkdir(dirDados, 0755); mkdir(dirPacote, 0755);

  // (a) A PASTA GRAVAVEL GANHA DA PASTA DO PACOTE.
  //
  // O chamador continua passando `dirArte` — home.c e descoberta.c nao mudaram.
  // Quem decide e catalogo.c, e por isso as duas pontas concordam sozinhas.
  printf("==> cache vai para a pasta gravavel, nao para a do pacote\n");
  snprintf(usuarioAtual, sizeof usuarioAtual, "uuid-da-alice");
  perfilAtual = 1;
  semearCatalogo("alice");
  confere("cat_gravar_cache disse que gravou", cat_gravar_cache(dirPacote));
  confere("arquivo na pasta gravavel",    existe(dirDados, "catalogo-rede.bin"));
  confere("NADA na pasta do pacote",     !existe(dirPacote, "catalogo-rede.bin"));
  confere("nenhum .tmp esquecido",       !existe(dirDados, "catalogo-rede.bin.tmp"));
  // E o leitor tem de achar o que o escritor deixou, recebendo o MESMO dirArte.
  confere("cat_ler_cache acha o que foi gravado", cat_ler_cache(dirPacote) == 1);
  confere("catalogo do cache na memoria", cat_n() == 4 && cat_do_cache());
  {
    CatFileira vazio = *cat_fileira(0);
    CatItem estadoItens[4];
    unsigned long antes, depois;
    for (int i = 0; i < 4; i++) estadoItens[i] = *cat_item(i);
    vazio.n = 0; vazio.estado = 1;
    cat_definir_tudo(estadoItens, 4, &vazio, 1);
    confere("resposta vazia preserva a chave da fileira",
            cat_n_fileiras() == 1 && cat_fileira(0)->estado == 1 &&
            cat_fileira(0)->n == 0);
    antes = cat_assinatura_de(estadoItens, 4, &vazio, 1);
    estadoItens[0].poster[0] = 'p'; estadoItens[0].poster[1] = 0;
    depois = cat_assinatura_de(estadoItens, 4, &vazio, 1);
    confere("arte alterada no mesmo ID invalida assinatura", antes != depois);
    // #294: troca de perfil publica catalogo vazio (desc_esquecer_catalogo_perfil).
    cat_definir_tudo(NULL, 0, NULL, 0);
    confere("troca de perfil: catalogo e fileiras do perfil anterior saem",
            cat_n() == 0 && cat_n_fileiras() == 0);
    estadoItens[0].poster[0] = 0;
    cat_definir_tudo(estadoItens, 4, &vazio, 1);   // restaura o que os proximos casos usam
  }

  // Ao carregar o cache, as fileiras dinâmicas e seus itens exclusivos somem.
  {
    CatItem privado = *cat_item(0), copia;
    snprintf(privado.imdb, sizeof privado.imdb, "tt999001");
    CatFileira sense = { .chave = CAT_PREFIXO_SENSE_USR "cache" };
    CatFileira farol = { .chave = CAT_PREFIXO_FAROL "cache" };
    confere("publicou fileiras dinâmicas", cat_publicar_fileira_extra(&sense, &privado, 1) &&
            cat_publicar_fileira_extra(&farol, &privado, 1));
    confere("gravou cache com fileiras dinâmicas", cat_gravar_cache(dirPacote));
    confere("reabre sem itens exclusivos das fileiras removidas", cat_ler_cache(dirPacote) &&
            cat_n() == 4 && !cat_copiar_item(4, &copia));
    semearCatalogo("alice");
  }

  // Cache v11 da r2: quatro itens públicos e o item exclusivo de uma fileira
  // Sense ocultada antes da gravação. O payload não guarda a janela dessa
  // fileira, nem informa de onde veio o quinto item.
  {
    CatItem lote[5], copia;
    CatFileira visivel = *cat_fileira(0);
    char caminho[700];
    unsigned versaoR2 = 11;
    for (int i = 0; i < 4; i++) lote[i] = *cat_item(i);
    lote[4] = (CatItem){ .imdb = "tt9000001", .titulo = "Privado", .tipo = "movie" };
    cat_definir_tudo(lote, 5, &visivel, 1);
    confere("gravou payload compatível com cache da r2", cat_gravar_cache(dirPacote));
    snprintf(caminho, sizeof caminho, "%s/catalogo-rede.bin", dirDados);
    FILE *cache = fopen(caminho, "r+b");
    assert(cache && fseek(cache, sizeof versaoR2, SEEK_SET) == 0);
    assert(fwrite(&versaoR2, sizeof versaoR2, 1, cache) == 1 && fclose(cache) == 0);
    cat_definir_tudo(NULL, 0, NULL, 0);
    (void)cat_ler_cache(dirPacote);
    confere("cache da r2 não expõe item Sense sem origem", !cat_copiar_item(4, &copia));
    snprintf(usuarioAtual, sizeof usuarioAtual, "uuid-do-bob");
    cat_descartar_fileiras_sense();
    confere("troca de conta não recupera item Sense da r2", !cat_copiar_item(4, &copia));
    snprintf(usuarioAtual, sizeof usuarioAtual, "uuid-da-alice");

    // O cache atual pode guardar itens públicos de fileiras ocultas.
    visivel.n = 3;
    CatFileira fileiras[] = {visivel, {.chave = "addon_oculto", .ini = 3, .n = 1},
                             {.chave = CAT_PREFIXO_SENSE_USR "oculta", .ini = 4, .n = 1}};
    cat_definir_tudo(lote, 5, fileiras, 3);
    cat_republicar_fileiras(fileiras, 1);
    confere("gravou o cache com as duas fileiras ocultas", cat_gravar_cache(dirPacote));
    cat_definir_tudo(NULL, 0, NULL, 0);
    confere("cache atual mantém item público oculto e descarta item Sense oculto",
            cat_ler_cache(dirPacote) && cat_copiar_item(3, &copia) &&
            !strcmp(copia.imdb, lote[3].imdb) && !cat_copiar_item(4, &copia));
    // Uma janela também pode ter referência simultânea de outra fileira.
    CatFileira compartilhadas[] = {fileiras[0], fileiras[1],
        {.chave = CAT_PREFIXO_SENSE_USR "mista", .ini = 3, .n = 2}};
    cat_definir_tudo(lote, 5, compartilhadas, 3);
    cat_republicar_fileiras(compartilhadas, 1);
    cat_descartar_fileiras_sense();
    confere("descarte ao vivo também mantém a janela pública oculta",
            cat_copiar_item(3, &copia) && !strcmp(copia.imdb, lote[3].imdb) &&
            !cat_copiar_item(4, &copia));
    semearCatalogo("alice");
  }

  // #634: metadata language changes independently of the interface language.
  {
    CatItem item = *cat_item(0);
    snprintf(item.poster, sizeof item.poster, "https://image.tmdb.org/t/p/w342/pt.jpg");
    cat_definir_tudo(&item, 1, NULL, 0);
    confere("PT poster cache saved", cat_gravar_cache(dirPacote));
    cat_definir_tudo(NULL, 0, NULL, 0);
    confere("same metadata language reuses PT poster", cat_ler_cache(dirPacote) == 1 &&
            !strcmp(cat_item(0)->poster, item.poster));
    cat_definir_tudo(NULL, 0, NULL, 0);
    metadataLanguage = "en-US";
    confere("EN rejects cached PT poster", cat_ler_cache(dirPacote) == 0 && cat_n() == 0);
    snprintf(item.poster, sizeof item.poster, "https://image.tmdb.org/t/p/w342/en.jpg");
    cat_definir_tudo(&item, 1, NULL, 0);
    confere("EN poster cache saved", cat_gravar_cache(dirPacote));
    cat_definir_tudo(NULL, 0, NULL, 0);
    confere("EN reload uses EN poster URL", cat_ler_cache(dirPacote) == 1 &&
            !strcmp(cat_item(0)->poster, item.poster));
    metadataLanguage = "pt-BR";
    semearCatalogo("alice");
  }

  // (a2) SEM PASTA GRAVAVEL, VOLTA A SER COMO ERA.
  //
  // dados_dir() pode ser "" quando nenhum candidato aceitou escrita (src/dados.h).
  // Nesse caso perder o cache seria pior que grava-lo no pacote.
  printf("\n==> sem pasta gravavel, cai para dirArte como antes\n");
  dirDados[0] = 0;
  confere("gravou mesmo assim",           cat_gravar_cache(dirPacote));
  confere("arquivo na pasta do pacote",   existe(dirPacote, "catalogo-rede.bin"));
  confere("leitor acha no mesmo lugar",   cat_ler_cache(dirPacote) == 1);
  { char c[700];
    snprintf(c, sizeof c, "%s/catalogo-rede.bin", dirPacote);
    remove(c); }
  snprintf(dirDados, sizeof dirDados, "%s/dados", raiz);

  // Daqui para baixo o assunto e a IDENTIDADE, e nao mais o lugar: cada bloco
  // grava logo antes de ler, e a presenca do arquivo e conferida nas duas
  // pastas (cacheEmDisco). Assim estas assercoes falham por causa da regra que
  // testam, e nao de tabela por causa do defeito do bloco anterior.

  // (a3) CACHE DO LAYOUT ANTERIOR E RECUSADO. `fontes` ocupou padding: o
  // sizeof(CatItem) nao mudou, mas `imdb` deslocou 4 bytes. So a versao protege.
  printf("\n==> cache de versao antiga (layout sem `fontes`) e recusado\n");
  snprintf(usuarioAtual, sizeof usuarioAtual, "uuid-da-alice");
  perfilAtual = 1;
  {
    static const unsigned antigas[] = { 7, 5 };   // 5 era aceito so no perfil 1
    for (int v = 0; v < 2; v++) {
      char c[700]; FILE *f; unsigned ver = antigas[v];
      semearCatalogo("alice");
      confere("gravou", cat_gravar_cache(dirPacote));
      snprintf(c, sizeof c, "%s/catalogo-rede.bin", dirDados);
      f = fopen(c, "r+b");
      confere("abriu o arquivo para forjar a versao antiga", f != NULL);
      if (f) { fseek(f, 4, SEEK_SET); fwrite(&ver, 4, 1, f); fclose(f); }
      printf("  versao forjada: %u\n", ver);
      confere("leitor recusa a versao antiga", cat_ler_cache(dirPacote) == 0);
      confere("e apaga o arquivo", !cacheEmDisco(dirDados, dirPacote));
    }
  }

  // (a4) SALVAR NO SERVICO ACENDE O BIT DE ORIGEM NA HORA, EM TODAS AS COPIAS.
  printf("\n==> marcar fonte por imdb acende o bit do servico\n");
  semearCatalogo("fonte");
  confere("item nasce sem fonte", cat_item(0)->fontes == 0 && !cat_item(0)->naLista);
  confere("marcou 1 copia", cat_marcar_fonte_imdb("tt1000fonte", CAT_FONTE_TRAKT) == 1);
  confere("bit Trakt + naLista", cat_item(0)->naLista && cat_item(0)->fontes == CAT_FONTE_TRAKT);
  confere("repetir nao muda nada", cat_marcar_fonte_imdb("tt1000fonte", CAT_FONTE_TRAKT) == 0);
  confere("Simkl soma ao Trakt", cat_marcar_fonte_imdb("tt1000fonte", CAT_FONTE_SIMKL) == 1 &&
          cat_item(0)->fontes == (CAT_FONTE_TRAKT | CAT_FONTE_SIMKL));
  confere("outro titulo intacto", cat_item(1)->fontes == 0 && !cat_item(1)->naLista);
  confere("imdb desconhecido", cat_marcar_fonte_imdb("ttzzz", CAT_FONTE_TRAKT) == 0);

  // (b) CACHE DE OUTRO USUARIO E RECUSADO E APAGADO.
  printf("\n==> cache de outro usuario e recusado e apagado\n");
  snprintf(usuarioAtual, sizeof usuarioAtual, "uuid-da-alice");
  semearCatalogo("alice");
  confere("alice gravou",                   cat_gravar_cache(dirPacote));
  confere("arquivo da alice em disco",      cacheEmDisco(dirDados, dirPacote));
  snprintf(usuarioAtual, sizeof usuarioAtual, "uuid-do-bob");
  confere("bob NAO recebe o cache da alice", cat_ler_cache(dirPacote) == 0);
  confere("e o arquivo dela foi APAGADO",   !cacheEmDisco(dirDados, dirPacote));

  // (b2) TROCAR DE PERFIL NA MESMA CONTA TAMBEM CONTA.
  //
  // Este e o caso que o logout nao ve: sync_esquecer_usuario nao roda numa troca
  // de perfil, e a watchlist e o continuar assistindo sao POR PERFIL.
  printf("\n==> trocar de perfil na mesma conta tambem invalida\n");
  semearCatalogo("bob-p1");
  confere("perfil 1 gravou",                cat_gravar_cache(dirPacote));
  perfilAtual = 2;
  confere("perfil 2 NAO recebe o do 1",     cat_ler_cache(dirPacote) == 0);
  confere("arquivo apagado",               !cacheEmDisco(dirDados, dirPacote));
  perfilAtual = 1;

  // (b4) A publication can finish under Alice and reach persistence only
  // after the active owner changes. The caller must pass its captured identity.
  printf("\n==> gravacao atrasada nao assume a identidade nova\n");
  snprintf(usuarioAtual, sizeof usuarioAtual, "uuid-da-alice");
  semearCatalogo("alice-atrasada");
  snprintf(usuarioAtual, sizeof usuarioAtual, "uuid-do-bob");
  confere("gravacao rejeitada para o dono capturado",
          cat_gravar_cache_se_identidade(dirPacote, "uuid-da-alice", 1) == 0);
  confere("nenhum cache privado foi criado", !cacheEmDisco(dirDados, dirPacote));

  // (b3) O MESMO DONO CONTINUA SENDO ACEITO — a regra nao pode virar "nunca ha
  // cache", que passaria em (b) e desligaria a funcionalidade inteira.
  printf("\n==> o proprio dono continua aproveitando o cache\n");
  semearCatalogo("bob-de-novo");
  confere("gravou",                         cat_gravar_cache(dirPacote));
  confere("e releu",                        cat_ler_cache(dirPacote) == 1);
  confere("arquivo continua em disco",      cacheEmDisco(dirDados, dirPacote));

  // Old caches lack metadata language and must be rejected for every profile.
  printf("\n==> old caches without metadata language are rejected\n");
  { char c[700]; FILE *f; unsigned v5 = 5;
    snprintf(c, sizeof c, "%s/catalogo-rede.bin", dirDados);
    perfilAtual = 2;
    semearCatalogo("p2-com-trakt-do-1");
    confere("perfil 2 gravou",                cat_gravar_cache(dirPacote));
    f = fopen(c, "r+b"); assert(f);
    fseek(f, (long)sizeof(unsigned), SEEK_SET); fwrite(&v5, sizeof v5, 1, f); fclose(f);
    confere("v5 do perfil 2 e recusado",      cat_ler_cache(dirPacote) == 0);
    confere("e apagado",                     !cacheEmDisco(dirDados, dirPacote));
    perfilAtual = 1;
    semearCatalogo("p1");
    confere("perfil 1 gravou",                cat_gravar_cache(dirPacote));
    f = fopen(c, "r+b"); assert(f);
    fseek(f, (long)sizeof(unsigned), SEEK_SET); fwrite(&v5, sizeof v5, 1, f); fclose(f);
    confere("old cache for profile 1 is rejected", cat_ler_cache(dirPacote) == 0); }

  // #433: mudanca no CatItem invalida o cache, mesmo com versao igual.
  { char c[700]; FILE *f; unsigned antigo = (unsigned)sizeof(CatItem) - 1024u;
    snprintf(c, sizeof c, "%s/catalogo-rede.bin", dirDados);
    confere("gravou antes da mudanca de tamanho", cat_gravar_cache(dirPacote));
    f = fopen(c, "r+b"); assert(f);
    fseek(f, 2L * (long)sizeof(unsigned), SEEK_SET);
    fwrite(&antigo, sizeof antigo, 1, f); fclose(f);
    confere("CatItem antigo e recusado", cat_ler_cache(dirPacote) == 0);
    confere("cache antigo foi apagado", !cacheEmDisco(dirDados, dirPacote));
    confere("novo formato gravado de novo", cat_gravar_cache(dirPacote)); }

  // A cauda manual aberta com o catálogo no teto é transitória: o cache grava
  // o retrato de rede em CAT_MAX e continua legível, em vez de rejeitar tudo.
  printf("\n==> cauda manual no teto nao invalida o cache da rede\n");
  {
    CatItem *lote = calloc((size_t)CAT_MAX, sizeof *lote);
    CatItem manual = {0};
    assert(lote);
    for (int i = 0; i < CAT_MAX; i++) {
      snprintf(lote[i].imdb, sizeof lote[i].imdb, "tt8%05d", i);
      snprintf(lote[i].titulo, sizeof lote[i].titulo, "Rede %d", i);
      snprintf(lote[i].tipo, sizeof lote[i].tipo, "movie");
    }
    cat_definir_tudo(lote, CAT_MAX, NULL, 0);
    free(lote);
    snprintf(manual.imdb, sizeof manual.imdb, "ttmanual");
    snprintf(manual.titulo, sizeof manual.titulo, "Manual");
    snprintf(manual.tipo, sizeof manual.tipo, "movie");
    confere("abertura manual entra sem expulsar", cat_acrescentar(&manual) == CAT_MAX && cat_n() == CAT_MAX + 1);
    confere("cache no teto gravou", cat_gravar_cache(dirPacote));
    cat_definir_tudo(NULL, 0, NULL, 0);
    confere("cache continua legivel", cat_ler_cache(dirPacote) == 1);
    confere("releitura tem so o catalogo de rede", cat_n() == CAT_MAX &&
            cat_item(CAT_MAX - 1) && !strcmp(cat_item(CAT_MAX - 1)->imdb, "tt801999") &&
            cat_indice_por_imdb("ttmanual") < 0);
    // A folga inteira é finita e explícita: depois dela a abertura é recusada,
    // sem expulsar nem reetiquetar qualquer título já referenciado.
    for (int i = 0; i < CAT_FOLGA_MANUAL; i++) {
      CatItem x = {0};
      snprintf(x.imdb, sizeof x.imdb, "ttm%05d", i);
      snprintf(x.titulo, sizeof x.titulo, "Manual %d", i);
      snprintf(x.tipo, sizeof x.tipo, "movie");
      int idx = cat_acrescentar(&x);
      assert(idx == CAT_MAX + i);
    }
    { CatItem x = {0};
      snprintf(x.imdb, sizeof x.imdb, "ttmfora");
      snprintf(x.titulo, sizeof x.titulo, "Manual fora");
      snprintf(x.tipo, sizeof x.tipo, "movie");
      confere("cauda cheia recusa sem expulsar", cat_acrescentar(&x) < 0 && cat_n() == CAT_CAP_MAX); }
    int intactos = 1;
    for (int i = 0; i < CAT_MAX; i++) {
      char esperado[32];
      const CatItem *ci;
      snprintf(esperado, sizeof esperado, "tt8%05d", i);
      ci = cat_item(i);
      if (!ci || strcmp(ci->imdb, esperado)) intactos = 0;
    }
    confere("originais continuam acessiveis com a cauda cheia", intactos);
    confere("manuais da cauda preservam identidade", cat_indice_por_imdb("ttm00000") == CAT_MAX &&
            cat_indice_por_imdb("ttm00063") == CAT_CAP_MAX - 1 &&
            cat_indice_por_imdb("ttmfora") < 0);
  }

#ifndef NV_CACHE_SEM_APAGAR
  // cat_apagar_cache: a metade do logout que mora aqui. Compile com
  // -DNV_CACHE_SEM_APAGAR para rodar este teste contra a versao ANTERIOR ao
  // conserto, onde a funcao ainda nao existia.
  printf("\n==> cat_apagar_cache tira o arquivo do disco\n");
  confere("apagou",                         cat_apagar_cache());
  confere("nao ha mais arquivo",           !cacheEmDisco(dirDados, dirPacote));
  confere("apagar de novo diz que nao havia", cat_apagar_cache() == 0);
#endif

  printf("\n%s\n", falhas ? "catcache: TEM FALHA" : "catcache: tudo ok");
  return falhas ? 1 : 0;
}
