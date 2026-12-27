// Catalogo de apresentacao. Incluir depois de Item/SEC/ROT/OPC/MAIS.
// A ordem do enum, CHAVE e valor[] nao participa deste mapa: reordenar aqui nao
// mexe em nada que esta no disco ou na conta.
//
// 2.0.3 (estudo ajustes-ux, aprovado pelo dono em 07/10): as categorias seguem
// com os NOMES que a comunidade conhece, mas na ordem da tarefa — Assistir
// (Reproducao, Idiomas e legendas, Fontes e addons, TV ao vivo), Telas (Tela
// inicial, Aparencia, Pagina do titulo, Cartazes e trailers) e Conta e sistema
// (Conta e servicos, Esta TV, Sobre e ajuda). O que e tecnico fica DEPOIS do
// MAIS() da categoria: uma linha "Mais opcoes · N" fechada no fim da lista, que
// o OK abre no lugar (sem terceira tela). A pilula "Avancadas" do indice abre
// todas de uma vez. uxAvancada() le esta tabela; nao ha outra lista.
// Um nome de bloco aparece uma vez por categoria: a avancada de um bloco que
// ja existe antes do MAIS() entra nele como OPCA() (continua avancada).
static const Item TELA[] = {
  // ---- ASSISTIR ------------------------------------------------------------------
  SEC("Reprodução", "Qualidade, som e o que o player faz", "aj_circle-play"),
    ROT("Imagem e som"),
      OPC(AJ_QUALIDADE), OPC(AJ_FONTE_HDR), OPC(AJ_DV), OPC(AJ_ATMOS),
#ifdef NV_TPK
      OPC(AJ_AUDIO_OFFSET),
#endif
      OPC(AJ_AUDIO_NORMALIZAR),
      OPC(AJ_AUDIO_PASSTHROUGH), OPC(AJ_BITSTREAM_TRUEHD), OPC(AJ_BITSTREAM_DTSHD), OPC(AJ_BITSTREAM_EAC3),
    ROT("Escolha da fonte"),
      OPC(AJ_FONTE_MANUAL), OPC(AJ_FONTE_PRIORIDADE), OPC(AJ_FONTE_IDIOMA_AUDIO), OPC(AJ_FONTE_PRAZO),
      OPC(AJ_FONTE_REPOR), OPC(AJ_TAM_MAX),
      OPCA(AJ_FONTE_GRUPO), OPCA(AJ_FONTE_GRUPO_SESSOES),
      // #782: no .wgt o seletor nao pode ficar sem efeito — a folha WASM nao
      // tem a geometria classica e ajustes_folha_classica() e fixo em 0 la.
#ifndef __EMSCRIPTEN__
      OPC(AJ_FOLHA_CLASSICA),
      // #774/#457: no .wgt os getters sao fixos em 0 — a opcao visivel sem
      // efeito era o mesmo seletor-morto que AJ_FOLHA_CLASSICA.
      OPC(AJ_FONTE_CARGA_BRILHO), OPC(AJ_DET_FONTE_ANTECIP),
#endif
      OPCA(AJ_LINK_REUSAR), OPCA(AJ_LINK_PRAZO),
      // #310: o "Auto-play streams" do oficial (fonteregra.h).
      OPCA(AJ_FONTE_REGEX), OPCA(AJ_FONTE_REGEX_PADRAO), OPCA(AJ_FONTE_REGEX_MODELO),
      OPCA(AJ_FONTE_ESCOPO), OPCA(AJ_FONTE_ADDONS_PERM), OPCA(AJ_FONTE_PLUGINS_PERM),
      OPCA(AJ_FONTE_ORDEM), OPCA(AJ_FONTE_ORDEM_USO), OPCA(AJ_FONTE_OUTROS),
      OPCA(AJ_FONTE_AUTO), OPCA(AJ_FONTE_TOCAR_CONFERINDO), OPCA(AJ_FONTE_AQUECER),
      OPCA(AJ_FONTE_CONFERIR_VARIAS), OPCA(AJ_FONTE_PREPARAR),
#ifdef NV_ANDROID
      OPCA(AJ_FONTE_PRECARREGAR),   // so o Android tem o preload do player
#endif
      OPCA(AJ_FONTE_OCULTAR_DV), OPCA(AJ_FONTE_OCULTAR_AUDIO), OPCA(AJ_FONTE_OCULTAR_VIDEO),
      OPCA(AJ_TAM_MIN), OPCA(AJ_FONTE_TEXTO), OPCA(AJ_FONTE_ORDEM_ADDON), OPCA(AJ_SELOS_CORES), OPCA(AJ_SOURCE_BADGE_POSITION),
      OPCA(AJ_SELOS_PACOTE), OPCA(AJ_SELOS_PACOTE_ADD), OPCA(AJ_SELOS_PACOTE_REM),
    ROT("Painel e informações"),
      OPC(AJ_PAUSA_OVERLAY), OPC(AJ_PAUSA_COMENTARIOS), OPC(AJ_PAUSA_NOTAS), OPC(AJ_PAUSA_ELENCO), OPC(AJ_PAUSA_AMBIENTE),
      OPC(AJ_ESTAT_TAMANHO), OPC(AJ_ESTAT_LADO), OPC(AJ_PLR_CLASSIF),
      OPC(AJ_PLR_FORMATO), OPC(AJ_PLR_FORMATO_POS), OPC(AJ_PLR_CODEC),
    ROT("Capítulos e pulos"),
      OPC(AJ_PULAR_ABERTURA), OPC(AJ_PULAR_RESUMO), OPC(AJ_PULAR_CREDITOS),
      OPC(AJ_SHOW_SKIP_INTRO), OPC(AJ_SHOW_SKIP_RECAP), OPC(AJ_SHOW_SKIP_CREDITS), OPC(AJ_SHOW_SKIP_CENA),
      OPC(AJ_MARCAR_CENA, 0), OPC(AJ_ANIMESKIP_ID), OPC(AJ_INTRO_ENVIO), OPC(AJ_INTRODB_CHAVE), OPC(AJ_ANISKIP_CONTRIB_ID), OPC(AJ_PERDI), OPC(AJ_PERDI_CHAVE), OPC(AJ_CAPITULOS),
    ROT("Abertura e fim da reprodução"),
      OPC(AJ_TELA_ABERTURA), OPC(AJ_ABERTURA_ADDON), OPC(AJ_ABERTURA_FUNDO), OPC(AJ_ABERTURA_ESTILO),
      OPC(AJ_PROXIMO_AUTO), OPC(AJ_PROXIMO_CONTAGEM), OPC(AJ_REACAO_CREDITOS), OPC(AJ_DORMIU),
      OPC(AJ_SAIDA_PLAYER), OPC(AJ_PROPORCAO_PADRAO), OPC(AJ_BRILHO_PLAYER), OPC(AJ_HDR_UI),
    ROT("Teclas coloridas no player"),
      OPC(AJ_COR_PLAYER_VERMELHA), OPC(AJ_COR_PLAYER_VERDE), OPC(AJ_COR_PLAYER_AMARELA), OPC(AJ_COR_PLAYER_AZUL),
    ROT("Miniatura ao avançar"),
      OPC(AJ_SEEKR_LIGADO), OPC(AJ_PREVIA_PROVEDOR), OPC(AJ_SEEKR_CHAVE), OPC(AJ_SEEKR_TESTAR),
      OPC(AJ_OPENSEEK_SERVIDOR), OPC(AJ_OPENSEEK_PAREAR), OPC(AJ_OPENSEEK_ESTADO),
      OPC(AJ_OPENSEEK_COMPART), OPC(AJ_OPENSEEK_AJ_M30), OPC(AJ_OPENSEEK_AJ_M5), OPC(AJ_OPENSEEK_AJ_M1),
      OPC(AJ_OPENSEEK_AJ_P1), OPC(AJ_OPENSEEK_AJ_P5), OPC(AJ_OPENSEEK_AJ_P30), OPC(AJ_OPENSEEK_DESFAZER), OPC(AJ_OPENSEEK_REJEITAR),
      OPC(AJ_SEEKR_FITA),
#if defined(NV_ANDROID) || defined(NV_TPK) || defined(NV_WEBOS)
      OPC(AJ_MINIATURA_RES),
#endif
      OPCA(AJ_SEEKR_AJUSTE),
    MAIS(),
    ROT("Som e vídeo desta TV"),
#if defined(NV_ANDROID) || defined(AJUSTES_TESTE)
      OPCA(AJ_ANDROID_ESTEREO),
#endif
      OPCA(AJ_DTS_AC3), OPCA(AJ_MODO_NOITE),
#ifndef __EMSCRIPTEN__
      OPCA(AJ_EXT_AUDIO), OPCA(AJ_EXT_AUDIO_CACHE), OPCA(AJ_EXT_AUDIO_PASSO), OPCA(AJ_EXT_AUDIO_GRANDE),
#if !defined(NV_TPK) && !defined(NV_ANDROID)
      OPCA(AJ_EXT_AUDIO_MODO),
#endif
      OPCA(AJ_EXT_AUDIO_SERIE),
#ifndef NV_ANDROID
      OPCA(AJ_EXT_AUDIO_SEGUIR), OPCA(AJ_EXT_AUDIO_AVISO),
#endif
      OPCA(AJ_EXT_AUDIO_AUTO), OPCA(AJ_EXT_AUDIO_COPIAS), OPCA(AJ_EXT_AUDIO_ORDEM),
#endif
#if defined(NV_TPK) || defined(NV_WEBOS) || defined(NV_ANDROID)
      OPCA(AJ_HDR10P_STRIP),
#endif
#if defined(NV_ANDROID) || defined(AJUSTES_TESTE)
      OPCA(AJ_AFR),
      OPCA(AJ_TUNNELING),
      OPCA(AJ_BARRAS_PRETAS),
#endif
#if !defined(NV_TPK) && !defined(NV_ANDROID) && !defined(__EMSCRIPTEN__)
      OPCA(AJ_DV_MKV),
      OPCA(AJ_DV_AUDIO),
#ifdef NV_DV7_CONVERSION
      OPCA(AJ_DV7),
      OPCA(AJ_DV7_MAPPING),
      OPCA(AJ_MP4_BD_TEST),
#endif
#endif
      OPCA(AJ_CACHE_SEEK), OPCA(AJ_MANTER_VIDEO), OPCA(AJ_RETOMADA_MORNA), OPCA(AJ_MANTER_PRAZO),
#if defined(NV_ANDROID) || (!defined(NV_TPK) && !defined(__EMSCRIPTEN__))
      OPCA(AJ_BUFFER),   // webOS: DTS/Dolby Vision conversion read-ahead
#endif
#ifdef NV_WEBOS
      OPCA(AJ_BUFFER_NATIVE_CONNECTIONS), OPCA(AJ_BUFFER_CONVERSION_CONNECTIONS),
      OPCA(AJ_BUFFER_DADOS), OPCA(AJ_RAM_OVERLAY), OPCA(AJ_RAM_VERDE), OPCA(AJ_BUFFER_RAM_REDUZ),
#endif
#ifdef NV_ANDROID
      OPCA(AJ_PLAYER_EXTERNO),
      OPCA(AJ_PLAYER_ANIME),
#endif
#ifndef __EMSCRIPTEN__
    // .wgt: sem socket TCP/UDP no navegador, sem motor; P2P escondido (a8e7685d).
    // #205: Android tambem lista o pendrive (NuvioActivity.volumesExternos).
    ROT("P2P"), OPCA(AJ_P2P_LIGADO), OPCA(AJ_P2P_URL), OPCA(AJ_P2P_TESTAR),
#if !defined(NV_ANDROID) || defined(NV_P2P_MOTOR)
    OPCA(AJ_P2P_LIMITE), OPCA(AJ_P2P_DESTINO), OPCA(AJ_P2P_PRAZO_META), OPCA(AJ_DIRECT_CACHE_USB),
#endif
#ifndef _WIN32
    OPCA(AJ_CASA_USAR), OPCA(AJ_CASA_AJUDAR),
#endif
#endif

  SEC("Idiomas e legendas", "Idioma da interface, áudio, legenda e metadados", "aj_languages"),
    ROT("Idiomas"),
      OPC(AJ_IDIOMA), OPC(AJ_AUD_LINGUA), OPC(AJ_AUD_ORIGINAL), OPC(AJ_AUD_LINGUA2), OPC(AJ_LEG_LINGUA), OPC(AJ_LEG_FORCADA),
      OPC(AJ_LEG_EVITAR_SDH), OPC(AJ_LEG_TEMPORARIA),
#if AJ_ASS_PESO_AQUI   /* webOS e .wgt: ver ajustes.c */
      OPCA(AJ_LEG_ASS_PESO),
#endif
      OPC(AJ_LEG_MOSTRAR), OPC(AJ_LEG_SYNC_AUTO), OPCA(AJ_TMDB_IDIOMA),
#if defined(NV_TPK) || defined(NV_ASS_NOVO) || defined(AJUSTES_TESTE)
      OPCA(AJ_ASS_MOTOR),
#endif
#ifdef NV_TPK
      OPC(AJ_LEG_QUEIMAR),   // TorBox burn-in (tbburn.h), greyed without plan Pro + key
#endif
#ifdef NV_ANDROID
      // Sincronia pelo audio (F06): so o player do Android entrega o PCM. Na LG e
      // na Samsung a linha so diria "indisponivel nesta plataforma" (decisao do
      // dono, 04/10).
      OPC(AJ_LEG_SYNC_AUDIO), OPC(AJ_LEG_SYNC_AUDIO_MOVEL),
#endif
    ROT("Legenda principal"),
      OPC(AJ_LEG_ESTILO_LIGADO),
      OPC(AJ_LEG1_TAMANHO), OPC(AJ_LEG1_FONTE), OPC(AJ_LEG1_COR), OPC(AJ_LEG1_OPACIDADE),
      OPC(AJ_LEG1_FUNDO), OPC(AJ_LEG1_FUNDO_OPAC), OPC(AJ_LEG1_POSICAO), OPC(AJ_LEG1_ESPACO),
      OPC(AJ_LEG1_BORDA), OPC(AJ_LEG1_COR_BORDA), OPC(AJ_LEG1_NEGRITO), OPC(AJ_LEG1_ATRASO),
      OPC(AJ_LEG1_RESTAURAR),
    ROT("Segunda legenda"),
      OPC(AJ_LEG_LINGUA2),
      OPC(AJ_LEG2_TAMANHO), OPC(AJ_LEG2_FONTE), OPC(AJ_LEG2_COR), OPC(AJ_LEG2_OPACIDADE),
      OPC(AJ_LEG2_FUNDO), OPC(AJ_LEG2_POSICAO), OPC(AJ_LEG2_BORDA), OPC(AJ_LEG2_COR_BORDA),
      OPC(AJ_LEG2_NEGRITO), OPC(AJ_LEG2_ATRASO), OPC(AJ_LEG2_RESTAURAR), OPC(AJ_LEG2_POS),
      OPC(AJ_LEG_CONTORNO_COR),
    MAIS(),

  // Tudo o que decide DE ONDE vem o video: os addons, os debrid e os servidores.
  // A escolha da fonte foi para Reproducao (mockup v3, tela 02).
  SEC("Fontes e addons", "Addons, debrid e servidores pessoais", "aj_puzzle"),
    ROT("Addons"),
      OPC(AJ_ADDONS_LIGADO), OPC(AJ_ADDONS), OPC(AJ_PLUGINS), OPC(AJ_ADDONS_PRINCIPAL), OPCA(AJ_AJUSTES_DO_PRINCIPAL), OPC(AJ_BUSCA_CINEMETA),
      OPC(AJ_BUSCA_NUVIO), OPC(AJ_BUSCA_ORIGEM),   // #311
    ROT("Falha na reprodução"),
      OPC(AJ_FILTROS_FONTES),
      OPC(AJ_FALHA_PROVEDORES), OPC(AJ_FALHA_PROVEDOR_ORDEM),
      OPC(AJ_FALHA_ADDONS), OPC(AJ_FALHA_ADDON_ORDEM), OPC(AJ_FALHA_ADDON_LIMITE),
    ROT("Debrid"),
      OPC(AJ_DEBRID_LIGADO), OPC(AJ_PROVEDORES_ESCOPO), OPC(AJ_DEBRID_RD), OPC(AJ_DEBRID_TB), OPC(AJ_DEBRID_PM), OPC(AJ_DEBRID_AD),
    ROT("Servidores pessoais"),
      OPC(AJ_JF_LIGADO), OPC(AJ_SRV_GUIADO), OPC(AJ_JF_SERVIDOR), OPC(AJ_JF_ENTRAR), OPC(AJ_JF_SAIR),
      OPC(AJ_EM_SERVIDOR), OPC(AJ_EM_ENTRAR), OPC(AJ_EM_SAIR),
      OPC(AJ_PX_ENTRAR), OPC(AJ_PX_SERVIDOR), OPC(AJ_PX_SAIR),
    MAIS(),

  SEC("TV ao vivo", "Provedor e solução de problemas ao assistir canais", "aj_tv-minimal-play"),
    ROT("Contas de TV ao vivo"),
      OPC(AJ_IPTV_ORDEM), OPC(AJ_IPTV_CONTA), OPC(AJ_IPTV_NOME), OPC(AJ_IPTV_ATIVA),
      OPC(AJ_IPTV_LISTA_STALKER), OPC(AJ_IPTV_ADD_STALKER),
      OPC(AJ_IPTV_LISTA_XTREAM), OPC(AJ_IPTV_ADD_XTREAM),
      OPC(AJ_IPTV_LISTA_M3U), OPC(AJ_IPTV_ADD_M3U),
      OPC(AJ_IPTV_REMOVER), OPC(AJ_IPTV_ACOES), OPC(AJ_IPTV_EXCLUIR),
      OPC(AJ_XTREAM_SERVIDOR), OPC(AJ_XTREAM_USUARIO), OPC(AJ_XTREAM_SENHA),
      OPC(AJ_XTREAM_CONTA), OPC(AJ_XTREAM_CONEXOES), OPC(AJ_XTREAM_LIMPAR), OPC(AJ_STALKER_PORTAL),
      OPC(AJ_STALKER_MAC), OPC(AJ_STALKER_LIMPAR),
      OPC(AJ_M3U_URL), OPC(AJ_M3U_EPG), OPC(AJ_M3U_LIMPAR),
      OPC(AJ_IPTV_SALVAR), OPC(AJ_IPTV_CANCELAR),
    ROT("Fontes e programação"),
      OPC(AJ_GUIA_FONTE), OPC(AJ_GUIA_RECARREGAR), OPC(AJ_EPG_PAIS), OPC(AJ_EPG_MEMORIA), OPC(AJ_GUIA_CATEGORIAS),
      OPC(AJ_URL_LISTA), OPC(AJ_URL_M3U_ADD), OPC(AJ_URL_XMLTV_ADD), OPC(AJ_URL_REM),
    ROT("Exibição do guia"),
      OPC(AJ_GUIA_ORDEM), OPC(AJ_GUIA_NOMES_LIMPOS), OPC(AJ_GUIA_TRANSPARENTE),
      OPC(AJ_LIVETV_SUGERIR), OPC(AJ_LIVETV_AGRUPAR), OPC(AJ_GUIA_PREVIA_GRANDE),
      OPC(AJ_GUIA_PREVIA_DESTACAR), OPC(AJ_GUIA_PREVIA_SOM), OPC(AJ_GUIA_DIAS),
      OPC(AJ_ABRIR_TOCANDO), OPC(AJ_TELA_INICIAL),
    ROT("Esportes"),
      OPC(AJ_ESPORTES_SEM_SPOILER), OPC(AJ_ESPORTES_AUTOSINTONIA),
    ROT("Teclas coloridas no guia"),
      OPC(AJ_COR_GUIA_VERMELHA), OPC(AJ_COR_GUIA_VERDE), OPC(AJ_COR_GUIA_AMARELA), OPC(AJ_COR_GUIA_AZUL),
    ROT("Gravação e DVR"),
      OPC(AJ_DVR_SMB_ATIVO), OPC(AJ_DVR_SMB_HOST), OPC(AJ_DVR_SMB_SHARE),
      OPC(AJ_DVR_SMB_USER), OPC(AJ_DVR_SMB_PASS), OPC(AJ_DVR_SMB_TESTAR),
    ROT("Se o canal não abre"),
      OPC(AJ_LIVETV_DIAG), OPC(AJ_LIVETV_RES), OPC(AJ_LIVETV_ESPERA),
      OPCA(AJ_LIVETV_FORMATO), OPCA(AJ_LIVETV_MODO), OPCA(AJ_LIVETV_PROXY), OPCA(AJ_TIMESHIFT_LOCAL),
    MAIS(),

  // ---- TELAS ---------------------------------------------------------------------
  SEC("Tela inicial", "Estilo, fileiras, barra lateral e Continuar assistindo", "aj_layout-dashboard"),
    ROT("Estilo"),
      OPC(AJ_HOME_LAYOUT), OPC(AJ_LANDSCAPE), OPC(AJ_HERO), OPC(AJ_HERO_CHEIO),
      OPC(AJ_FUNDO_DIN), OPC(AJ_FUNDO_DIN_COR),
      OPC(AJ_HERO_CATALOGOS), OPC(AJ_HERO_GENERO),
      OPC(AJ_HERO_SINOPSE), OPC(AJ_HERO_NOTAS), OPC(AJ_HERO_ANO), OPC(AJ_HERO_DURACAO),
      OPC(AJ_HERO_PASTA_DETALHES),
      OPC(AJ_HERO_TAMANHO), OPC(AJ_HERO_SINOPSE_TAM), OPCA(AJ_HERO_TRANSICAO),
      OPCA(AJ_HERO_LISTA),
    ROT("Cartões"), OPC(AJ_CARTAO_ACAB), OPC(AJ_CARTAO_FORMA),
    ROT("Fileiras"),
      OPC(AJ_FIL_ORDEM), OPC(AJ_FIL_LIMITE), OPC(AJ_ITENS_FILEIRA),
      OPC(AJ_TITULO_FIL), OPC(AJ_PALCO_FUNDO),
      OPC(AJ_ESPACO_FILEIRAS), OPC(AJ_ESPACO_TITULOS),
      OPC(AJ_OCULTAR_NLANC), OPC(AJ_NOTAS_HOME), OPC(AJ_SELO_VISTO), OPC(AJ_ABAS_ESTILO),
      OPC(AJ_OCULTAR_FILMES_VISTOS), OPC(AJ_BIB_HOME), OPC(AJ_AMIGOS_ESTILO),
      // A curadoria da fileira Herói (#205): a fonte do cartão único.
      OPC(AJ_CURADORIA_URL),
      OPCA(AJ_ROTULOS), OPCA(AJ_NOME_ADDON), OPCA(AJ_SUFIXO_TIPO),
    ROT("Coleções"), OPC(AJ_COLECAO_EXIBICAO),
      OPC(AJ_KIT_HOME), OPC(AJ_KIT_HOME_REMOVER),
    ROT("Continuar assistindo"),
      OPC(AJ_CW_LIGADO), OPC(AJ_CW_OK), OPC(AJ_CW_ESTILO), OPC(AJ_CW_THUMB),
      OPC(AJ_CW_BLUR_PROX), OPC(AJ_CW_ORDEM), OPC(AJ_CW_NAO_EXIBIDOS),
      OPC(AJ_CW_RETIDO_TAMBEM), OPC(AJ_CW_FONTE), OPC(AJ_CW_PROXIMO),
      OPC(AJ_CW_CONCLUIDO), OPC(AJ_CW_MINIMO), OPCA(AJ_CW_FURTHEST),
    ROT("Barra lateral"),
      OPC(AJ_MENU_TOPO), OPC(AJ_RAIL_MODERNA), OPC(AJ_RAIL), OPC(AJ_MENU_EXPLORAR),
      OPC(AJ_MENU_GUIA),
#ifdef NV_TOUCH_UI
      OPC(AJ_MENU_ESPORTES),
#endif
      OPC(AJ_MENU_AGENDA), OPC(AJ_MENU_PERFIL),
      OPCA(AJ_RAIL_BLUR),
#if (defined(NV_TPK) || defined(__EMSCRIPTEN__)) && !defined(NV_TPK40)
      OPCA(AJ_MIC_BUSCA),
#endif
#if !defined(__EMSCRIPTEN__) && !defined(_WIN32)
      OPC(AJ_PECA, 0), OPC(AJ_PECA_PAREAR, 0),
#endif
    ROT("Escolha de perfil"), OPC(AJ_PS_FUNDO), OPC(AJ_PS_CONTINUAR), OPC(AJ_PS_TAMANHO),
    MAIS(),

  SEC("Aparência", "Cor, transparência, fonte, animações e relógio", "aj_palette"),
#ifdef NV_TOUCH_UI
    OPC(AJ_INTERFACE_MODO),
#endif
#ifdef NV_TECLADO_SIS
    OPC(AJ_TECLADO_ANDROID),
#endif
    ROT("Cores e vidro"),
      OPC(AJ_TEMA), OPC(AJ_ARTE_TOM), OPC(AJ_FUNDO), OPC(AJ_COR_LOGO), OPC(AJ_VIDRO), OPC(AJ_VIDRO_CONTORNO), OPC(AJ_FOCO_ACENTO), OPC(AJ_SUAVIZAR_DEGRADES),
      OPCA(AJ_VIDRO_OPAC), OPCA(AJ_VIDRO_FOSCO), OPCA(AJ_VIDRO_QUALIDADE),
    ROT("Logo e abertura"),
      OPC(AJ_LOGO_APP), OPC(AJ_ABERTURA), OPC(AJ_ICONE_APP),
    ROT("Texto e tamanho"),
      OPC(AJ_FONTE_UI), OPC(AJ_TAMANHO_UI), OPC(AJ_ESCALA_TEXTO), OPC(AJ_DET_ESPACO), OPC(AJ_TAMANHO_AJUSTES), OPC(AJ_LAYOUT_AJUSTES),
    ROT("Movimento e relógio"),
      OPC(AJ_ANIM), OPC(AJ_RELOGIO), OPC(AJ_RELOGIO_12H),
    ROT("Tela de descanso"),
      OPC(AJ_ESMAECER), OPC(AJ_DESCANSO_ESTILO), OPC(AJ_DESCANSO_FONTE),
    // Kfdu2 (Fluxo 02, Lote 5): o estilo da pagina mora em Aparencia, com a
    // trilha de progresso e o blur de spoilers ao lado — sao escolhas de
    // apresentacao, nao de dados. A categoria "Pagina do titulo" continua
    // existindo com o que sobra (veu, datas, notas, TMDB).
    ROT("Página do título"),
      OPC(AJ_PAGINA_ESTILO), OPC(AJ_DET_PROG_TRILHA), OPC(AJ_DET_BLUR_NAO_VISTOS),
    MAIS(),

  // NOTAS (decisao do dono, 07/10): as onze "Notas no titulo" ficam a vista.
  // Os oito AJ_MDB_* (qual fonte o MDBList baixa) ficam em Mais opcoes (2.1: nada
  // some da tela); ligar uma nota ainda liga o par dela e o MDBList (notaLigarPar).
  SEC("Página do título", "O que aparece, notas e dados do título", "aj_file-text"),
    ROT("O que aparece"),
      OPC(AJ_DET_VEU), OPC(AJ_DET_DATA_CHEIA), OPC(AJ_EP_TAMANHO), OPC(AJ_DET_TOPO), OPC(AJ_DET_ELENCO_VISTO),
    ROT("Notas"),
      OPC(AJ_NT_IMDB), OPC(AJ_NT_TOMATES), OPC(AJ_NT_AUDIENCIA), OPC(AJ_NT_META),
      OPC(AJ_NT_METAUSER), OPC(AJ_NT_TRAKT), OPC(AJ_NT_TMDB), OPC(AJ_NT_LETTER),
      OPC(AJ_NT_MAL), OPC(AJ_NT_EBERT), OPC(AJ_NT_SCORE), OPC(AJ_NT_ORDEM), OPC(AJ_NT_EP), OPC(AJ_MDB_CHAVE),
      OPCA(AJ_MDB_LIGADO),
      OPCA(AJ_MDB_IMDB), OPCA(AJ_MDB_TRAKT), OPCA(AJ_MDB_TMDB), OPCA(AJ_MDB_TOMATES),
      OPCA(AJ_MDB_AUDIENCIA), OPCA(AJ_MDB_META), OPCA(AJ_MDB_LETTER), OPCA(AJ_MDB_MAL),
    ROT("Dados do título"),
      OPC(AJ_TMDB_LIGADO),
      OPCA(AJ_TMDB_ARTE), OPCA(AJ_TMDB_BASICO),
      OPCA(AJ_TMDB_FICHA), OPCA(AJ_TMDB_DATAS), OPCA(AJ_TMDB_ELENCO),
      OPCA(AJ_TMDB_PROD), OPCA(AJ_TMDB_REDES), OPCA(AJ_TMDB_EPS),
      OPCA(AJ_TMDB_TRAILERS), OPCA(AJ_TMDB_MAIS), OPCA(AJ_TMDB_COL), OPCA(AJ_TMDB_CW),
      OPCA(AJ_DET_META_EXT), OPCA(AJ_DET_SO_CINEMETA),
    MAIS(),

  // Cartazes e arte + Trailers numa categoria so (mockup v3, tela 01).
  SEC("Cartazes e trailers", "Cartaz em foco, de onde vem a arte e trailers", "aj_clapperboard"),
    ROT("Cartaz em foco"),
      OPC(AJ_EXPANDIR), OPC(AJ_EXPANDIR_ATRASO), OPC(AJ_MENU_CARTAZ),
      OPCA(AJ_GRAD_CLASSICO), OPCA(AJ_MURAL_TITULOS),
    ROT("Forma"),
      OPC(AJ_LARGURA_DP), OPC(AJ_RAIO_DP), OPC(AJ_PROF), OPCA(AJ_PROF_BRILHO),
    ROT("De onde vem a arte"),
      OPC(AJ_HERO_FUNDO), OPC(AJ_HERO_ARTE_DIF), OPC(AJ_POSTER_PROV), OPC(AJ_FANART_CHAVE),
      OPCA(AJ_ADDON_POSTER), OPCA(AJ_ADDON_FUNDO), OPCA(AJ_ADDON_LOGO),
      OPCA(AJ_COL_ARTE_CONTA), OPCA(AJ_POSTER_INST), OPCA(AJ_POSTER_TOKEN),
      OPCA(AJ_POSTER_EXTRA), OPCA(AJ_POSTER_CHAVE), OPCA(AJ_POSTER_MODELO),
      OPCA(AJ_POSTER_TESTAR),
    ROT("Trailers"),
      OPC(AJ_HERO_TRAILER), OPC(AJ_FOCO_TRAILER), OPC(AJ_DET_TRAILER_AUTO),
      OPC(AJ_DET_TRAILER),
      OPCA(AJ_HERO_TRAILER_ESPERA), OPCA(AJ_TRAILER_QUAL), OPCA(AJ_TRAILER_ASPECTO),
    ROT("Som e imagem"),
      OPC(AJ_HERO_TRAILER_SOM), OPC(AJ_TRAILER_FONTE),
#if defined(__EMSCRIPTEN__) || defined(NV_TPK) || (!defined(NV_ANDROID) && !defined(NV_VIDAA) && !defined(__APPLE__) && !defined(NV_LINUX_DESKTOP) && !defined(_WIN32))
      // Onde o YouTube toca o trailer dublado: iframe no .wgt, AppControl
      // no .tpk, navegador no ipk da LG. VIDAA/Android/desktop: escondido.
      OPC(AJ_TRAILER_AUDIO),
#endif
#ifdef NV_TPK
      OPCA(AJ_TRAILER_ZOOM_TPK),
#endif
      OPC(AJ_LOGO_TRAILER),
    MAIS(),

  // ---- CONTA E SISTEMA -----------------------------------------------------------
  SEC("Conta e serviços", "Perfil, sincronização, Trakt, Simkl e avisos", "aj_user-round"),
    ROT("Perfil"),
      OPC(AJ_PERFIL_ATIVO), OPC(AJ_REMEMBER_PROFILE), OPC(AJ_SYNC),
      OPC(AJ_PERFIL_PESQ), OPC(AJ_PERFIL_EDITAR), OPC(AJ_PERFIL_INFANTIL), OPC(AJ_PERFIL_LIVETV), OPC(AJ_AMIGOS_PERFIS),
      OPC(AJ_LOGIN_CODIGO, 0), OPC(AJ_SAIR),
    ROT("Trakt e Simkl"),
      OPC(AJ_TRAKT), OPC(AJ_SIMKL), OPC(AJ_SALVOS_DEST), OPC(AJ_HIST_CONTA), OPC(AJ_SOCIAL), OPC(AJ_DISCORD), OPC(AJ_DIARIO_NUVEM),
    ROT("Servidor Nuvio"), OPC(AJ_NUVIO_BACKEND_URL),
    ROT("Notificações"), OPC(AJ_ENQUETES),
    ROT("Conquistas"), OPC(AJ_CONQ_LIGADO), OPC(AJ_CONQ_AVISO), OPC(AJ_CONQ_DICAS),
    { IT_ROT, -1, "Sessão", NULL, NULL, 0 }, OPC(AJ_SESSAO_SALA, 0),

  SEC("Esta TV", "Resolução, imagens, efeitos e diagnóstico", "aj_monitor-cog"),
    OPC(AJ_CALIBRAR), OPC(AJ_LUZ_FUNDO), OPC(AJ_TEXTO_BRILHO),
    OPC(AJ_RESOLUCAO), OPCA(AJ_GPU_EFEITOS), OPC(AJ_AMPLIAR_UI), OPCA(AJ_AMPLIACAO_ALGO), OPCA(AJ_AMPLIACAO_NITIDEZ), OPCA(AJ_HDR_INTERFACE), OPCA(AJ_QUALIDADE_IMG),
    OPCA(AJ_NAV_RAPIDA), OPCA(AJ_MEDIDOR), OPC(AJ_DIAGNOSTICO), OPC(AJ_VELOCIDADE), OPC(AJ_ESPACO),
#ifdef NV_ANDROID
    OPC(AJ_TV_HOME), OPC(AJ_LIMPAR_CACHE),
#endif
    ROT("Memória"), OPCA(AJ_TEX_MB),
    MAIS(),

  SEC("Sobre e ajuda", "Guia de uso, versão, atualização e registros", "aj_info"),
    OPC(AJ_GUIA),
    OPC(AJ_NOVIDADES20), OPC(AJ_DICASCONTROLE),
    OPC(AJ_APOIAR),
    OPC(AJ_AVISO_LEGAL),
    ROT("Sense"),
      OPC(AJ_FAROL),
      OPC(AJ_FAROL_AVISOS),
      OPC(AJ_FAROL_RECOMENDAR),
      OPC(AJ_FAROL_APRENDEU),
      OPC(AJ_FAROL_ZERAR),
      OPC(AJ_FAROL_LLM_SO_ESTA_TV),
      OPC(AJ_SENSE_SEGURAR_ILHA),
      OPC(AJ_SENSE_BYOK_PROVEDOR),
      OPC(AJ_SENSE_BYOK_CHAVE),
      OPC(AJ_SENSE_BYOK_APAGAR),
    ROTS("App", ""), OPC(AJ_VERSAO_I), OPC(AJ_ATUALIZAR), OPC(AJ_UPDATE_NOTIFICATIONS),
    ROTS("Registro", "para quem faz o app"),
      OPC(AJ_VER_REGISTRO), OPC(AJ_ENVIAR_LOG), OPC(AJ_ENVIO_AUTO),
      OPC(AJ_VAITOCAR), OPC(AJ_LOG_REDE), OPC(AJ_DIAGNOSTICS_QR),
#ifdef NV_ANDROID
      OPC(AJ_BAIXAR_REGISTRO),
#endif

};
#define AJ_N_TELA (int)(sizeof TELA / sizeof *TELA)
#define AJ_MAX_SECOES 16

// Texto exibido no painel ao selecionar uma categoria. Mesma ordem dos SECs.
static const char *SECAO_AJUDA[] = {
  "Qualidade, Dolby Vision, Atmos e a escolha da fonte.",
  "Idioma da interface, preferências de áudio e legenda e idioma dos metadados.",
  "Addons e plugins, debrid e servidores pessoais.",
  "Conexão dos provedores e diagnóstico de reprodução de canais ao vivo.",
  "Estilo da home, fileiras, Continuar assistindo, barra lateral e escolha de perfil.",
  "Cor de destaque, transparência, tipografia, animações e relógio na tela.",
  "Informações visíveis, notas e fontes de dados da página de cada título.",
  "Cartaz em foco, de onde vem a arte e os trailers da home e da página do título.",
  "Perfil desta TV, sincronização, Trakt, Simkl e notificações.",
  "Recursos e diagnóstico deste aparelho.",
  "Versão instalada, atualização e envio de registros para a equipe do app.",
};

// AVANCADA = vem depois do MAIS() da propria categoria. Calculado uma vez em
// montarTela (ajustes.c); a busca e os atalhos perguntam por aqui.
static unsigned char uxAvancadaTab[AJ_N];
static void montarTela(void);
static int uxAvancada(int op) {
  montarTela();
  return op >= 0 && op < AJ_N && uxAvancadaTab[op];
}
