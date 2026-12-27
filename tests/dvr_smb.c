#include "dvr.h"
#include "dados.h"
#include "proxyts.h"
#include "usbsonda.h"

#include <arpa/inet.h>
#include <assert.h>
#include <netinet/in.h>
#include <pthread.h>
#include <signal.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <unistd.h>

const char *i18n(const char *s) { return s; }

static int gSmbAtivo = 1;
int ajustes_dvr_smb_ativo(void) { return gSmbAtivo; }

static time_t gAgora = 1700000000;
static time_t testeAgora(void) { return gAgora; }

// --- Real local loopback SMB2 Negotiate test server ---
typedef struct {
  int listenFd;
  int port;
  int modo; // 0 = valid SMB2 negotiate, 1 = bogus HTTP banner
  volatile int parar;
} LoopbackSmbSrv;

static void *smbSrvFio(void *u) {
  LoopbackSmbSrv *s = (LoopbackSmbSrv *)u;
  while (!s->parar) {
    struct sockaddr_in ca;
    socklen_t cl = sizeof ca;
    int c = accept(s->listenFd, (struct sockaddr *)&ca, &cl);
    if (c < 0) break;
    uint8_t req[256];
    ssize_t nr = recv(c, req, sizeof req, 0);
    if (nr > 0) {
      if (s->modo == 0) {
        uint8_t rsp[72];
        memset(rsp, 0, sizeof rsp);
        rsp[3] = 68; // NetBIOS length
        rsp[4] = 0xFE; rsp[5] = 'S'; rsp[6] = 'M'; rsp[7] = 'B';
        rsp[8] = 0x40;
        rsp[68] = 0x41; rsp[69] = 0x00;
        rsp[70] = 0x02; rsp[71] = 0x02;
        (void)send(c, rsp, sizeof rsp, 0);
      } else {
        const char *bad = "HTTP/1.1 200 OK\r\n\r\n";
        (void)send(c, bad, strlen(bad), 0);
      }
    }
    close(c);
  }
  return NULL;
}

// --- Real local loopback HTTP MPEG-TS live stream server ---
typedef struct {
  int listenFd;
  int port;
  volatile int parar;
} LoopbackTsSrv;

static void *tsSrvFio(void *u) {
  LoopbackTsSrv *s = (LoopbackTsSrv *)u;
  uint8_t pkt[188];
  memset(pkt, 0xAA, sizeof pkt);
  pkt[0] = 0x47; pkt[1] = 0x40; pkt[2] = 0x00; pkt[3] = 0x10;
  while (!s->parar) {
    struct sockaddr_in ca;
    socklen_t cl = sizeof ca;
    int c = accept(s->listenFd, (struct sockaddr *)&ca, &cl);
    if (c < 0) break;
    char req[1024];
    (void)recv(c, req, sizeof req, 0);
    const char *hdr = "HTTP/1.1 200 OK\r\nContent-Type: video/mp2t\r\nConnection: close\r\n\r\n";
    if (send(c, hdr, strlen(hdr), 0) > 0) {
      for (int i = 0; i < 64 && !s->parar; i++) {
        if (send(c, pkt, sizeof pkt, 0) <= 0) break;
        usleep(10000);
      }
    }
    close(c);
  }
  return NULL;
}

static int abrirLoopbackSrv(int *portOut) {
  struct sockaddr_in a;
  socklen_t al = sizeof a;
  int fd = socket(AF_INET, SOCK_STREAM, 0);
  int opt = 1;
  assert(fd >= 0);
  setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof opt);
  memset(&a, 0, sizeof a);
  a.sin_family = AF_INET;
  a.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
  a.sin_port = 0;
  assert(bind(fd, (struct sockaddr *)&a, sizeof a) == 0);
  assert(listen(fd, 8) == 0);
  assert(getsockname(fd, (struct sockaddr *)&a, &al) == 0);
  *portOut = (int)ntohs(a.sin_port);
  return fd;
}

static int tsTestPort;
static int resolverTeste(const char *canalId, char *url, size_t nurl) {
  if (!strcmp(canalId, "ch_esp")) {
    snprintf(url, nurl, "http://127.0.0.1:%d/live/esp.ts", tsTestPort);
    return 1;
  }
  return 0;
}

static int existeArq(const char *p) {
  struct stat st;
  return p && p[0] && stat(p, &st) == 0;
}

int main(void) {
  signal(SIGPIPE, SIG_IGN);
  char tmpTemplate[] = "/tmp/nuvio-dvr-test-XXXXXX";
  char *tmp = mkdtemp(tmpTemplate);
  char dadosDir[512], dvrDir[512], smbDir[512], smbFile[600], mountsFile[512];
  char motivo[256], msg[256], host[160], share[128], user[96];
  int temPass = 0;

  assert(tmp != NULL);
  snprintf(dadosDir, sizeof dadosDir, "%s/dados", tmp);
  snprintf(dvrDir, sizeof dvrDir, "%s/dvr", tmp);
  snprintf(smbDir, sizeof smbDir, "%s/smb_share", tmp);
  snprintf(mountsFile, sizeof mountsFile, "%s/mounts", tmp);
  mkdir(dadosDir, 0755);
  mkdir(dvrDir, 0755);
  mkdir(smbDir, 0755);
  setenv("NUVIO_DADOS", dadosDir, 1);

  dvr_reiniciar_estado();
  dvr_definir_pasta(dvrDir);
  dvr_definir_agora(testeAgora);

  // 1. dvr_suportado on Desktop Linux returns 1
  assert(dvr_suportado(motivo, sizeof motivo) == 1);
  assert(motivo[0] == 0);
  puts("ok   dvr_suportado() enabled on desktop/Android build");

  // 2. USB missing / read-only diagnostics (non-crashing)
  {
    FILE *mf = fopen(mountsFile, "w");
    assert(mf != NULL);
    fprintf(mf, "/dev/sda1 %s/ro_usb vfat ro,relatime 0 0\n", tmp);
    fprintf(mf, "/dev/sdb1 %s exfat rw,relatime 0 0\n", dvrDir);
    fclose(mf);
    char roPath[512], uMot[128];
    int livre = -9;
    snprintf(roPath, sizeof roPath, "%s/ro_usb", tmp);
    assert(usbsonda_estado_timeshift(mountsFile, roPath, uMot, sizeof uMot, &livre) == USB_TS_SOMENTE_LEITURA);
    assert(usbsonda_estado_timeshift(mountsFile, "/caminho/inexistente/usb", uMot, sizeof uMot, &livre) == USB_TS_SEM_DISCO);
    assert(usbsonda_estado_timeshift(mountsFile, NULL, uMot, sizeof uMot, &livre) == USB_TS_SEM_DISCO);
    assert(usbsonda_estado_timeshift(NULL, "", NULL, 0, NULL) == USB_TS_SEM_DISCO);
    puts("ok   USB missing / read-only diagnostics work without crashing");
  }

  // 3. SMB2 TCP test + encrypted credential persistence + tamper rejection
  {
    LoopbackSmbSrv srv = { 0, 0, 0, 0 };
    pthread_t th;
    char hostPort[64];
    srv.listenFd = abrirLoopbackSrv(&srv.port);
    pthread_create(&th, NULL, smbSrvFio, &srv);

    snprintf(hostPort, sizeof hostPort, "127.0.0.1:%d", srv.port);
    {
      char collision[720];
      snprintf(collision, sizeof collision, "%s/dvr-smb.txt.tmp.%ld", dadosDir, (long)getpid());
      assert(mkdir(collision, 0700) == 0);
      assert(dvr_smb_configurar(hostPort, "Recordings", "henrique", "S3nha!Secreta#42") == 0);
      assert(dvr_smb_info(host, sizeof host, share, sizeof share, user, sizeof user, &temPass) == 0);
      assert(rmdir(collision) == 0);
    }
    assert(dvr_smb_configurar(hostPort, "Recordings", "henrique", "S3nha!Secreta#42") == 1);
    {
      char collision[720];
      snprintf(collision, sizeof collision, "%s/dvr-smb.txt.tmp.%ld", dadosDir, (long)getpid());
      assert(mkdir(collision, 0700) == 0);
      assert(dvr_smb_definir_campo(0, "127.0.0.2") == 0);
      assert(dvr_smb_info(host, sizeof host, share, sizeof share, user, sizeof user, &temPass) == 1);
      assert(strcmp(host, hostPort) == 0);
      assert(rmdir(collision) == 0);
    }

    // Check raw file is obfuscated/encrypted, never plaintext password
    snprintf(smbFile, sizeof smbFile, "%s/dvr-smb.txt", dadosDir);
    {
      char keyFile[640];
      struct stat stKey;
      snprintf(keyFile, sizeof keyFile, "%s/dvr-smb.key", dadosDir);
      assert(stat(keyFile, &stKey) == 0);
      assert((stKey.st_mode & 0777) == 0600);
    }
    FILE *sf = fopen(smbFile, "r");
    assert(sf != NULL);
    char raw[1024];
    size_t nr = fread(raw, 1, sizeof raw - 1, sf);
    fclose(sf);
    raw[nr] = 0;
    assert(strstr(raw, "nvsmb1:") != NULL);
    assert(strstr(raw, "S3nha!Secreta#42") == NULL);

    // Reload from disk after restart simulation
    dvr_reiniciar_estado();
    dvr_definir_pasta(dvrDir);
    dvr_definir_agora(testeAgora);
    assert(dvr_smb_info(host, sizeof host, share, sizeof share, user, sizeof user, &temPass) == 1);
    assert(!strcmp(host, hostPort) && !strcmp(share, "Recordings") && !strcmp(user, "henrique") && temPass == 1);

    // Valid SMB2 Negotiate
    assert(dvr_smb_testar(msg, sizeof msg) == 1);
    srv.modo = 1;
    assert(dvr_smb_testar(msg, sizeof msg) == 0);

    // Tamper check invalidates credential blob cleanly
    sf = fopen(smbFile, "w");
    assert(sf != NULL);
    char *mpos = strrchr(raw, ':');
    assert(mpos != NULL && mpos[1] != 0);
    mpos[1] = (mpos[1] == 'a') ? 'b' : 'a';
    fputs(raw, sf);
    fclose(sf);
    dvr_reiniciar_estado();
    assert(dvr_smb_info(host, sizeof host, share, sizeof share, user, sizeof user, &temPass) == 0);

    srv.parar = 1;
    shutdown(srv.listenFd, SHUT_RDWR);
    close(srv.listenFd);
    pthread_join(th, NULL);
    puts("ok   SMB2 LAN TCP probe + encrypted credential store + MAC check");
  }

  // 4. Full scheduled DVR capture via proxyts + SMB mirror + keep_last_n retention + synchronized delete
  {
    LoopbackTsSrv ts = { 0, 0, 0 };
    pthread_t th;
    ts.listenFd = abrirLoopbackSrv(&tsTestPort);
    pthread_create(&th, NULL, tsSrvFio, &ts);

    dvr_reiniciar_estado();
    dvr_definir_pasta(dvrDir);
    dvr_definir_agora(testeAgora);
    dvr_definir_resolvedor(resolverTeste);
    gSmbAtivo = 1;

    // Configure local SMB share folder using "local" host -> /tmp/.../smb_share
    assert(dvr_smb_configurar("local", smbDir + 1, "u", "p") == 1);
    assert(dvr_smb_testar(msg, sizeof msg) == 1);

    // Schedule 3 captures (manterN = 2) + 1 cancelled capture
    time_t t1 = 1700001000, t2 = 1700002000, t3 = 1700003000, tCancel = 1700004000;
    assert(dvr_agendar("ch_esp", "ESPN", "Jogo 1", t1, t1 + 10, 2) == 1);
    assert(dvr_agendar("ch_esp", "ESPN", "Jogo 2", t2, t2 + 10, 2) == 1);
    assert(dvr_agendar("ch_esp", "ESPN", "Jogo 3", t3, t3 + 10, 2) == 1);
    assert(dvr_agendar("ch_esp", "ESPN", "Cancelado", tCancel, tCancel + 10, 2) == 1);
    assert(dvr_agendado("ch_esp", t1) == 1);
    assert(dvr_agendado("ch_esp", tCancel) == 1);
    assert(dvr_cancelar("ch_esp", tCancel) == 1);
    assert(dvr_agendado("ch_esp", tCancel) == 0);

    // Rebooking a cancelled slot must reuse that row: a duplicate pending row
    // used to make dvr_passo attach the capture/error to the cancelled row.
    time_t tRebook = 1700000000;
    assert(dvr_agendar("ch_sem", "Sem sinal", "Reagendado", tRebook, tRebook + 10, 2) == 1);
    assert(dvr_cancelar("ch_sem", tRebook) == 1);
    assert(dvr_agendar("ch_sem", "Sem sinal", "Reagendado", tRebook, tRebook + 10, 2) == 1);
    gAgora = tRebook;
    dvr_passo();
    {
        DvrAgendamento ags[8];
        int na = dvr_listar_agendados(ags, 8), rebookRows = 0;
        for (int i = 0; i < na; i++)
            if (!strcmp(ags[i].canalId, "ch_sem") && ags[i].ini == tRebook) {
                rebookRows++;
                assert(ags[i].estado == DVR_AG_ERRO);
            }
        assert(rebookRows == 1);
    }

    // Run capture #1
    gAgora = t1;
    dvr_passo();
    usleep(250000);
    gAgora = t1 + 11;
    dvr_passo();
    dvr_passo(); // mirror to SMB

    // Run capture #2
    gAgora = t2;
    dvr_passo();
    usleep(250000);
    gAgora = t2 + 11;
    dvr_passo();
    dvr_passo();

    DvrGravacao gravs[8];
    int ng = 0;
    // The upload runs in its own thread, one recording at a time: wait for both.
    for (int i = 0; i < 300; i++) {
        ng = dvr_listar_gravacoes(gravs, 8);
        if (ng == 2 && gravs[0].smbEstado == DVR_SMB_ENVIADO && gravs[1].smbEstado == DVR_SMB_ENVIADO) break;
        dvr_passo(); usleep(10000);
    }
    assert(ng == 2);
    assert(gravs[0].bytes >= 188 && gravs[1].bytes >= 188);
    assert(gravs[0].smbEstado == DVR_SMB_ENVIADO && existeArq(gravs[0].caminhoSmb));
    assert(gravs[1].smbEstado == DVR_SMB_ENVIADO && existeArq(gravs[1].caminhoSmb));

    char local1[512], smb1[512], local2[512], smb2[512], id2[96];
    snprintf(local1, sizeof local1, "%s", gravs[0].arquivoLocal);
    snprintf(smb1, sizeof smb1, "%s", gravs[0].caminhoSmb);
    snprintf(local2, sizeof local2, "%s", gravs[1].arquivoLocal);
    snprintf(smb2, sizeof smb2, "%s", gravs[1].caminhoSmb);
    snprintf(id2, sizeof id2, "%s", gravs[1].id);
    assert(existeArq(local1) && existeArq(smb1));

    // Run capture #3 -> keep_last_n = 2 MUST delete oldest (#1) locally AND on SMB!
    gAgora = t3;
    dvr_passo();
    usleep(250000);
    gAgora = t3 + 11;
    dvr_passo();
    dvr_passo();

    for (int i = 0; i < 300; i++) {
        ng = dvr_listar_gravacoes(gravs, 8);
        if (ng == 2 && gravs[1].ini == t3 && gravs[1].smbEstado == DVR_SMB_ENVIADO) break;
        dvr_passo(); usleep(10000);
    }
    assert(ng == 2);
    assert(!existeArq(local1) && !existeArq(smb1));
    assert(existeArq(local2) && existeArq(smb2));
    assert(gravs[1].ini == t3 && gravs[1].smbEstado == DVR_SMB_ENVIADO && existeArq(gravs[1].caminhoSmb));

    // Explicit synchronized delete of recording #2 removes both local + SMB copy
    assert(dvr_apagar_gravacao(id2) == 1);
    assert(!existeArq(local2) && !existeArq(smb2));
    ng = dvr_listar_gravacoes(gravs, 8);
    assert(ng == 1 && gravs[0].ini == t3);

    ts.parar = 1;
    shutdown(ts.listenFd, SHUT_RDWR);
    close(ts.listenFd);
    pthread_join(th, NULL);
    puts("ok   DVR capture + SMB mirror + keep_last_n retention + sync delete");
  }

  // 7. Per-field credential editing preserves saved password across host/share changes
  {
    char h[64], sh[64], u[64];
    int tem = 0;
    assert(dvr_smb_definir_campo(0, "192.168.1.50"));
    assert(dvr_smb_definir_campo(1, "/gravacoes/tv/"));
    assert(dvr_smb_definir_campo(2, "nuvio"));
    assert(dvr_smb_definir_campo(3, "segredo-99"));
    assert(dvr_smb_definir_campo(0, "192.168.1.51"));
    assert(dvr_smb_definir_campo(1, "\\smb\\tv"));
    assert(dvr_smb_info(h, sizeof h, sh, sizeof sh, u, sizeof u, &tem));
    assert(!strcmp(h, "192.168.1.51") && !strcmp(sh, "smb/tv") &&
           !strcmp(u, "nuvio") && tem == 1);
    dvr_reiniciar_estado();
    assert(dvr_smb_info(h, sizeof h, sh, sizeof sh, u, sizeof u, &tem));
    assert(!strcmp(h, "192.168.1.51") && !strcmp(sh, "smb/tv") &&
           !strcmp(u, "nuvio") && tem == 1);
    puts("ok   Per-field SMB credential updates preserve password");
  }

  dvr_reiniciar_estado();
  printf("dvr_smb: PASS\n");
  return 0;
}
