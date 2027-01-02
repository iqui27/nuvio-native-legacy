// Os papéis de texto no corte "Inter" das pranchas da 2.1 (TV).
//
// As pranchas usam a Inter de TEXTO; os papéis TXT_PAPEL_* carregam a Inter
// Display, que estreita as frases e muda as quebras. A Biblioteca, o Perfil e a
// Comunidade já trocaram; este cabeçalho serve ao Assistir Juntos, ao guia e às
// dicas do controle. Fora da TV cada papel continua o mesmo.
//
// Incluir DEPOIS de text.h e layout.h, só em arquivo .c (ou no .c que inclui os
// .inc): ele redefine nomes. Os estilos TXT_VOD_* já existem; nada novo aqui.
#ifndef NV_PAPEL_TEXTO_H
#define NV_PAPEL_TEXTO_H
#include "layout.h"
#include "text.h"

#define PAPEL_TEXTO(tv, outro) (layout_tv_ativo() ? (tv) : (outro))
#define TXT_PAPEL_HERO           PAPEL_TEXTO(TXT_VOD_52B, TXT_PAPEL_HERO)
#define TXT_PAPEL_DISPLAY        PAPEL_TEXTO(TXT_VOD_40B, TXT_PAPEL_DISPLAY)
#define TXT_PAPEL_TITLE          PAPEL_TEXTO(TXT_VOD_28B, TXT_PAPEL_TITLE)
#define TXT_PAPEL_LABEL          PAPEL_TEXTO(TXT_VOD_22S, TXT_PAPEL_LABEL)
#define TXT_PAPEL_LABEL_S        PAPEL_TEXTO(TXT_VOD_18B, TXT_PAPEL_LABEL_S)
#define TXT_PAPEL_BODY_L         PAPEL_TEXTO(TXT_VOD_22M, TXT_PAPEL_BODY_L)
#define TXT_PAPEL_BODY_L_STRONG  PAPEL_TEXTO(TXT_VOD_22S, TXT_PAPEL_BODY_L_STRONG)
#define TXT_PAPEL_BODY           PAPEL_TEXTO(TXT_VOD_21R, TXT_PAPEL_BODY)
#define TXT_PAPEL_CAPTION        PAPEL_TEXTO(TXT_VOD_16M, TXT_PAPEL_CAPTION)
#define TXT_PAPEL_CAPTION_STRONG PAPEL_TEXTO(TXT_VOD_16S, TXT_PAPEL_CAPTION_STRONG)
#define TXT_PAPEL_MIN            PAPEL_TEXTO(TXT_VOD_14B, TXT_PAPEL_MIN)

#endif
