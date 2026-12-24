// O QUE O SENSE SABE DA REPRODUCAO PAUSADA (Fluxo 08 S-13/S-14/S-27).
//
// So junta o que o app ja mede: as travadas contadas pelo player, a rede das
// ultimas barras do diagnostico, a fonte que toca e os quadros do decodificador.
// Nada aqui abre rede nem decide; campo sem medida fica em -1/0/"" e a cena
// (sensepausaui.h) deixa de dizer aquilo. Fio de desenho.
#ifndef NV_SENSEPAUSA_H
#define NV_SENSEPAUSA_H

enum { SP_PLAYER_SEM_DADO = 0, SP_PLAYER_OK, SP_PLAYER_PERDEU, SP_PLAYER_FALHOU };

typedef struct {
  int  travadas, minutos;      // a mesma conta da linha do Sense no painel
  char titulo[160];            // "Fallout" ou "Fallout · T1:E1"
  char provedor[96];
  int  altura;                 // 2160, 1080...; 0 = desconhecida
  int  hdr;                    // 0 SDR, 1 HDR, 2 Dolby Vision
  double gb;                   // tamanho declarado; 0 = desconhecido
  int  redeMbps;               // -1 = sem medida
  int  redeCaiu;               // a medida e a de uma barra com parada
  int  pedeMbps;               // o que a fonte pede; -1 = desconhecido
  int  alturaMenor;            // altura da fonte mais leve; 0 = nao ha
  int  temOutra;               // ha outra fonte na fila
  int  player;                 // SP_PLAYER_*
  long quadros;                // quadros descartados
  int  contaTv;                // conta de TV ao vivo ativa neste perfil
} SensePausaFatos;

void sensepausa_ler(SensePausaFatos *o);
// Troca pela mais leve (menor = 1) ou pela proxima da fila. 1 = pedida.
int  sensepausa_trocar(int menor);
// O video voltou a andar (controle remoto do celular, sessao Juntos): o teste
// de velocidade nao disputa a rede com a reproducao.
int  sensepausa_tocando(void);

#endif
