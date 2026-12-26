/* Movimento Nuvio · proposta de 24/12/2026, extraída de docs/fluxos/fluxo10/plateia.html.
 * Complementa src/anim.h: a anim_mola2 de lá só tem amortecimento crítico; aqui entra o parâmetro z.
 * Solução exata por passo: não depende da taxa de quadros. Sem estado global. */
#ifndef NV_MOTION_NUVIO_H
#define NV_MOTION_NUVIO_H
#include <math.h>

typedef struct { float x, v, alvo, w, z; } NvMola;            /* valor, velocidade, alvo, rad/s, amortecimento */
typedef struct { float w, z; } NvCurva;

/* Tabela única. Nome em português igual ao do catálogo. */
#define NV_MV_CHEGAR   (NvCurva){15.f, 1.f}    /* item que aparece */
#define NV_MV_SAIR     (NvCurva){30.f, 1.f}    /* item que some: duas vezes mais rápido */
#define NV_MV_FOCO     (NvCurva){22.f, .72f}   /* objeto que sobe ao receber foco */
#define NV_MV_DESFOCO  (NvCurva){22.f, 1.f}    /* objeto que perde o foco */
#define NV_MV_TOQUE    (NvCurva){26.f, .50f}   /* OK: parte de NV_MV_TOQUE_ESC e volta a 1 */
#define NV_MV_VIZINHO  (NvCurva){20.f, .90f}   /* vizinhos abrem espaço */
#define NV_MV_LIMITE   (NvCurva){20.f, .86f}   /* resistência na borda, por impulso */
#define NV_MV_ILHA_L   (NvCurva){16.f, .84f}   /* largura da Ilha */
#define NV_MV_ILHA_A   (NvCurva){16.f, .86f}   /* altura da Ilha */
#define NV_MV_TEXTO    (NvCurva){18.f, 1.f}    /* texto novo; o velho usa 26, 1 */
#define NV_MV_RECUO    (NvCurva){13.f, 1.f}    /* página atrás da folha */
#define NV_MV_LENTE    (NvCurva){3.6f, 1.f}    /* puxar o foco, entre um número e outro */
#define NV_MV_VOO      (NvCurva){10.f, .90f}   /* texto que sai do campo e pousa na conversa */
#define NV_MV_SELO     (NvCurva){18.f, .55f}   /* confirmação */

#define NV_MV_CASCATA_MS   34      /* atraso entre itens; NV_MV_CASCATA_MAX itens no máximo */
#define NV_MV_CASCATA_MAX  8
#define NV_MV_ENTRA_Y      16.f    /* px, de baixo para cima */
#define NV_MV_SAI_Y        (-8.f)
#define NV_MV_ENTRA_ESC    .965f
#define NV_MV_FOCO_BOTAO   1.06f
#define NV_MV_FOCO_CIRCULO 1.10f
#define NV_MV_FOCO_ROSTO   1.15f
#define NV_MV_FOCO_EMOJI   1.30f
#define NV_MV_FOCO_LIFT    2.5f    /* px */
#define NV_MV_FOCO_VEM     9.f     /* px: o foco chega do lado de onde veio a seta */
#define NV_MV_VIZINHO_PX   5.f
#define NV_MV_TOQUE_ESC    .93f
#define NV_MV_TOQUE_MS     130     /* a ação só roda depois do afundar */
#define NV_MV_LIMITE_V     190.f   /* px/s */
#define NV_MV_BRILHO_MS    900
#define NV_MV_REDUZIDO_MS  120

static inline NvMola nv_mola(float x, NvCurva c) { return (NvMola){x, 0.f, x, c.w, c.z}; }
/* Troca de alvo no meio do caminho: posição e velocidade continuam. */
static inline void nv_mola_vai(NvMola *m, float alvo, NvCurva c) { m->alvo = alvo; m->w = c.w; m->z = c.z; }
static inline void nv_mola_corta(NvMola *m, float x) { m->x = m->alvo = x; m->v = 0.f; }
static inline void nv_mola_impulso(NvMola *m, float v) { m->v += v; }

/* Devolve 1 enquanto se move. Com reduzida=1 vai direto ao alvo. */
static inline int nv_mola_anda(NvMola *m, float dt, int reduzida) {
    if (reduzida) { nv_mola_corta(m, m->alvo); return 0; }
    float d = m->x - m->alvo;
    if (d == 0.f && m->v == 0.f) return 0;
    if (dt <= 0.f) return 1;
    if (m->z >= .999f) {
        float e = expf(-m->w*dt), b = m->v + m->w*d, p = d + b*dt;
        m->x = m->alvo + p*e; m->v = (b - m->w*p)*e;
    } else {
        float a = m->z*m->w, wd = m->w*sqrtf(1.f - m->z*m->z), e = expf(-a*dt);
        float c = cosf(wd*dt), s = sinf(wd*dt), b = (m->v + a*d)/wd;
        m->x = m->alvo + e*(d*c + b*s);
        m->v = e*((-a)*(d*c + b*s) + wd*(b*c - d*s));
    }
    if (fabsf(m->x - m->alvo) < .0005f && fabsf(m->v) < .002f) { nv_mola_corta(m, m->alvo); return 0; }
    return 1;
}
/* Atraso do item i na cascata, em ms. */
static inline int nv_cascata_ms(int i) { return (i < NV_MV_CASCATA_MAX ? i : NV_MV_CASCATA_MAX - 1)*NV_MV_CASCATA_MS; }
#endif
