// Fluxo 00 da TV, D00.1–D00.6. Cores das camadas locais de abertura
// e das luzes do protótipo de TV. Paleta em tools/tokens/pencil-vars.json.
#ifndef NV_ESTREIA21_TOKENS_H
#define NV_ESTREIA21_TOKENS_H
#include "nv_tokens.h"

#define NV_E21_BRANCO         NV_C_TEXT_PRIMARY
#define NV_E21_APOIO          NV_C_FLOW00_E21_APOIO
#define NV_E21_SUAVE          NV_C_FLOW00_E21_SUAVE
#define NV_E21_TINTA          NV_C_FLOW00_E21_TINTA
#define NV_E21_TINTA_FRACA    NV_C_FLOW00_E21_TINTA_FRACA
#define NV_E21_ICONE          NV_C_FLOW00_E21_ICONE
#define NV_E21_SETA           NV_C_FLOW00_E21_SETA
#define NV_E21_DIVISAO        NV_C_FLOW00_E21_DIVISAO
#define NV_E21_OK             NV_C_FLOW00_E21_OK
#define NV_E21_ALERTA         NV_C_FLOW00_E21_ALERTA
#define NV_E21_NEUTRO         NV_C_FLOW00_E21_NEUTRO
#define NV_E21_SELO           NV_C_FLOW00_E21_SELO
#define NV_E21_ANTERIOR       NV_C_FLOW00_E21_ANTERIOR

// Material acetinado C. As duas cores do roteiro já são pares resolvidos.
#define NV_E21_GELO_A         NV_C_FLOW00_E21_GELO_A
#define NV_E21_GELO_B         NV_C_FLOW00_E21_GELO_B
#define NV_E21_ROSA_A         NV_C_FLOW00_E21_ROSA_A
#define NV_E21_ROSA_B         NV_C_FLOW00_E21_ROSA_B
#define NV_E21_TINTA_BOTAO    NV_C_GLASS_SOLID
#define NV_E21_PAPEL_B        NV_C_AJ_FOCO_CLARO_2
#define NV_E21_DISCRETO       NV_C_FLOW00_E21_DISCRETO
#define NV_E21_DISCRETO_ARO   NV_C_FLOW00_E21_DISCRETO_ARO
#define NV_E21_VIDRO          NV_C_FLOW00_E21_VIDRO
#define NV_E21_VIDRO_TOM      NV_C_GLASS_HIGHLIGHT
#define NV_E21_SOLIDO         NV_C_FLOW00_E21_SOLIDO
#define NV_E21_FIO            NV_C_BIBLIO_LIGHT
#define NV_E21_FIO_ATIVO      NV_C_FLOW00_E21_FIO_ATIVO
#define NV_E21_SOMBRA         NV_C_AJ_FUNDO_VEU
#define NV_E21_SOMBRA_CURTA   NV_C_HOME21_C_00000066

#define NV_E21_BASE           NV_C_FLOW00_E21_BASE
#define NV_E21_LUZ_AZUL       NV_C_FLOW00_E21_LUZ_AZUL
#define NV_E21_LUZ_AMBAR      NV_C_FLOW00_E21_LUZ_AMBAR
#define NV_E21_LUZ_STUDIO     NV_C_FLOW00_E21_LUZ_STUDIO
#define NV_E21_LUZ_ORIGINAL   NV_C_FLOW00_E21_LUZ_ORIGINAL
#define NV_E21_LUZ_PERFIL     NV_C_FLOW00_E21_LUZ_PERFIL
#define NV_E21_LUZ_CARTAZ     NV_C_FLOW00_E21_LUZ_CARTAZ
#define NV_E21_LUZ_CONTROLE   NV_C_FLOW00_E21_LUZ_CONTROLE
#define NV_E21_LUZ_PAREADO    NV_C_FLOW00_E21_LUZ_PAREADO
#define NV_E21_SETINHA        NV_C_FLOW00_E21_SETINHA
#define NV_E21_ARO_SETINHA    NV_C_FLOW00_E21_ARO_SETINHA
#define NV_E21_TARJA          NV_C_FLOW00_E21_TARJA
#define NV_E21_LEGENDA        NV_C_FLOW00_E21_LEGENDA
#define NV_E21_TV_ARO         NV_C_EO_BG
#define NV_E21_TV_FRISO       NV_C_FLOW00_E21_TV_FRISO
#define NV_E21_CARTAZ_SOMBRA  NV_C_FLOW00_E21_CARTAZ_SOMBRA
#define NV_E21_TV_SOMBRA      NV_C_FLOW00_E21_TV_SOMBRA
#define NV_E21_VINCULO        NV_C_FLOW00_E21_VINCULO

// Materiais e controles do Companion no aparelho ilustrado.
#define NV_E21_ACO            {NV_C_FLOW00_E21_ACO_1, \
                             NV_C_FLOW00_E21_ACO_2, \
                             NV_C_FLOW00_E21_ACO_3, \
                             NV_C_FLOW00_E21_ACO_4}
#define NV_E21_MOLDURA        {NV_C_FLOW00_E21_MOLDURA_1, \
                             NV_C_FLOW00_E21_MOLDURA_2, \
                             NV_C_HOME21_C_0A0D12, \
                             NV_C_FLOW00_E21_MOLDURA_4}
#define NV_E21_VIDRO_CELULAR  NV_C_FLOW00_E21_VIDRO_CELULAR
#define NV_E21_TELA_CELULAR   NV_C_AJ_FOCO_TINTA
#define NV_E21_APLICATIVO     NV_C_GLASS_FG
#define NV_E21_ATALHO         NV_C_FLOW00_E21_ATALHO
#define NV_E21_TECLA          NV_C_FLOW00_E21_TECLA
#define NV_E21_CURSOR         NV_C_FLOW00_E21_CURSOR
#define NV_E21_CENARIO_AZUL   {NV_C_FLOW00_E21_CENARIO_AZUL_1, \
                             NV_C_FLOW00_E21_CENARIO_AZUL_2, \
                             NV_C_AJ_FOCO_TINTA}
#define NV_E21_CENARIO_RUBI   {NV_C_FLOW00_E21_CENARIO_RUBI_1, \
                             NV_C_FLOW00_E21_CENARIO_RUBI_2, \
                             NV_C_AJ_FOCO_TINTA}

#define NV_E21_PENDENTE       NV_C_FLOW00_E21_PENDENTE
#define NV_E21_ETAPA          NV_C_FLOW00_E21_ETAPA
#define NV_E21_PRONTO         NV_C_FLOW00_E21_PRONTO
#define NV_E21_VALOR          NV_C_FLOW00_E21_VALOR
#define NV_E21_PONTO          NV_C_FLOW00_E21_PONTO
#define NV_E21_DIVISAO_ETAPA  NV_C_HOME21_C_FFFFFF16
#define NV_E21_TRILHA         NV_C_HOME21_C_FFFFFF21
#define NV_E21_BARRA_LUZ      NV_C_FLOW00_E21_BARRA_LUZ
#define NV_E21_PULSO          NV_C_FLOW00_E21_PULSO
#define NV_E21_ORBITA_ROSA    NV_C_FLOW00_E21_ORBITA_ROSA
#define NV_E21_ORBITA_MEL     NV_C_FLOW00_E21_ORBITA_MEL
#define NV_E21_ORBITA_IRIS    NV_C_FLOW00_E21_ORBITA_IRIS
#define NV_E21_FULGOR         NV_C_FLOW00_E21_FULGOR
#define NV_E21_FAISCA         NV_C_FLOW00_E21_FAISCA
#define NV_E21_ORLA           NV_C_FLOW00_E21_ORLA
#define NV_E21_PO             NV_C_FLOW00_E21_PO
#define NV_E21_HALO           NV_C_FLOW00_E21_HALO
#define NV_E21_REFLEXO        NV_C_FLOW00_E21_REFLEXO
#define NV_E21_PENUMBRA       NV_C_FLOW00_E21_PENUMBRA

#define NV_E21_AMBIENTE       {NV_C_FLOW00_E21_AMBIENTE_1, \
                             NV_C_FLOW00_E21_AMBIENTE_2, \
                             NV_C_FLOW00_E21_AMBIENTE_3}
#define NV_E21_CONTRASTE      {NV_C_FLOW00_E21_CONTRASTE_1, \
                             NV_C_FLOW00_E21_CONTRASTE_2, \
                             NV_C_FLOW00_E21_CONTRASTE_3, \
                             NV_C_FLOW00_E21_CONTRASTE_4}
#define NV_E21_LEITURA        {NV_C_FLOW00_E21_LEITURA_1, \
                             NV_C_FLOW00_E21_LEITURA_2, \
                             NV_C_FLOW00_E21_LEITURA_3}
#define NV_E21_LAVAGEM        {NV_C_FLOW00_E21_LAVAGEM_1, \
                             NV_C_FLOW00_E21_LAVAGEM_2, \
                             NV_C_FLOW00_E21_LAVAGEM_3, \
                             NV_C_FLOW00_E21_LAVAGEM_4}
#define NV_E21_BARRA          {NV_C_FLOW00_E21_BARRA_1, \
                             NV_C_FLOW00_E21_BARRA_2, \
                             NV_C_FLOW00_E21_BARRA_3}
#define NV_E21_ALUMINIO       {NV_C_FLOW00_E21_ALUMINIO_1, \
                             NV_C_FLOW00_E21_ALUMINIO_2, \
                             NV_C_FLOW00_E21_ALUMINIO_3, \
                             NV_C_FLOW00_E21_ALUMINIO_4}
#define NV_E21_TV_CONTRASTE   {NV_C_FLOW00_E21_TV_CONTRASTE_1, \
                             NV_C_FLOW00_E21_TV_CONTRASTE_2, \
                             NV_C_FLOW00_E21_TV_CONTRASTE_3, \
                             NV_C_FLOW00_E21_TV_CONTRASTE_4}

#define NV_E21_X_LINHA        110
#define NV_E21_Y_LINHAS       360
#define NV_E21_W_LINHA        798
#define NV_E21_PASSO          106
#define NV_E21_Y_PAINEL       328
#define NV_E21_W_PAINEL       812
#define NV_E21_PASSO_PAINEL   99
#define NV_E21_R_LINHA        23
#define NV_E21_H_BOTAO        56
#define NV_E21_VAO            16
#define NV_E21_Y_BOTOES       851
#define NV_E21_Y_ACOES        902
#define NV_E21_Y_REPRODUCAO   931
#define NV_E21_FOCO_MS        180
#define NV_E21_ANTERIOR_MS    280
#endif
