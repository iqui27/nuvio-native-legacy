// A ordem do audio automatico (audioescolha.h, dono 15/10/2026): escolhida a
// mao nesta reproducao > idioma preferido > segundo idioma > original > nada;
// em cada idioma, a que nao e DTS/TrueHD antes; o que o alvo nao toca, nunca.
//
//   bash tests/audioescolha.sh
#include "audioescolha.h"
// weak_import nao resolve no ld64 do host: forte de ensaio com o padrao
// anterior a feature (tudo permitido), que e o que estas provas assumem.
int ajustes_bitstream_codec(int codec) { (void)codec; return 1; }
#include "linguas.h"
#include <stdio.h>
#include <string.h>

static int falhas;
static void ok(int c, const char *o) { printf("%s %s\n", c ? "ok  " : "FAIL", o); if (!c) falhas++; }

#define A(i, cod, rot, ch, d, p) { i, cod, rot, ch, d, p, -1 }
int main(void) {
  // Ingles DTS-HD, Ingles AC3, Sueco TrueHD, Japones AAC (original), sem etiqueta.
  AudioCand f[] = {
    A("en", "A_DTS", "English · DTS-HD MA 7.1", 8, 1, 1),
    A("en", "A_AC3", "English · AC-3 5.1", 6, 0, 1),
    A("sv", "A_TRUEHD", "Svenska · TrueHD 7.1", 8, 1, 1),
    A("ja", "A_AAC", "Japanese · AAC 2.0", 2, 0, 1),
    A("", "A_EAC3", "Audio 5", 6, 0, 1),
  };
  int n = sizeof f / sizeof *f, o;
  AudioLembrada m;

  ok(audioesc_escolher_com(f, n, NULL, "en", "", "", &o) == 1 && o == AUDIOESC_PREF1,
     "preferred English: the AC-3 one, not the DTS one");
  ok(audioesc_escolher_com(f, n, NULL, "sv", "en", "", &o) == 2 && o == AUDIOESC_PREF1,
     "preferred Swedish exists only in TrueHD: TrueHD (it converts)");
  f[2].pode = 0;
  ok(audioesc_escolher_com(f, n, NULL, "sv", "en", "", &o) == 1 && o == AUDIOESC_PREF2,
     "Swedish TrueHD the target cannot play: the second language, English AC-3");
  f[2].pode = 1;
  ok(audioesc_escolher_com(f, n, NULL, "de", "fr", "ja", &o) == 3 && o == AUDIOESC_ORIGINAL,
     "neither preferred language in the file: the original (Japanese)");
  ok(audioesc_escolher_com(f, n, NULL, "de", "", "", &o) == -1 && o == AUDIOESC_NADA,
     "nothing matches: -1, the file's choice stays");
  ok(audioesc_escolher_com(f, n, NULL, "", "", "", &o) == -1, "no preference at all: -1");
  ok(audioesc_escolher_com(f, n, NULL, "~", "", "", &o) == -1, "a sentinel never matches a track");

  // Picked by hand: wins over every preference, matched by language+codec+channels.
  memset(&m, 0, sizeof m);
  snprintf(m.idioma, sizeof m.idioma, "en"); snprintf(m.codec, sizeof m.codec, "dts");
  snprintf(m.rotulo, sizeof m.rotulo, "English · DTS-HD MA 7.1 → Dolby Digital 5.1"); m.canais = 8;
  ok(audioesc_escolher_com(f, n, &m, "ja", "", "", &o) == 0 && o == AUDIOESC_LEMBRADA,
     "picked English DTS by hand earlier: English DTS again (label with the arrow still matches)");
  snprintf(m.idioma, sizeof m.idioma, "eng"); snprintf(m.codec, sizeof m.codec, "A_AC3");
  snprintf(m.rotulo, sizeof m.rotulo, "Inglês"); m.canais = 6;
  ok(audioesc_escolher_com(f, n, &m, "ja", "", "", &o) == 1, "another source, eng AC-3 picked: en AC-3 here");
  snprintf(m.idioma, sizeof m.idioma, "fr"); snprintf(m.codec, sizeof m.codec, "A_AC3");
  ok(audioesc_escolher_com(f, n, &m, "ja", "", "", &o) == 3 && o == AUDIOESC_PREF1,
     "picked French earlier, no French here: the preferences decide (Japanese)");
  memset(&m, 0, sizeof m);
  snprintf(m.rotulo, sizeof m.rotulo, "Audio 5");
  ok(audioesc_escolher_com(f, n, &m, "en", "", "", &o) == 4, "unlabelled track picked by hand: same label again");

  // THE SAME RELEASE (bingeGroup): the exact track by number, even when two
  // tracks look alike. Two Japanese AAC 2.0 (main and commentary); the second
  // was picked by hand.
  { AudioCand g[] = {
      A("en", "A_AAC", "English · AAC 2.0", 2, 0, 1),
      A("ja", "A_AAC", "Japanese · AAC 2.0", 2, 0, 1),
      A("ja", "A_AAC", "Japanese · AAC 2.0", 2, 0, 1),
    };
    int k;
    for (k = 0; k < 3; k++) g[k].numero = k + 1;
    memset(&m, 0, sizeof m);
    snprintf(m.idioma, sizeof m.idioma, "ja"); snprintf(m.codec, sizeof m.codec, "A_AAC");
    snprintf(m.rotulo, sizeof m.rotulo, "Japanese · AAC 2.0"); m.canais = 2; m.numero = 3;
    snprintf(m.binge, sizeof m.binge, "aio|SubsPlease|1080p");
    ok(audioesc_escolher_binge(g, 3, &m, "aio|SubsPlease|1080p", "en", "", "", &o) == 2 && o == AUDIOESC_LEMBRADA,
       "same bingeGroup: the exact track picked by hand (the second Japanese)");
    ok(audioesc_escolher_binge(g, 3, &m, "aio|Erai|1080p", "en", "", "", &o) == 1 && o == AUDIOESC_LEMBRADA,
       "another bingeGroup: track numbers mean nothing, the first Japanese");
    ok(audioesc_escolher_com(g, 3, &m, "en", "", "", &o) == 1, "no bingeGroup known: the first Japanese");
    g[2].idioma = "en";
    ok(audioesc_escolher_binge(g, 3, &m, "aio|SubsPlease|1080p", "en", "", "", &o) == 1 && o == AUDIOESC_LEMBRADA,
       "same bingeGroup but track 3 is now English: never the wrong language, the Japanese one");
    g[2].idioma = "ja"; g[2].pode = 0;
    ok(audioesc_escolher_binge(g, 3, &m, "aio|SubsPlease|1080p", "en", "", "", &o) == 1,
       "exact track the target cannot play: the playable Japanese");
    g[2].pode = 1; m.binge[0] = 0;
    ok(audioesc_escolher_binge(g, 3, &m, "", "en", "", "", &o) == 1,
       "remembered without bingeGroup, source without one: no exact track, the first Japanese");
  }

  // The reported SDR layout: Polish AC3 5.1, Polish AC3 stereo, English AC3.
  // A shared group must not make a changed ordinal override channel identity.
  { AudioCand p[] = {
      {"pl", "AC3", "Polish AC3 5.1", 6, 0, 1, 0},
      {"pl", "A_AC3", "Polish AC3 2.0", 2, 0, 1, 1},
      {"en", "AC3", "English AC3 5.1", 6, 0, 1, 2},
    };
    memset(&m, 0, sizeof m);
    snprintf(m.idioma, sizeof m.idioma, "pl");
    snprintf(m.codec, sizeof m.codec, "AC3");
    snprintf(m.rotulo, sizeof m.rotulo, "Polish AC3 2.0");
    snprintf(m.binge, sizeof m.binge, "same-release");
    m.canais = 2; m.numero = 1;
    ok(audioesc_escolher_binge(p, 3, &m, "same-release", "en", "", "", &o) == 1,
       "next SDR episode retains the manually chosen Polish stereo track");
    m.numero = 0;
    ok(audioesc_escolher_binge(p, 3, &m, "same-release", "en", "", "", &o) == 1,
       "changed ordinal cannot replace remembered stereo with Polish 5.1");
    ok(audioesc_escolher_com(p, 3, &m, "en", "", "", &o) == 1,
       "no source group: codec and channels still identify Polish stereo");
    p[0].canais = 2; p[0].codec = "AAC";
    ok(audioesc_escolher_binge(p, 3, &m, "same-release", "en", "", "", &o) == 1,
       "changed ordinal with wrong codec falls back to the remembered AC3");
    p[0].codec = ""; p[0].canais = 0;
    ok(audioesc_escolher_binge(p, 3, &m, "same-release", "en", "", "", &o) == 0,
       "missing TV metadata does not invalidate an otherwise exact track");
  }

  // A faixa trocou de posição, mas o grupo, o idioma, o codec e os canais
  // permaneceram iguais. O número agora aponta para outro conteúdo.
  { AudioCand p[] = {
      {"por", "A_AC3", "Comentario do diretor", 2, 0, 1, 2},
      {"por", "AC3", "Principal", 2, 0, 1, 3},
      {"por", "AC3", "Principal", 2, 0, 1, 4},
    };
    AudioLembrada a = { "por", "A_AC3", "Principal", 2, 2, "mesma" };
    ok(audioesc_escolher_binge(p, 2, &a, "mesma", "en", "", "", &o) == 1 && o == AUDIOESC_LEMBRADA,
       "a principal mudou de lugar e a posicao anterior virou comentario");
    AudioLembrada b = { "por", "AC3", "Comentario do diretor", 2, 3, "mesma" };
    ok(audioesc_escolher_binge(p, 2, &b, "mesma", "pt", "", "", &o) == 0 && o == AUDIOESC_LEMBRADA,
       "o comentario escolhido de proposito tambem segue o rotulo");
    ok(audioesc_escolher_binge(p, 3, &a, "mesma", "en", "", "", &o) == 0,
       "dois destinos indistinguiveis nao autorizam substituir o numero");
    p[1].pode = 0;
    ok(audioesc_escolher_binge(p, 2, &a, "mesma", "en", "", "", &o) == 0,
       "faixa com nome igual mas indisponivel nao substitui a faixa atual");
    p[1].pode = 1; p[1].canais = 6;
    ok(audioesc_escolher_binge(p, 2, &a, "mesma", "en", "", "", &o) == 0,
       "nome sozinho nao comprova que a faixa tem os canais escolhidos");
    p[1].canais = 2; p[1].codec = "AAC";
    ok(audioesc_escolher_binge(p, 2, &a, "mesma", "en", "", "", &o) == 0,
       "outra codificacao nao comprova a troca de ordem");
    p[1].codec = "AC3"; p[1].idioma = "spa";
    ok(audioesc_escolher_binge(p, 2, &a, "mesma", "en", "", "", &o) == 0,
       "rotulo igual em outra lingua nao compete");
    p[1].idioma = "por"; p[0].rotulo = "";
    ok(audioesc_escolher_binge(p, 2, &a, "mesma", "en", "", "", &o) == 0,
       "a ausencia do rotulo do numero original nao prova conflito");
    p[0].rotulo = "Outra"; p[0].canais = 0;
    ok(audioesc_escolher_binge(p, 2, &a, "mesma", "en", "", "", &o) == 0,
       "sem canais conhecidos permanece o numero escolhido");
    p[0].canais = 2;
    memset(a.rotulo, 'x', sizeof a.rotulo - 1);
    a.rotulo[sizeof a.rotulo - 1] = 0;
    p[1].rotulo = "xxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxx outra edicao";
    ok(audioesc_escolher_binge(p, 2, &a, "mesma", "en", "", "", &o) == 0,
       "prefixo truncado da memoria nao muda um numero valido");
  }

  // Sem memória, uma faixa de comentários não ganha só pela ordem.
  { AudioCand a[] = {
      A("por", "A_AC3", "Português · Comentario do diretor · AC3 2.0", 2, 0, 1),
      A("eng", "A_AC3", "Original", 6, 0, 1),
      A("por", "A_AC3", "Principal 5.1", 6, 0, 1),
      A("por", "A_AC3", "Principal 2.0", 2, 0, 1),
    };
    ok(audioesc_escolher_com(a, 4, NULL, "pt", "en", "", &o) == 2 && o == AUDIOESC_PREF1,
       "sem lembrança, a primeira principal elegível do idioma");
    a[2].pode = 0;
    ok(audioesc_escolher_com(a, 4, NULL, "fr", "pt", "", &o) == 3 && o == AUDIOESC_PREF2,
       "mesmo codec e canais, o comentário perde no segundo idioma");
    ok(audioesc_escolher_com(a, 3, NULL, "pt", "en", "", &o) == 0,
       "a única opção tocável no idioma ainda vale");
    a[2].pode = 1;
    a[0].rotulo = "PT [COMENTÁRIOS]";
    ok(audioesc_escolher_com(a, 4, NULL, "", "", "pt", &o) == 2 && o == AUDIOESC_ORIGINAL,
       "comentários com acento e em caixa alta no idioma original");
    a[0].rotulo = "Português (Commentary)";
    ok(audioesc_escolher_com(a, 4, NULL, "pt", "", "", &o) == 2, "comentário em inglês no rótulo");
    AudioLembrada manual = { "por", "A_AC3", "Português (Commentary)", 2, -1, "" };
    ok(audioesc_escolher_com(a, 4, &manual, "pt", "", "", &o) == 0 && o == AUDIOESC_LEMBRADA,
       "o comentário escolhido à mão continua valendo");
    a[0].idioma = "pt-BR";
    ok(audioesc_escolher_com(a, 4, NULL, "pt-BR", "", "", &o) == 0,
       "etiqueta regional exata acima do desempate");
    a[2].idioma = "pt-BR";
    ok(audioesc_escolher_com(a, 4, NULL, "pt-BR", "", "", &o) == 2,
       "empate regional exato exclui o comentário da primeira posição");
    a[2].dts = a[3].dts = 1;
    ok(audioesc_escolher_com(a, 4, NULL, "pt", "", "", &o) == 0,
       "não força conversão para evitar o comentário");
    a[0].dts = 1;
    ok(audioesc_escolher_com(a, 4, NULL, "pt", "", "", &o) == 2, "também desempata entre DTS");
    const char *neutros[] = { NULL, "", "Audiodescrição", "Director's cut", "Sem comentários",
                              "No commentary", "Non-Commentary", "CommentaryFree", "Principal 2.0" };
    for (size_t i = 0; i < sizeof neutros / sizeof *neutros; ++i) {
      a[0].rotulo = neutros[i];
      ok(audioesc_escolher_com(a, 4, NULL, "pt", "", "", &o) == 0,
         "sem prova de comentário, ordem preservada inclusive em estéreo");
    }
  }

  // Detector.
  ok(audioesc_dts_truehd("A_DTS/LOSSLESS", "") && audioesc_dts_truehd("truehd", "") &&
     audioesc_dts_truehd("A_MLP", "") && audioesc_dts_truehd("", "Inglês · DTS 5.1") &&
     audioesc_dts_truehd("audio/vnd.dts.hd", "") && !audioesc_dts_truehd("A_EAC3", "English · E-AC-3 5.1"),
     "DTS/TrueHD detector");

  // Memory follows the title: a show is one title, so every episode keeps it.
  audioesc_titulo("tt1");
  audioesc_lembrar("en", "A_AC3", "English", 6);
  ok(audioesc_tem_lembrada(), "remembered on this title");
  audioesc_titulo("tt1");
  ok(audioesc_tem_lembrada(), "same title again (source switch, reopen, next episode): still remembered");
  audioesc_titulo("tt2");
  ok(!audioesc_tem_lembrada(), "another title: forgotten");

  // Second language from the account and Settings, same rule as the second subtitle.
  ling_conta_audio("en"); ling_conta_audio2("sv");
  ok(!strcmp(ling_audio2(), "sv"), "second audio language from the account");
  ling_local_audio("de");
  ok(!strcmp(ling_audio2(), ""), "first one chosen on this TV: the account's second does not apply");
  ling_local_audio2("fi");
  ok(!strcmp(ling_audio2(), "fi"), "second chosen on this TV");
  ling_conta_audio2("ORIGINAL");
  ling_local_audio2("");
  ling_local_audio("");
  ok(!strcmp(ling_audio2(), ""), "account sentinel ORIGINAL: no second language");
  { AudioCand es[] = {
      {"es-ES", "eac3", "Castellano 5.1", 6, 0, 1, 0},
      {"es-419", "eac3", "Latino 5.1", 6, 0, 1, 1},
    };
    ok(audioesc_escolher_com(es, 2, NULL, "es-419", NULL, NULL, &o) == 1,
       "#777 es-419 preference picks Latin American track");
    ok(audioesc_escolher_com(es, 2, NULL, "es-es", NULL, NULL, &o) == 0,
       "#777 es-ES preference picks Castilian track");
  }
  printf(falhas ? "audioescolha: %d FAIL(S)\n" : "audioescolha: ok\n", falhas);
  // Converter rows carry the full file title (112 bytes); memory keeps 48.
  { AudioCand g[] = {
      A("en", "flac", "Main \xc2\xb7 FLAC 2.0", 2, 0, 1),
      A("en", "flac", "Commentary by director David Fincher and actors Brad Pitt \xc2\xb7 FLAC 2.0", 2, 0, 1),
    };
    memset(&m, 0, sizeof m); m.numero = -1;
    snprintf(m.idioma, sizeof m.idioma, "en"); snprintf(m.codec, sizeof m.codec, "flac"); m.canais = 2;
    // Simula os arquivos que guardavam somente os primeiros 47 bytes.
    memcpy(m.rotulo, g[1].rotulo, 47);
    ok(audioesc_escolher_com(g, 2, &m, "en", "", "", &o) == 1 && o == AUDIOESC_LEMBRADA,
       "long remembered title (cut to 48 bytes) still finds its own track"); }
  return falhas != 0;
}
