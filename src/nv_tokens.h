// GERADO por tools/tokens/gen-nv-tokens.py a partir das variaveis do
// componentes2.lib.pen (tools/tokens/pencil-vars.json). NAO EDITE A MAO:
// mude a variavel no canvas, reexporte o JSON e rode o gerador.
// Mapa papel -> TXT_* em docs/tokens-c.md (repo de design).
// libMd5: (nao informado no JSON)
#ifndef NV_TOKENS_H
#define NV_TOKENS_H

// Metadados da exportacao da lib
static inline const char *nv_tokens_lib_md5(void) { return ""; }

// Tipografia: tamanho (px a 1080p) e peso (100..900) por papel
#define NV_TXT_BODY_L_SIZE               22  // $txt-body-l-size
#define NV_TXT_BODY_L_STRONG_SIZE        22  // $txt-body-l-strong-size
#define NV_TXT_BODY_L_STRONG_WEIGHT      600  // $txt-body-l-strong-weight
#define NV_TXT_BODY_L_WEIGHT             500  // $txt-body-l-weight
#define NV_TXT_BODY_SIZE                 21  // $txt-body-size
#define NV_TXT_BODY_WEIGHT               400  // $txt-body-weight
#define NV_TXT_CAPTION_SIZE              16  // $txt-caption-size
#define NV_TXT_CAPTION_STRONG_SIZE       16  // $txt-caption-strong-size
#define NV_TXT_CAPTION_STRONG_WEIGHT     600  // $txt-caption-strong-weight
#define NV_TXT_CAPTION_WEIGHT            500  // $txt-caption-weight
#define NV_TXT_DISPLAY_SIZE              40  // $txt-display-size
#define NV_TXT_DISPLAY_WEIGHT            700  // $txt-display-weight
#define NV_TXT_FLOW00_CLOCK_INITIAL_SIZE 17  // $txt-flow00-clock-initial-size
#define NV_TXT_FLOW00_INITIAL_SIZE       88  // $txt-flow00-initial-size
#define NV_TXT_HERO_SIZE                 52  // $txt-hero-size
#define NV_TXT_HERO_WEIGHT               700  // $txt-hero-weight
#define NV_TXT_LABEL_S_SIZE              18  // $txt-label-s-size
#define NV_TXT_LABEL_S_WEIGHT            700  // $txt-label-s-weight
#define NV_TXT_LABEL_SIZE                22  // $txt-label-size
#define NV_TXT_LABEL_WEIGHT              600  // $txt-label-weight
#define NV_TXT_METRIC_SIZE               88  // $txt-metric-size
#define NV_TXT_METRIC_WEIGHT             700  // $txt-metric-weight
#define NV_TXT_MIN_SIZE                  14  // $txt-min-size
#define NV_TXT_MIN_WEIGHT                700  // $txt-min-weight
#define NV_TXT_NUM_SIZE                  26  // $txt-num-size
#define NV_TXT_NUM_WEIGHT                600  // $txt-num-weight
#define NV_TXT_OSK_GLYPH_SIZE            32  // $txt-osk-glyph-size
#define NV_TXT_OSK_WIDE_SIZE             28  // $txt-osk-wide-size
#define NV_TXT_ROW_FOCUS_WEIGHT          600  // $txt-row-focus-weight
#define NV_TXT_ROW_SIZE                  25  // $txt-row-size
#define NV_TXT_ROW_WEIGHT                500  // $txt-row-weight
#define NV_TXT_SECTION_SIZE              24  // $txt-section-size
#define NV_TXT_SECTION_WEIGHT            700  // $txt-section-weight
#define NV_TXT_STAT_SIZE                 44  // $txt-stat-size
#define NV_TXT_STAT_WEIGHT               800  // $txt-stat-weight
#define NV_TXT_TITLE_SIZE                28  // $txt-title-size
#define NV_TXT_TITLE_WEIGHT              700  // $txt-title-weight

// Raios (px a 1080p; NV_R_PILL = metade da altura)
#define NV_R_BADGE               8  // $r-badge
#define NV_R_CARD                16  // $r-card
#define NV_R_COMPACT             12  // $r-compact
#define NV_R_CONTAINER           24  // $r-container
#define NV_R_FLOW00_CLOCK_AVATAR 19  // $r-flow00-clock-avatar
#define NV_R_FLOW00_CW_BADGE     7  // $r-flow00-cw-badge
#define NV_R_FLOW00_DOT          3  // $r-flow00-dot
#define NV_R_FLOW00_MICRO        2  // $r-flow00-micro
#define NV_R_ISLAND              36  // $r-island
#define NV_R_ISLAND_MODAL        30  // $r-island-modal
#define NV_R_PANEL               28  // $r-panel
#define NV_R_PANEL_LG            32  // $r-panel-lg
#define NV_R_PILL                999  // $r-pill
#define NV_R_TILE                20  // $r-tile

// Espacamento (px a 1080p)
#define NV_SP_BLOCKS            24  // $sp-blocks
#define NV_SP_BUTTONS           12  // $sp-buttons
#define NV_SP_COLUMNS           40  // $sp-columns
#define NV_SP_FLOW00_CAPTION    10  // $sp-flow00-caption
#define NV_SP_FLOW00_COMPACT    20  // $sp-flow00-compact
#define NV_SP_FLOW00_HAIRLINE   2  // $sp-flow00-hairline
#define NV_SP_FLOW00_HINT       14  // $sp-flow00-hint
#define NV_SP_FLOW00_IME        64  // $sp-flow00-ime
#define NV_SP_FLOW00_INSET      32  // $sp-flow00-inset
#define NV_SP_FLOW00_MODE       5  // $sp-flow00-mode
#define NV_SP_FLOW00_PANEL      44  // $sp-flow00-panel
#define NV_SP_FLOW00_QR_COLUMNS 56  // $sp-flow00-qr-columns
#define NV_SP_FLOW00_QR_ROW     36  // $sp-flow00-qr-row
#define NV_SP_FLOW00_ROW        28  // $sp-flow00-row
#define NV_SP_FLOW00_TRACKER    30  // $sp-flow00-tracker
#define NV_SP_ICON_LABEL        4  // $sp-icon-label
#define NV_SP_IN_BADGE          8  // $sp-in-badge
#define NV_SP_ITEMS             16  // $sp-items
#define NV_SP_TV_SAFE           48  // $sp-tv-safe

// Material, foco e tempo
#define NV_BLUR_CAPSULE                 32  // $blur-capsule
#define NV_BLUR_SURFACE                 40  // $blur-surface
#define NV_BORDER_FLOW00_EMPHASIS       4  // $border-flow00-emphasis
#define NV_BORDER_FLOW00_FIELD          2  // $border-flow00-field
#define NV_BORDER_FLOW00_HAIRLINE       1  // $border-flow00-hairline
#define NV_BORDER_FLOW00_PHOTO          6  // $border-flow00-photo
#define NV_FLOW00_SPACE_ZERO            0  // $flow00-space-zero
#define NV_FOCUS_RING_W                 3  // $focus-ring-w
#define NV_FOCUS_SCALE                  1.06f  // $focus-scale
#define NV_HOLD_OK_MS                   520  // $hold-ok-ms
#define NV_LEADING_FLOW00_COPY          1.4f  // $leading-flow00-copy
#define NV_LEADING_FLOW00_NORMAL        1.35f  // $leading-flow00-normal
#define NV_LEADING_FLOW00_ROOMY         1.45f  // $leading-flow00-roomy
#define NV_LEADING_FLOW00_TIGHT         1.3f  // $leading-flow00-tight
#define NV_MOTION_AJ_FOCO_W             40  // $motion-aj-foco-w
#define NV_MOTION_AJ_PAINEL_W           18  // $motion-aj-painel-w
#define NV_MOTION_AJ_POPUP_W            20  // $motion-aj-popup-w
#define NV_MOTION_BOOT_PANEL_MS         1000  // $motion-boot-panel-ms
#define NV_MOTION_BREATHE_MS            2000  // $motion-breathe-ms
#define NV_MOTION_DWELL_MS              500  // $motion-dwell-ms
#define NV_MOTION_ENTER_DY              24  // $motion-enter-dy
#define NV_MOTION_EXIT_MS               180  // $motion-exit-ms
#define NV_MOTION_FADE_REDUCED_MS       120  // $motion-fade-reduced-ms
#define NV_MOTION_FOCUS_K               25  // $motion-focus-k
#define NV_MOTION_GLIDE_W               11.5f  // $motion-glide-w
#define NV_MOTION_ISLAND_MODAL_W        7.5f  // $motion-island-modal-w
#define NV_MOTION_ISLAND_MODAL_Z        0.8f  // $motion-island-modal-z
#define NV_MOTION_ISLAND_PILL_W         10  // $motion-island-pill-w
#define NV_MOTION_ISLAND_PILL_Z         0.72f  // $motion-island-pill-z
#define NV_MOTION_MENU_REST_MS          2000  // $motion-menu-rest-ms
#define NV_MOTION_OSD_MS                2500  // $motion-osd-ms
#define NV_MOTION_PREVIEW_WAIT_MS       1500  // $motion-preview-wait-ms
#define NV_MOTION_SETTINGS_DEPTH_MS     320  // $motion-settings-depth-ms
#define NV_MOTION_SETTINGS_SCENE_MS     220  // $motion-settings-scene-ms
#define NV_MOTION_SHAKE_PX              12  // $motion-shake-px
#define NV_MOTION_SHEET_SCALE           0.96f  // $motion-sheet-scale
#define NV_MOTION_STAGGER_LG_MS         70  // $motion-stagger-lg-ms
#define NV_MOTION_STAGGER_MS            40  // $motion-stagger-ms
#define NV_MOTION_VEIL_K                9  // $motion-veil-k
#define NV_MOTION_VEIL_SPEED_BOOT       1.6f  // $motion-veil-speed-boot
#define NV_MOTION_VEIL_SPEED_REST       0.05f  // $motion-veil-speed-rest
#define NV_MOTION_VEIL_SWEEP_W          6  // $motion-veil-sweep-w
#define NV_TRACKING_FLOW00_BADGE        0.5f  // $tracking-flow00-badge
#define NV_TRACKING_FLOW00_CODE         6  // $tracking-flow00-code
#define NV_TRACKING_FLOW00_CODE_COMPACT 4  // $tracking-flow00-code-compact
#define NV_TRACKING_FLOW00_DISPLAY      -0.6f  // $tracking-flow00-display
#define NV_TRACKING_FLOW00_HERO         -1  // $tracking-flow00-hero
#define NV_TRACKING_FLOW00_KICKER       2  // $tracking-flow00-kicker
#define NV_TRACKING_FLOW00_PAIR_CODE    5  // $tracking-flow00-pair-code

// Fonte
#define NV_FONT_UI "Inter"  // $font-ui

// Modulo Episodes Orbit
#define NV_EO_CARD_H      264  // $eo-card-h
#define NV_EO_CARD_R      16  // $eo-card-r
#define NV_EO_CARD_W      420  // $eo-card-w
#define NV_EO_KICKER_LS   3  // $eo-kicker-ls
#define NV_EO_KICKER_SIZE 15  // $eo-kicker-size
#define NV_EO_META        26  // $eo-meta
#define NV_EO_NUM_ACTIVE  64  // $eo-num-active
#define NV_EO_NUM_FAR     36  // $eo-num-far
#define NV_EO_NUM_NEAR    40  // $eo-num-near
#define NV_EO_RADIUS_PILL 40  // $eo-radius-pill
#define NV_EO_STEP_MS     650  // $eo-step-ms
#define NV_EO_TAB         28  // $eo-tab
#define NV_EO_TITLE       48  // $eo-title
#define NV_EO_TRACK_W     1728  // $eo-track-w

// Cores 0xRRGGBBAA. NV_C_ACCENT e so o padrao: o destaque real vem dos Ajustes (uAcento).
#define NV_C_AC_AMBAR                   0xFFA726FFu  // $ac-ambar
#define NV_C_AC_AZUL_ARTICO             0x4DE3FFFFu  // $ac-azul-artico
#define NV_C_AC_BRANCO                  0xFFFFFFFFu  // $ac-branco
#define NV_C_AC_CARMESIM                0xFF5252FFu  // $ac-carmesim
#define NV_C_AC_DOURADO                 0xFFD45CFFu  // $ac-dourado
#define NV_C_AC_ESMERALDA               0x66BB6AFFu  // $ac-esmeralda
#define NV_C_AC_GRAFITE                 0xF3F5F7FFu  // $ac-grafite
#define NV_C_AC_JADE                    0x7BF08DFFu  // $ac-jade
#define NV_C_AC_OCEANO                  0x42A5F5FFu  // $ac-oceano
#define NV_C_AC_OCEANO_22               0x42A5F538u  // $ac-oceano-22
#define NV_C_AC_OCEANO_35               0x42A5F559u  // $ac-oceano-35
#define NV_C_AC_OURO_ROSE               0xFFB37AFFu  // $ac-ouro-rose
#define NV_C_AC_ROSA                    0xEC407AFFu  // $ac-rosa
#define NV_C_AC_VIOLETA                 0xAB47BCFFu  // $ac-violeta
#define NV_C_ACCENT                     0xD93FB5FFu  // $accent
#define NV_C_ACCENT_BLOOM               0xD93FB52Eu  // $accent-bloom
#define NV_C_ACCENT_GLOW                0xD93FB559u  // $accent-glow
#define NV_C_ACCENT_INK                 0xFFFFFFFFu  // $accent-ink
#define NV_C_ACCENT_TITLE               0x2D7CA4FFu  // $accent-title
#define NV_C_ADDON_CYAN                 0x1B8FB8FFu  // $addon-cyan
#define NV_C_ADDON_GREEN                0x4C9A4CFFu  // $addon-green
#define NV_C_ADDON_INDIGO               0x5B6BD6FFu  // $addon-indigo
#define NV_C_ADDON_OCHRE                0xD6A23CFFu  // $addon-ochre
#define NV_C_ADDON_PURPLE               0xA35BD6FFu  // $addon-purple
#define NV_C_ADDON_SLATE                0x7A7F8CFFu  // $addon-slate
#define NV_C_ADDON_TEAL                 0x2F9E8FFFu  // $addon-teal
#define NV_C_ADDON_TERRACOTA            0xC0563CFFu  // $addon-terracota
#define NV_C_AJ_EMBLEMA_1               0x2E2E36FFu  // $aj-emblema-1
#define NV_C_AJ_EMBLEMA_2               0x1D1D23FFu  // $aj-emblema-2
#define NV_C_AJ_FOCO_CLARO_2            0xECEEF2FFu  // $aj-foco-claro-2
#define NV_C_AJ_FOCO_TINTA              0x0B0C0EFFu  // $aj-foco-tinta
#define NV_C_AJ_FUNDO_AZUL              0x162238FFu  // $aj-fundo-azul
#define NV_C_AJ_FUNDO_BASE              0x120A12FFu  // $aj-fundo-base
#define NV_C_AJ_FUNDO_ESQ               0x2A1027FFu  // $aj-fundo-esq
#define NV_C_AJ_FUNDO_MEIO              0x4A1C3EFFu  // $aj-fundo-meio
#define NV_C_AJ_FUNDO_VEU               0x0000008Cu  // $aj-fundo-veu
#define NV_C_AJ_FUNDO_VIOLETA           0x1E1538FFu  // $aj-fundo-violeta
#define NV_C_AJ_MARCA_ALLDEBRID         0xFAC333FFu  // $aj-marca-alldebrid
#define NV_C_AJ_MARCA_DISCORD           0x5865F2FFu  // $aj-marca-discord
#define NV_C_AJ_MARCA_EMBY              0x52B54BFFu  // $aj-marca-emby
#define NV_C_AJ_MARCA_JELLYFIN          0x00A4DCFFu  // $aj-marca-jellyfin
#define NV_C_AJ_MARCA_M3U               0xF0905AFFu  // $aj-marca-m3u
#define NV_C_AJ_MARCA_PLEX              0xE5A00DFFu  // $aj-marca-plex
#define NV_C_AJ_MARCA_PREMIUMIZE        0xE0565BFFu  // $aj-marca-premiumize
#define NV_C_AJ_MARCA_REALDEBRID        0x9CCB6BFFu  // $aj-marca-realdebrid
#define NV_C_AJ_MARCA_SIMKL             0xD9DDE8FFu  // $aj-marca-simkl
#define NV_C_AJ_MARCA_STALKER           0x9B8CFFFFu  // $aj-marca-stalker
#define NV_C_AJ_MARCA_TORBOX            0x04BF8AFFu  // $aj-marca-torbox
#define NV_C_AJ_MARCA_TRAKT             0xED1C24FFu  // $aj-marca-trakt
#define NV_C_AJ_MARCA_XTREAM            0x5AA9F0FFu  // $aj-marca-xtream
#define NV_C_AJ_PECA_00A4DC             0x00A4DCFFu  // $aj-peca-00a4dc
#define NV_C_AJ_PECA_00E054             0x00E054FFu  // $aj-peca-00e054
#define NV_C_AJ_PECA_01B4E4             0x01B4E4FFu  // $aj-peca-01b4e4
#define NV_C_AJ_PECA_04BF8A             0x04BF8AFFu  // $aj-peca-04bf8a
#define NV_C_AJ_PECA_0C0E14             0x0C0E14FFu  // $aj-peca-0c0e14
#define NV_C_AJ_PECA_101116             0x101116FFu  // $aj-peca-101116
#define NV_C_AJ_PECA_1276CE             0x1276CEFFu  // $aj-peca-1276ce
#define NV_C_AJ_PECA_218649             0x218649FFu  // $aj-peca-218649
#define NV_C_AJ_PECA_26272E             0x26272EFFu  // $aj-peca-26272e
#define NV_C_AJ_PECA_4284CA             0x4284CAFFu  // $aj-peca-4284ca
#define NV_C_AJ_PECA_52B54B             0x52B54BFFu  // $aj-peca-52b54b
#define NV_C_AJ_PECA_5C6270             0x5C6270FFu  // $aj-peca-5c6270
#define NV_C_AJ_PECA_85878E             0x85878EFFu  // $aj-peca-85878e
#define NV_C_AJ_PECA_8A8C93             0x8A8C93FFu  // $aj-peca-8a8c93
#define NV_C_AJ_PECA_8C7F6A             0x8C7F6AFFu  // $aj-peca-8c7f6a
#define NV_C_AJ_PECA_8FB8FF             0x8FB8FFFFu  // $aj-peca-8fb8ff
#define NV_C_AJ_PECA_9B54C8             0x9B54C8FFu  // $aj-peca-9b54c8
#define NV_C_AJ_PECA_9B8CFF             0x9B8CFFFFu  // $aj-peca-9b8cff
#define NV_C_AJ_PECA_B79CFF             0xB79CFFFFu  // $aj-peca-b79cff
#define NV_C_AJ_PECA_B85A09             0xB85A09FFu  // $aj-peca-b85a09
#define NV_C_AJ_PECA_B8D995             0xB8D995FFu  // $aj-peca-b8d995
#define NV_C_AJ_PECA_C8A24B             0xC8A24BFFu  // $aj-peca-c8a24b
#define NV_C_AJ_PECA_E8E8E8             0xE8E8E8FFu  // $aj-peca-e8e8e8
#define NV_C_AJ_PECA_ED1C24             0xED1C24FFu  // $aj-peca-ed1c24
#define NV_C_AJ_PECA_F0905A             0xF0905AFFu  // $aj-peca-f0905a
#define NV_C_AJ_PECA_F5C518             0xF5C518FFu  // $aj-peca-f5c518
#define NV_C_AJ_PECA_F7C600             0xF7C600FFu  // $aj-peca-f7c600
#define NV_C_AJ_PECA_FA320A             0xFA320AFFu  // $aj-peca-fa320a
#define NV_C_AJ_PECA_FAC333             0xFAC333FFu  // $aj-peca-fac333
#define NV_C_AJ_PECA_FFCC00             0xFFCC00FFu  // $aj-peca-ffcc00
#define NV_C_AJ_PECA_FUNDO_1            0x222228FFu  // $aj-peca-fundo-1
#define NV_C_AJ_PECA_FUNDO_2            0x131318FFu  // $aj-peca-fundo-2
#define NV_C_AJ_PECA_GRAFITE            0xA6ABB2FFu  // $aj-peca-grafite
#define NV_C_AJ_PECA_LEGENDA_AMARELA    0xFFDE30FFu  // $aj-peca-legenda-amarela
#define NV_C_AJ_PECA_LEGENDA_PRETA      0x121212FFu  // $aj-peca-legenda-preta
#define NV_C_AJ_PECA_PASTEL             0xF1BDABFFu  // $aj-peca-pastel
#define NV_C_AMBER                      0xE8A84BFFu  // $amber
#define NV_C_AV_ACCENT_0                0x5642EDFFu  // $av-accent-0
#define NV_C_AV_ACCENT_1                0x0684DBFFu  // $av-accent-1
#define NV_C_AV_ACCENT_2                0xCD3455FFu  // $av-accent-2
#define NV_C_AV_ACCENT_3                0x0C988BFFu  // $av-accent-3
#define NV_C_AV_ACCENT_4                0xE58A1EFFu  // $av-accent-4
#define NV_C_AV_HAIR_0                  0x292334FFu  // $av-hair-0
#define NV_C_AV_HAIR_1                  0x724434FFu  // $av-hair-1
#define NV_C_AV_HAIR_2                  0xE7BC78FFu  // $av-hair-2
#define NV_C_AV_HAIR_3                  0xE2DCF0FFu  // $av-hair-3
#define NV_C_AV_HAIR_4                  0x6847BBFFu  // $av-hair-4
#define NV_C_AV_SKIN_0                  0xFFDFBDFFu  // $av-skin-0
#define NV_C_AV_SKIN_1                  0xF6B185FFu  // $av-skin-1
#define NV_C_AV_SKIN_2                  0xC57B50FFu  // $av-skin-2
#define NV_C_AV_SKIN_3                  0x914F35FFu  // $av-skin-3
#define NV_C_AV_SKIN_4                  0x643527FFu  // $av-skin-4
#define NV_C_AV_STUDIO_BACK_FOCUS       0x383445FFu  // $av-studio-back-focus
#define NV_C_AV_STUDIO_BTN              0xFFFFFF0Eu  // $av-studio-btn
#define NV_C_AV_STUDIO_BTN_FG           0xE6E3EEFFu  // $av-studio-btn-fg
#define NV_C_AV_STUDIO_BTN_ON           0x484068FFu  // $av-studio-btn-on
#define NV_C_AV_STUDIO_FG               0xF6F5FCFFu  // $av-studio-fg
#define NV_C_AV_STUDIO_GLOW             0x9381FF52u  // $av-studio-glow
#define NV_C_AV_STUDIO_KICKER           0xBCB5EFFFu  // $av-studio-kicker
#define NV_C_AV_STUDIO_MUTED            0xAAA8B9FFu  // $av-studio-muted
#define NV_C_AV_STUDIO_SAVE             0x6A50E9FFu  // $av-studio-save
#define NV_C_AV_STUDIO_SAVE_FOCUS       0xFAFAFFFFu  // $av-studio-save-focus
#define NV_C_AV_STUDIO_SAVE_INK         0x171525FFu  // $av-studio-save-ink
#define NV_C_AV_STUDIO_SEP              0xFFFFFF13u  // $av-studio-sep
#define NV_C_AV_STUDIO_SWATCH_GLOW      0xD8CDFF57u  // $av-studio-swatch-glow
#define NV_C_AV_STUDIO_VEIL             0x10101788u  // $av-studio-veil
#define NV_C_AVATAR_VIOLET              0x7C5CFFFFu  // $avatar-violet
#define NV_C_BG                         0x09060DFFu  // $bg
#define NV_C_BG_NEUTRAL                 0x080809FFu  // $bg-neutral
#define NV_C_BIBLIO_CONTACT             0x000000CCu  // $biblio-contact
#define NV_C_BIBLIO_DEPTH               0x00000099u  // $biblio-depth
#define NV_C_BIBLIO_KEY                 0xFFFFFF0Au  // $biblio-key
#define NV_C_BIBLIO_LIGHT               0xFFFFFF18u  // $biblio-light
#define NV_C_BIBLIO_LOAD                0xFFFFFF18u  // $biblio-load
#define NV_C_BIBLIO_ROW_GLASS           0xFFFFFF33u  // $biblio-row-glass
#define NV_C_BIBLIO_ROW_SOLID           0x40434EFFu  // $biblio-row-solid
#define NV_C_BLUE                       0x5B9BFFFFu  // $blue
#define NV_C_CALIBRA_LAVADO             0x141517FFu  // $calibra-lavado
#define NV_C_CALIBRA_OPCAO_SOMBRA       0x0000008Cu  // $calibra-opcao-sombra
#define NV_C_CALIBRA_PAINEL_SOMBRA      0x000000A6u  // $calibra-painel-sombra
#define NV_C_CARD_SOFT                  0xFFFFFF0Du  // $card-soft
#define NV_C_CORAL                      0xE8844AFFu  // $coral
#define NV_C_CORRIDA_C_050506           0x050506FFu  // $corrida-c-050506
#define NV_C_CORRIDA_C_050508           0x050508FFu  // $corrida-c-050508
#define NV_C_CORRIDA_C_07080A           0x07080AFFu  // $corrida-c-07080a
#define NV_C_CORRIDA_C_08090A           0x08090AFFu  // $corrida-c-08090a
#define NV_C_CORRIDA_C_08090B_00        0x08090B00u  // $corrida-c-08090b-00
#define NV_C_CORRIDA_C_0A0A0D           0x0A0A0DFFu  // $corrida-c-0a0a0d
#define NV_C_CORRIDA_C_0C0D10           0x0C0D10FFu  // $corrida-c-0c0d10
#define NV_C_CORRIDA_C_161414           0x161414FFu  // $corrida-c-161414
#define NV_C_CORRIDA_C_1A0D0A           0x1A0D0AFFu  // $corrida-c-1a0d0a
#define NV_C_CORRIDA_C_E9E8E4_00        0xE9E8E400u  // $corrida-c-e9e8e4-00
#define NV_C_CORRIDA_C_F58221           0xF58221FFu  // $corrida-c-f58221
#define NV_C_CORRIDA_C_FFFFFF_00        0xFFFFFF00u  // $corrida-c-ffffff-00
#define NV_C_CTA_BROTHERS               0xD9A25EFFu  // $cta-brothers
#define NV_C_CTA_BROTHERS_GLOW          0xD9A25E66u  // $cta-brothers-glow
#define NV_C_CTA_BROTHERS_TEXT          0x1A1100FFu  // $cta-brothers-text
#define NV_C_CTA_INVITE                 0xE9D23EFFu  // $cta-invite
#define NV_C_CTA_INVITE_GLOW            0xE9D23E66u  // $cta-invite-glow
#define NV_C_CTA_INVITE_TEXT            0x1A1600FFu  // $cta-invite-text
#define NV_C_DOCK_ASSISTINDO            0x4CC38AFFu  // $dock-assistindo
#define NV_C_DOCK_ATIVO                 0xFFFFFF24u  // $dock-ativo
#define NV_C_DOCK_CAMPO_1               0xFFFFFF42u  // $dock-campo-1
#define NV_C_DOCK_CAMPO_2               0xFFFFFF2Bu  // $dock-campo-2
#define NV_C_DOCK_ESCOLHIDO             0xFFFFFF40u  // $dock-escolhido
#define NV_C_DOCK_FOLHA_1               0xFFFFFFFFu  // $dock-folha-1
#define NV_C_DOCK_FOLHA_2               0xECEDF0FFu  // $dock-folha-2
#define NV_C_DOCK_NOTA                  0xFFFFFF12u  // $dock-nota
#define NV_C_DOCK_SEGURAR               0xD5D8DEFFu  // $dock-segurar
#define NV_C_DOCK_TINTA                 0x101828FFu  // $dock-tinta
#define NV_C_DOCK_TRILHO                0xFFFFFF0Fu  // $dock-trilho
#define NV_C_DOCK_VEU                   0x080B14FFu  // $dock-veu
#define NV_C_DOCK_VIDRO                 0xFFFFFF1Cu  // $dock-vidro
#define NV_C_EO_ACCENT                  0xD93FB5FFu  // $eo-accent
#define NV_C_EO_ACCENT_GLOW             0xD93FB533u  // $eo-accent-glow
#define NV_C_EO_ACCENT_HALO             0xD93FB580u  // $eo-accent-halo
#define NV_C_EO_BG                      0x08090CFFu  // $eo-bg
#define NV_C_EO_CARD                    0x14151BFFu  // $eo-card
#define NV_C_EO_CHIP_ON                 0xFFFFFF1Fu  // $eo-chip-on
#define NV_C_EO_DONE                    0x3DD9A0FFu  // $eo-done
#define NV_C_EO_FRIEND                  0x7C5CFFFFu  // $eo-friend
#define NV_C_EO_GLASS                   0xFFFFFF0Fu  // $eo-glass
#define NV_C_EO_GLASS_STROKE            0xFFFFFF24u  // $eo-glass-stroke
#define NV_C_EO_PROGRESS_TRACK          0xFFFFFF2Eu  // $eo-progress-track
#define NV_C_EO_SUMMIT                  0xFF6B6BFFu  // $eo-summit
#define NV_C_EO_TEXT                    0xFFFFFFFFu  // $eo-text
#define NV_C_EO_TEXT_33                 0xFFFFFF33u  // $eo-text-33
#define NV_C_EO_TEXT_45                 0xFFFFFF59u  // $eo-text-45
#define NV_C_EO_TEXT_66                 0xF3F2EFA8u  // $eo-text-66
#define NV_C_EO_TEXT_88                 0xF3F2EFE0u  // $eo-text-88
#define NV_C_EO_TEXT_DIM                0xFFFFFF80u  // $eo-text-dim
#define NV_C_EO_TEXT_MUTED              0xD2CBD9FFu  // $eo-text-muted
#define NV_C_EO_TRAIL_AHEAD             0xFFFFFF59u  // $eo-trail-ahead
#define NV_C_FLOW00_FOCUS_A             0x525467FFu  // $flow00-focus-a
#define NV_C_FLOW00_FOCUS_B             0x313341FFu  // $flow00-focus-b
#define NV_C_FLOW00_HERO_SCRIM_35       0x0808095Au  // $flow00-hero-scrim-35
#define NV_C_FLOW00_HERO_SCRIM_65       0x080809A6u  // $flow00-hero-scrim-65
#define NV_C_FLOW00_HERO_SCRIM_70       0x080809B0u  // $flow00-hero-scrim-70
#define NV_C_FLOW00_HERO_SCRIM_90       0x080809E6u  // $flow00-hero-scrim-90
#define NV_C_FLOW00_HERO_SCRIM_95       0x080809F2u  // $flow00-hero-scrim-95
#define NV_C_FLOW00_HERO_SCRIM_OPEN     0x08080900u  // $flow00-hero-scrim-open
#define NV_C_FLOW00_MEDIA_LABEL_SCRIM   0x0B0B0CB3u  // $flow00-media-label-scrim
#define NV_C_FLOW00_MINI_HOME_SCRIM     0x0B0B0CE6u  // $flow00-mini-home-scrim
#define NV_C_FLOW00_PHOTO_FIXTURE_DARK  0x262A33FFu  // $flow00-photo-fixture-dark
#define NV_C_FLOW00_PHOTO_FIXTURE_LIGHT 0x5B6478FFu  // $flow00-photo-fixture-light
#define NV_C_FLOW00_PIN_MODAL           0x1B1C26F5u  // $flow00-pin-modal
#define NV_C_FLOW00_PREVIEW_SCRIM       0x0B0B0CC7u  // $flow00-preview-scrim
#define NV_C_FLOW00_PROGRESS_TRACK      0xFFFFFF40u  // $flow00-progress-track
#define NV_C_FLOW00_SHADOW              0x0000005Cu  // $flow00-shadow
#define NV_C_FLOW00_TITLE_SCRIM         0x0B0B0CE0u  // $flow00-title-scrim
#define NV_C_FLOW00_TRANSPARENT         0x00000000u  // $flow00-transparent
#define NV_C_FLOW00_VIGNETTE_EDGE       0x0B0B0CCCu  // $flow00-vignette-edge
#define NV_C_FLOW00_VIGNETTE_OPEN       0x0B0B0C00u  // $flow00-vignette-open
#define NV_C_FOCO_CLARO_AMBAR           0x8A5A00FFu  // $foco-claro-ambar
#define NV_C_FOCO_CLARO_VERDE           0x1B7F46FFu  // $foco-claro-verde
#define NV_C_FOCO_CLARO_VERMELHO        0xB3261EFFu  // $foco-claro-vermelho
#define NV_C_FOCUS_ROW_BG               0xF2F7FCFFu  // $focus-row-bg
#define NV_C_FOCUS_ROW_DETAIL           0x405267FFu  // $focus-row-detail
#define NV_C_FOCUS_ROW_INK              0x101C28FFu  // $focus-row-ink
#define NV_C_GLASS_BG                   0x0B0C0EFFu  // $glass-bg
#define NV_C_GLASS_CHIP                 0xFFFFFF14u  // $glass-chip
#define NV_C_GLASS_CTA_BASE             0x0B0D1266u  // $glass-cta-base
#define NV_C_GLASS_DIVIDER              0xFFFFFF14u  // $glass-divider
#define NV_C_GLASS_FG                   0xF3F2EFFFu  // $glass-fg
#define NV_C_GLASS_FG_2                 0xF3F2EFE0u  // $glass-fg-2
#define NV_C_GLASS_FG_3                 0xF3F2EFA8u  // $glass-fg-3
#define NV_C_GLASS_FG_32                0xF3F2EF52u  // $glass-fg-32
#define NV_C_GLASS_FG_38                0xF3F2EF61u  // $glass-fg-38
#define NV_C_GLASS_FG_4                 0xF3F2EF9Eu  // $glass-fg-4
#define NV_C_GLASS_FG_45                0xF3F2EF73u  // $glass-fg-45
#define NV_C_GLASS_FG_5                 0xF3F2EF8Cu  // $glass-fg-5
#define NV_C_GLASS_FG_55                0xF3F2EF8Cu  // $glass-fg-55
#define NV_C_GLASS_FG_6                 0xF3F2EF73u  // $glass-fg-6
#define NV_C_GLASS_FG_62                0xF3F2EF9Eu  // $glass-fg-62
#define NV_C_GLASS_FG_66                0xF3F2EFA8u  // $glass-fg-66
#define NV_C_GLASS_FG_7                 0xF3F2EF61u  // $glass-fg-7
#define NV_C_GLASS_FG_88                0xF3F2EFE0u  // $glass-fg-88
#define NV_C_GLASS_HIGHLIGHT            0xFFFFFF1Au  // $glass-highlight
#define NV_C_GLASS_INFO                 0xFFFFFF0Du  // $glass-info
#define NV_C_GLASS_ISLAND               0x0E0F12CCu  // $glass-island
#define NV_C_GLASS_KEY                  0xFFFFFF12u  // $glass-key
#define NV_C_GLASS_MODAL                0x0E0F12DBu  // $glass-modal
#define NV_C_GLASS_MUT                  0xA3A19CFFu  // $glass-mut
#define NV_C_GLASS_ROW_FOCUS            0xFFFFFF1Fu  // $glass-row-focus
#define NV_C_GLASS_SEG                  0xFFFFFF0Fu  // $glass-seg
#define NV_C_GLASS_SEG_ON               0xFFFFFF24u  // $glass-seg-on
#define NV_C_GLASS_SOLID                0x15161AFFu  // $glass-solid
#define NV_C_GLASS_TINTA                0x0D0F13FFu  // $glass-tinta
#define NV_C_GLASS_VIVID_OCHRE_STROKE   0xFFFBE080u  // $glass-vivid-ochre-stroke
#define NV_C_GLASS_VIVID_OCHRE_TEXT     0x141000FFu  // $glass-vivid-ochre-text
#define NV_C_GOLD                       0xF5B93EFFu  // $gold
#define NV_C_GREEN                      0x3DDC84FFu  // $green
#define NV_C_HERO_PURPLE                0x4B1A5AFFu  // $hero-purple
#define NV_C_HOME21_C_00000066          0x00000066u  // $home21-c-00000066
#define NV_C_HOME21_C_00000077          0x00000077u  // $home21-c-00000077
#define NV_C_HOME21_C_00000088          0x00000088u  // $home21-c-00000088
#define NV_C_HOME21_C_00000099          0x00000099u  // $home21-c-00000099
#define NV_C_HOME21_C_000000AA          0x000000AAu  // $home21-c-000000aa
#define NV_C_HOME21_C_05080FF5          0x05080FF5u  // $home21-c-05080ff5
#define NV_C_HOME21_C_050914F9          0x050914F9u  // $home21-c-050914f9
#define NV_C_HOME21_C_06080B            0x06080BFFu  // $home21-c-06080b
#define NV_C_HOME21_C_060A131F          0x060A131Fu  // $home21-c-060a131f
#define NV_C_HOME21_C_060A1359          0x060A1359u  // $home21-c-060a1359
#define NV_C_HOME21_C_060A13FC          0x060A13FCu  // $home21-c-060a13fc
#define NV_C_HOME21_C_060B142B          0x060B142Bu  // $home21-c-060b142b
#define NV_C_HOME21_C_060B1440          0x060B1440u  // $home21-c-060b1440
#define NV_C_HOME21_C_070A10FD          0x070A10FDu  // $home21-c-070a10fd
#define NV_C_HOME21_C_070A1100          0x070A1100u  // $home21-c-070a1100
#define NV_C_HOME21_C_070A1130          0x070A1130u  // $home21-c-070a1130
#define NV_C_HOME21_C_070A1140          0x070A1140u  // $home21-c-070a1140
#define NV_C_HOME21_C_070A1155          0x070A1155u  // $home21-c-070a1155
#define NV_C_HOME21_C_070A1180          0x070A1180u  // $home21-c-070a1180
#define NV_C_HOME21_C_070A11AA          0x070A11AAu  // $home21-c-070a11aa
#define NV_C_HOME21_C_070A11BF          0x070A11BFu  // $home21-c-070a11bf
#define NV_C_HOME21_C_070A11F2          0x070A11F2u  // $home21-c-070a11f2
#define NV_C_HOME21_C_070A11FF          0x070A11FFu  // $home21-c-070a11ff
#define NV_C_HOME21_C_070B1666          0x070B1666u  // $home21-c-070b1666
#define NV_C_HOME21_C_070B16C9          0x070B16C9u  // $home21-c-070b16c9
#define NV_C_HOME21_C_080B10            0x080B10FFu  // $home21-c-080b10
#define NV_C_HOME21_C_080B12            0x080B12FFu  // $home21-c-080b12
#define NV_C_HOME21_C_080B1200          0x080B1200u  // $home21-c-080b1200
#define NV_C_HOME21_C_080B1230          0x080B1230u  // $home21-c-080b1230
#define NV_C_HOME21_C_080B1240          0x080B1240u  // $home21-c-080b1240
#define NV_C_HOME21_C_080B1255          0x080B1255u  // $home21-c-080b1255
#define NV_C_HOME21_C_080B1264          0x080B1264u  // $home21-c-080b1264
#define NV_C_HOME21_C_080B1266          0x080B1266u  // $home21-c-080b1266
#define NV_C_HOME21_C_080B1274          0x080B1274u  // $home21-c-080b1274
#define NV_C_HOME21_C_080B1280          0x080B1280u  // $home21-c-080b1280
#define NV_C_HOME21_C_080B12A6          0x080B12A6u  // $home21-c-080b12a6
#define NV_C_HOME21_C_080B12A8          0x080B12A8u  // $home21-c-080b12a8
#define NV_C_HOME21_C_080B12AA          0x080B12AAu  // $home21-c-080b12aa
#define NV_C_HOME21_C_080B12B0          0x080B12B0u  // $home21-c-080b12b0
#define NV_C_HOME21_C_080B12C9          0x080B12C9u  // $home21-c-080b12c9
#define NV_C_HOME21_C_080B12CB          0x080B12CBu  // $home21-c-080b12cb
#define NV_C_HOME21_C_080B12D9          0x080B12D9u  // $home21-c-080b12d9
#define NV_C_HOME21_C_080B12E6          0x080B12E6u  // $home21-c-080b12e6
#define NV_C_HOME21_C_080B12F2          0x080B12F2u  // $home21-c-080b12f2
#define NV_C_HOME21_C_080B12F7          0x080B12F7u  // $home21-c-080b12f7
#define NV_C_HOME21_C_080D19            0x080D19FFu  // $home21-c-080d19
#define NV_C_HOME21_C_09090D            0x09090DFFu  // $home21-c-09090d
#define NV_C_HOME21_C_091020            0x091020FFu  // $home21-c-091020
#define NV_C_HOME21_C_09112100          0x09112100u  // $home21-c-09112100
#define NV_C_HOME21_C_0A0B0E            0x0A0B0EFFu  // $home21-c-0a0b0e
#define NV_C_HOME21_C_0A0D12            0x0A0D12FFu  // $home21-c-0a0d12
#define NV_C_HOME21_C_0A101F            0x0A101FFFu  // $home21-c-0a101f
#define NV_C_HOME21_C_0A101FBF          0x0A101FBFu  // $home21-c-0a101fbf
#define NV_C_HOME21_C_0B0C0F            0x0B0C0FFFu  // $home21-c-0b0c0f
#define NV_C_HOME21_C_0B0D10            0x0B0D10FFu  // $home21-c-0b0d10
#define NV_C_HOME21_C_0B0F1B            0x0B0F1BFFu  // $home21-c-0b0f1b
#define NV_C_HOME21_C_0B1120            0x0B1120FFu  // $home21-c-0b1120
#define NV_C_HOME21_C_0C101BFF          0x0C101BFFu  // $home21-c-0c101bff
#define NV_C_HOME21_C_0D0E11            0x0D0E11FFu  // $home21-c-0d0e11
#define NV_C_HOME21_C_0E0F11            0x0E0F11FFu  // $home21-c-0e0f11
#define NV_C_HOME21_C_0E1320            0x0E1320FFu  // $home21-c-0e1320
#define NV_C_HOME21_C_0F1012            0x0F1012FFu  // $home21-c-0f1012
#define NV_C_HOME21_C_101114            0x101114FFu  // $home21-c-101114
#define NV_C_HOME21_C_101216            0x101216FFu  // $home21-c-101216
#define NV_C_HOME21_C_101217FC          0x101217FCu  // $home21-c-101217fc
#define NV_C_HOME21_C_101520B0          0x101520B0u  // $home21-c-101520b0
#define NV_C_HOME21_C_101728            0x101728FFu  // $home21-c-101728
#define NV_C_HOME21_C_101828            0x101828FFu  // $home21-c-101828
#define NV_C_HOME21_C_111D32            0x111D32FFu  // $home21-c-111d32
#define NV_C_HOME21_C_121316            0x121316FFu  // $home21-c-121316
#define NV_C_HOME21_C_12192600          0x12192600u  // $home21-c-12192600
#define NV_C_HOME21_C_121926EE          0x121926EEu  // $home21-c-121926ee
#define NV_C_HOME21_C_121926FF          0x121926FFu  // $home21-c-121926ff
#define NV_C_HOME21_C_131417            0x131417FFu  // $home21-c-131417
#define NV_C_HOME21_C_131519            0x131519FFu  // $home21-c-131519
#define NV_C_HOME21_C_14161A            0x14161AFFu  // $home21-c-14161a
#define NV_C_HOME21_C_14171D            0x14171DFFu  // $home21-c-14171d
#define NV_C_HOME21_C_14171DFB          0x14171DFBu  // $home21-c-14171dfb
#define NV_C_HOME21_C_141B2BF2          0x141B2BF2u  // $home21-c-141b2bf2
#define NV_C_HOME21_C_161C29            0x161C29FFu  // $home21-c-161c29
#define NV_C_HOME21_C_171A1F            0x171A1FFFu  // $home21-c-171a1f
#define NV_C_HOME21_C_171B23            0x171B23FFu  // $home21-c-171b23
#define NV_C_HOME21_C_181A20            0x181A20FFu  // $home21-c-181a20
#define NV_C_HOME21_C_191A1E            0x191A1EFFu  // $home21-c-191a1e
#define NV_C_HOME21_C_1A1A1F            0x1A1A1FFFu  // $home21-c-1a1a1f
#define NV_C_HOME21_C_1A1B1F            0x1A1B1FFFu  // $home21-c-1a1b1f
#define NV_C_HOME21_C_1A2338            0x1A2338FFu  // $home21-c-1a2338
#define NV_C_HOME21_C_1A2647            0x1A2647FFu  // $home21-c-1a2647
#define NV_C_HOME21_C_1B2029            0x1B2029FFu  // $home21-c-1b2029
#define NV_C_HOME21_C_1B223A            0x1B223AFFu  // $home21-c-1b223a
#define NV_C_HOME21_C_1B2A40F2          0x1B2A40F2u  // $home21-c-1b2a40f2
#define NV_C_HOME21_C_1C2129FA          0x1C2129FAu  // $home21-c-1c2129fa
#define NV_C_HOME21_C_1C222E            0x1C222EFFu  // $home21-c-1c222e
#define NV_C_HOME21_C_1C2236            0x1C2236FFu  // $home21-c-1c2236
#define NV_C_HOME21_C_1C263B            0x1C263BFFu  // $home21-c-1c263b
#define NV_C_HOME21_C_1C4433            0x1C4433FFu  // $home21-c-1c4433
#define NV_C_HOME21_C_1D2534            0x1D2534FFu  // $home21-c-1d2534
#define NV_C_HOME21_C_1D2840            0x1D2840FFu  // $home21-c-1d2840
#define NV_C_HOME21_C_1D2B43            0x1D2B43FFu  // $home21-c-1d2b43
#define NV_C_HOME21_C_1E273C            0x1E273CFFu  // $home21-c-1e273c
#define NV_C_HOME21_C_1F293D            0x1F293DFFu  // $home21-c-1f293d
#define NV_C_HOME21_C_202023            0x202023FFu  // $home21-c-202023
#define NV_C_HOME21_C_202839FF          0x202839FFu  // $home21-c-202839ff
#define NV_C_HOME21_C_212429            0x212429FFu  // $home21-c-212429
#define NV_C_HOME21_C_212636            0x212636FFu  // $home21-c-212636
#define NV_C_HOME21_C_222B3D            0x222B3DFFu  // $home21-c-222b3d
#define NV_C_HOME21_C_223545            0x223545FFu  // $home21-c-223545
#define NV_C_HOME21_C_24252B            0x24252BFFu  // $home21-c-24252b
#define NV_C_HOME21_C_24262B            0x24262BFFu  // $home21-c-24262b
#define NV_C_HOME21_C_283345            0x283345FFu  // $home21-c-283345
#define NV_C_HOME21_C_29251F            0x29251FFFu  // $home21-c-29251f
#define NV_C_HOME21_C_292B33            0x292B33FFu  // $home21-c-292b33
#define NV_C_HOME21_C_292E38            0x292E38FFu  // $home21-c-292e38
#define NV_C_HOME21_C_2A2F3D            0x2A2F3DFFu  // $home21-c-2a2f3d
#define NV_C_HOME21_C_2A3142            0x2A3142FFu  // $home21-c-2a3142
#define NV_C_HOME21_C_2B1F28            0x2B1F28FFu  // $home21-c-2b1f28
#define NV_C_HOME21_C_2C3649            0x2C3649FFu  // $home21-c-2c3649
#define NV_C_HOME21_C_2C3853            0x2C3853FFu  // $home21-c-2c3853
#define NV_C_HOME21_C_2C3956            0x2C3956FFu  // $home21-c-2c3956
#define NV_C_HOME21_C_2D3853            0x2D3853FFu  // $home21-c-2d3853
#define NV_C_HOME21_C_2E3038            0x2E3038FFu  // $home21-c-2e3038
#define NV_C_HOME21_C_2E333B            0x2E333BFFu  // $home21-c-2e333b
#define NV_C_HOME21_C_2F3C61            0x2F3C61FFu  // $home21-c-2f3c61
#define NV_C_HOME21_C_2FE0A5            0x2FE0A5FFu  // $home21-c-2fe0a5
#define NV_C_HOME21_C_303237            0x303237FFu  // $home21-c-303237
#define NV_C_HOME21_C_30323A            0x30323AFFu  // $home21-c-30323a
#define NV_C_HOME21_C_304264            0x304264FFu  // $home21-c-304264
#define NV_C_HOME21_C_30456F            0x30456FFFu  // $home21-c-30456f
#define NV_C_HOME21_C_323339            0x323339FFu  // $home21-c-323339
#define NV_C_HOME21_C_334057            0x334057FFu  // $home21-c-334057
#define NV_C_HOME21_C_393D47            0x393D47FFu  // $home21-c-393d47
#define NV_C_HOME21_C_3A2412            0x3A2412FFu  // $home21-c-3a2412
#define NV_C_HOME21_C_3A4056            0x3A4056FFu  // $home21-c-3a4056
#define NV_C_HOME21_C_3A4E7C            0x3A4E7CFFu  // $home21-c-3a4e7c
#define NV_C_HOME21_C_3C3075            0x3C3075FFu  // $home21-c-3c3075
#define NV_C_HOME21_C_41434D            0x41434DFFu  // $home21-c-41434d
#define NV_C_HOME21_C_425586            0x425586FFu  // $home21-c-425586
#define NV_C_HOME21_C_4CD973            0x4CD973FFu  // $home21-c-4cd973
#define NV_C_HOME21_C_514987            0x514987FFu  // $home21-c-514987
#define NV_C_HOME21_C_539AC1            0x539AC1FFu  // $home21-c-539ac1
#define NV_C_HOME21_C_5A3A16            0x5A3A16FFu  // $home21-c-5a3a16
#define NV_C_HOME21_C_5A6476            0x5A6476FFu  // $home21-c-5a6476
#define NV_C_HOME21_C_5C80F2            0x5C80F2FFu  // $home21-c-5c80f2
#define NV_C_HOME21_C_5FD3B0            0x5FD3B0FFu  // $home21-c-5fd3b0
#define NV_C_HOME21_C_60769E            0x60769EFFu  // $home21-c-60769e
#define NV_C_HOME21_C_62656D            0x62656DFFu  // $home21-c-62656d
#define NV_C_HOME21_C_65718C            0x65718CFFu  // $home21-c-65718c
#define NV_C_HOME21_C_6B2A2E            0x6B2A2EFFu  // $home21-c-6b2a2e
#define NV_C_HOME21_C_738AFF            0x738AFFFFu  // $home21-c-738aff
#define NV_C_HOME21_C_76E0C8            0x76E0C8FFu  // $home21-c-76e0c8
#define NV_C_HOME21_C_80807D            0x80807DFFu  // $home21-c-80807d
#define NV_C_HOME21_C_85C8F4            0x85C8F4FFu  // $home21-c-85c8f4
#define NV_C_HOME21_C_8994A6FF          0x8994A6FFu  // $home21-c-8994a6ff
#define NV_C_HOME21_C_8A96AE            0x8A96AEFFu  // $home21-c-8a96ae
#define NV_C_HOME21_C_8C73FF            0x8C73FFFFu  // $home21-c-8c73ff
#define NV_C_HOME21_C_8C919E            0x8C919EFFu  // $home21-c-8c919e
#define NV_C_HOME21_C_8FA6CC            0x8FA6CCFFu  // $home21-c-8fa6cc
#define NV_C_HOME21_C_8FB0F0            0x8FB0F0FFu  // $home21-c-8fb0f0
#define NV_C_HOME21_C_8FB0FF            0x8FB0FFFFu  // $home21-c-8fb0ff
#define NV_C_HOME21_C_8FEBC0            0x8FEBC0FFu  // $home21-c-8febc0
#define NV_C_HOME21_C_9BB8FF            0x9BB8FFFFu  // $home21-c-9bb8ff
#define NV_C_HOME21_C_9FB2FF            0x9FB2FFFFu  // $home21-c-9fb2ff
#define NV_C_HOME21_C_A4BBFF            0xA4BBFFFFu  // $home21-c-a4bbff
#define NV_C_HOME21_C_A6BEFF            0xA6BEFFFFu  // $home21-c-a6beff
#define NV_C_HOME21_C_A7BBF7            0xA7BBF7FFu  // $home21-c-a7bbf7
#define NV_C_HOME21_C_A8C3FF            0xA8C3FFFFu  // $home21-c-a8c3ff
#define NV_C_HOME21_C_A8DBFF            0xA8DBFFFFu  // $home21-c-a8dbff
#define NV_C_HOME21_C_AAB1BC            0xAAB1BCFFu  // $home21-c-aab1bc
#define NV_C_HOME21_C_ABC5FF            0xABC5FFFFu  // $home21-c-abc5ff
#define NV_C_HOME21_C_AEB9CC            0xAEB9CCFFu  // $home21-c-aeb9cc
#define NV_C_HOME21_C_B5CBFF            0xB5CBFFFFu  // $home21-c-b5cbff
#define NV_C_HOME21_C_B79AFF            0xB79AFFFFu  // $home21-c-b79aff
#define NV_C_HOME21_C_B8CCFF            0xB8CCFFFFu  // $home21-c-b8ccff
#define NV_C_HOME21_C_BCC5D3FF          0xBCC5D3FFu  // $home21-c-bcc5d3ff
#define NV_C_HOME21_C_BDD0FF            0xBDD0FFFFu  // $home21-c-bdd0ff
#define NV_C_HOME21_C_BDD0FF33          0xBDD0FF33u  // $home21-c-bdd0ff33
#define NV_C_HOME21_C_BDD0FFFF          0xBDD0FFFFu  // $home21-c-bdd0ffff
#define NV_C_HOME21_C_BDD4FF            0xBDD4FFFFu  // $home21-c-bdd4ff
#define NV_C_HOME21_C_C7D6F5            0xC7D6F5FFu  // $home21-c-c7d6f5
#define NV_C_HOME21_C_C9D6FF            0xC9D6FFFFu  // $home21-c-c9d6ff
#define NV_C_HOME21_C_CCD9F2            0xCCD9F2FFu  // $home21-c-ccd9f2
#define NV_C_HOME21_C_CED4DE            0xCED4DEFFu  // $home21-c-ced4de
#define NV_C_HOME21_C_D0DDF8            0xD0DDF8FFu  // $home21-c-d0ddf8
#define NV_C_HOME21_C_D0DDFFFF          0xD0DDFFFFu  // $home21-c-d0ddffff
#define NV_C_HOME21_C_D2D4DA            0xD2D4DAFFu  // $home21-c-d2d4da
#define NV_C_HOME21_C_DBDDE0            0xDBDDE0FFu  // $home21-c-dbdde0
#define NV_C_HOME21_C_DCE4F6            0xDCE4F6FFu  // $home21-c-dce4f6
#define NV_C_HOME21_C_E1E4ED            0xE1E4EDFFu  // $home21-c-e1e4ed
#define NV_C_HOME21_C_E1E5EF            0xE1E5EFFFu  // $home21-c-e1e5ef
#define NV_C_HOME21_C_E5484D            0xE5484DFFu  // $home21-c-e5484d
#define NV_C_HOME21_C_E5EDFF            0xE5EDFFFFu  // $home21-c-e5edff
#define NV_C_HOME21_C_EBEDF2            0xEBEDF2FFu  // $home21-c-ebedf2
#define NV_C_HOME21_C_EBEDF5            0xEBEDF5FFu  // $home21-c-ebedf5
#define NV_C_HOME21_C_EEF4FF            0xEEF4FFFFu  // $home21-c-eef4ff
#define NV_C_HOME21_C_F0B860            0xF0B860FFu  // $home21-c-f0b860
#define NV_C_HOME21_C_F0F5FF            0xF0F5FFFFu  // $home21-c-f0f5ff
#define NV_C_HOME21_C_F2F2F0            0xF2F2F0FFu  // $home21-c-f2f2f0
#define NV_C_HOME21_C_F2F5FF            0xF2F5FFFFu  // $home21-c-f2f5ff
#define NV_C_HOME21_C_F2F6FF            0xF2F6FFFFu  // $home21-c-f2f6ff
#define NV_C_HOME21_C_F3C27A            0xF3C27AFFu  // $home21-c-f3c27a
#define NV_C_HOME21_C_F3F6FFFF          0xF3F6FFFFu  // $home21-c-f3f6ffff
#define NV_C_HOME21_C_F4F5F7FF          0xF4F5F7FFu  // $home21-c-f4f5f7ff
#define NV_C_HOME21_C_F4F7FF            0xF4F7FFFFu  // $home21-c-f4f7ff
#define NV_C_HOME21_C_F5A3A3            0xF5A3A3FFu  // $home21-c-f5a3a3
#define NV_C_HOME21_C_F5F5F2            0xF5F5F2FFu  // $home21-c-f5f5f2
#define NV_C_HOME21_C_F5F8FF            0xF5F8FFFFu  // $home21-c-f5f8ff
#define NV_C_HOME21_C_F5FAFF            0xF5FAFFFFu  // $home21-c-f5faff
#define NV_C_HOME21_C_F6F6FA            0xF6F6FAFFu  // $home21-c-f6f6fa
#define NV_C_HOME21_C_F6F8FF            0xF6F8FFFFu  // $home21-c-f6f8ff
#define NV_C_HOME21_C_F8FAFF            0xF8FAFFFFu  // $home21-c-f8faff
#define NV_C_HOME21_C_FF6B6E            0xFF6B6EFFu  // $home21-c-ff6b6e
#define NV_C_HOME21_C_FFBE73            0xFFBE73FFu  // $home21-c-ffbe73
#define NV_C_HOME21_C_FFC379            0xFFC379FFu  // $home21-c-ffc379
#define NV_C_HOME21_C_FFFFFF16          0xFFFFFF16u  // $home21-c-ffffff16
#define NV_C_HOME21_C_FFFFFF1C          0xFFFFFF1Cu  // $home21-c-ffffff1c
#define NV_C_HOME21_C_FFFFFF21          0xFFFFFF21u  // $home21-c-ffffff21
#define NV_C_HOME21_C_FFFFFF2B          0xFFFFFF2Bu  // $home21-c-ffffff2b
#define NV_C_HOME21_C_FFFFFF30          0xFFFFFF30u  // $home21-c-ffffff30
#define NV_C_HOME21_C_FFFFFF55          0xFFFFFF55u  // $home21-c-ffffff55
#define NV_C_HOME21_C_FFFFFFBA          0xFFFFFFBAu  // $home21-c-ffffffba
#define NV_C_HOME21_C_FFFFFFFF          0xFFFFFFFFu  // $home21-c-ffffffff
#define NV_C_ISLAND_SOLID_FILL          0x1F1F1FEBu  // $island-solid-fill
#define NV_C_ISLAND_SOLID_FILL_MODAL    0x141414F2u  // $island-solid-fill-modal
#define NV_C_ISLAND_SOLID_STROKE        0xFFFFFF16u  // $island-solid-stroke
#define NV_C_MINT                       0x3DD9A0FFu  // $mint
#define NV_C_OSK_FOCUS_INK              0x18151AFFu  // $osk-focus-ink
#define NV_C_OSK_FOCUS_PAPER            0xF8F6F8FFu  // $osk-focus-paper
#define NV_C_P8_CINEMA_FILL             0xFFAF82FFu  // $p8-cinema-fill
#define NV_C_P8_CINEMA_KICKER           0xFFDBB9FFu  // $p8-cinema-kicker
#define NV_C_P8_CINEMA_SCRIM_B          0x0A090CC9u  // $p8-cinema-scrim-b
#define NV_C_P8_CINEMA_SCRIM_L          0x100C0BDBu  // $p8-cinema-scrim-l
#define NV_C_P8_CINEMA_SCRIM_R          0x100B0860u  // $p8-cinema-scrim-r
#define NV_C_P8_DUST                    0xFFF8EFFFu  // $p8-dust
#define NV_C_P8_HALO_CYAN               0x76D6E6FFu  // $p8-halo-cyan
#define NV_C_P8_HALO_VIOLET             0xB397FAFFu  // $p8-halo-violet
#define NV_C_P8_HALO_WARM               0xFFAE74FFu  // $p8-halo-warm
#define NV_C_P8_KICKER                  0xFFFFFF88u  // $p8-kicker
#define NV_C_P8_LOGO_GLOW               0x5465FC3Du  // $p8-logo-glow
#define NV_C_P8_MANAGE_BG               0x171416BAu  // $p8-manage-bg
#define NV_C_P8_MANAGE_FG               0xD4D0DAFFu  // $p8-manage-fg
#define NV_C_P8_MANAGE_FOCUS_B          0xE5E7F1FFu  // $p8-manage-focus-b
#define NV_C_P8_MANAGE_GLOW             0xCEDBFF33u  // $p8-manage-glow
#define NV_C_P8_MANAGE_INK              0x141521FFu  // $p8-manage-ink
#define NV_C_P8_NAME_REST               0xC1BDC9FFu  // $p8-name-rest
#define NV_C_P8_PIN_FG                  0xD2CFD9FFu  // $p8-pin-fg
#define NV_C_P8_SUBTITLE                0xD1CDD5FFu  // $p8-subtitle
#define NV_C_P8_VEIL_BASE               0x070911FFu  // $p8-veil-base
#define NV_C_P8_VEIL_BURST              0x6492FFFFu  // $p8-veil-burst
#define NV_C_P8_VEIL_INIT               0x4A74D9FFu  // $p8-veil-init
#define NV_C_P8_VEIL_PAL_0              0xDE734AFFu  // $p8-veil-pal-0
#define NV_C_P8_VEIL_PAL_1              0x31AEC0FFu  // $p8-veil-pal-1
#define NV_C_P8_VEIL_PAL_2              0x936FD9FFu  // $p8-veil-pal-2
#define NV_C_P8_VEIL_PAL_3              0x5F8CDBFFu  // $p8-veil-pal-3
#define NV_C_P8_VEIL_PAL_4              0xEBB05FFFu  // $p8-veil-pal-4
#define NV_C_P8_VEIL_SKY                0x5A6BAFFFu  // $p8-veil-sky
#define NV_C_PANEL                      0x141415FFu  // $panel
#define NV_C_PN_FOCO_APERTO             0xDDE0E6FFu  // $pn-foco-aperto
#define NV_C_PN_FOCO_PE                 0xECEEF2FFu  // $pn-foco-pe
#define NV_C_PN_SOMBRA_JUSTA            0x0000004Du  // $pn-sombra-justa
#define NV_C_PN_SOMBRA_LARGA            0x0000006Bu  // $pn-sombra-larga
#define NV_C_PN_TINTA_2                 0x0B0C0EB8u  // $pn-tinta-2
#define NV_C_PRESSURE_CRIT              0xE5534BFFu  // $pressure-crit
#define NV_C_PRESSURE_OK                0x4CC38AFFu  // $pressure-ok
#define NV_C_PRESSURE_WARN              0xE8B84AFFu  // $pressure-warn
#define NV_C_PROFILE_1                  0x7C5CFFFFu  // $profile-1
#define NV_C_PROFILE_2                  0xE0565BFFu  // $profile-2
#define NV_C_PROFILE_3                  0x00A88FFFu  // $profile-3
#define NV_C_PROFILE_4                  0xF0A030FFu  // $profile-4
#define NV_C_PROFILE_5                  0x3D8BFFFFu  // $profile-5
#define NV_C_PROFILE_6                  0xE05AA0FFu  // $profile-6
#define NV_C_PROFILE_PICKER_1           0x1E88E5FFu  // $profile-picker-1
#define NV_C_PROFILE_PICKER_10          0xD81B60FFu  // $profile-picker-10
#define NV_C_PROFILE_PICKER_11          0x00897BFFu  // $profile-picker-11
#define NV_C_PROFILE_PICKER_12          0x5E35B1FFu  // $profile-picker-12
#define NV_C_PROFILE_PICKER_13          0x7CB342FFu  // $profile-picker-13
#define NV_C_PROFILE_PICKER_14          0x039BE5FFu  // $profile-picker-14
#define NV_C_PROFILE_PICKER_15          0xFFB300FFu  // $profile-picker-15
#define NV_C_PROFILE_PICKER_16          0x6D4C41FFu  // $profile-picker-16
#define NV_C_PROFILE_PICKER_2           0xE53935FFu  // $profile-picker-2
#define NV_C_PROFILE_PICKER_3           0x43A047FFu  // $profile-picker-3
#define NV_C_PROFILE_PICKER_4           0xFB8C00FFu  // $profile-picker-4
#define NV_C_PROFILE_PICKER_5           0x8E24AAFFu  // $profile-picker-5
#define NV_C_PROFILE_PICKER_6           0x00ACC1FFu  // $profile-picker-6
#define NV_C_PROFILE_PICKER_7           0xF4511EFFu  // $profile-picker-7
#define NV_C_PROFILE_PICKER_8           0x3949ABFFu  // $profile-picker-8
#define NV_C_PROFILE_PICKER_9           0xC0CA33FFu  // $profile-picker-9
#define NV_C_QR_INK                     0x0B0B0CFFu  // $qr-ink
#define NV_C_QR_PAPER                   0xFFFFFFFFu  // $qr-paper
#define NV_C_REACTION_HEART             0xF34468FFu  // $reaction-heart
#define NV_C_ROSE                       0xC0506AFFu  // $rose
#define NV_C_SENSE_ANOTADO              0xB6C5FFFFu  // $sense-anotado
#define NV_C_SENSE_ATENCAO              0xF0B05EFFu  // $sense-atencao
#define NV_C_SENSE_BLOCO                0x15171DFFu  // $sense-bloco
#define NV_C_SENSE_BLUE                 0x3D7BFFFFu  // $sense-blue
#define NV_C_SENSE_BOTAO                0xFFFFFF1Fu  // $sense-botao
#define NV_C_SENSE_BOTAO_ICONE          0xFFFFFFD0u  // $sense-botao-icone
#define NV_C_SENSE_BOTAO_SETA           0xFFFFFFA6u  // $sense-botao-seta
#define NV_C_SENSE_BRANCO_08            0xFFFFFF14u  // $sense-branco-08
#define NV_C_SENSE_BRANCO_11            0xFFFFFF1Cu  // $sense-branco-11
#define NV_C_SENSE_BRANCO_12            0xFFFFFF1Fu  // $sense-branco-12
#define NV_C_SENSE_BRANCO_14            0xFFFFFF24u  // $sense-branco-14
#define NV_C_SENSE_BRANCO_17            0xFFFFFF2Bu  // $sense-branco-17
#define NV_C_SENSE_BRANCO_18            0xFFFFFF2Eu  // $sense-branco-18
#define NV_C_SENSE_BRANCO_20            0xFFFFFF33u  // $sense-branco-20
#define NV_C_SENSE_BRANCO_24            0xFFFFFF3Du  // $sense-branco-24
#define NV_C_SENSE_BRANCO_25            0xFFFFFF40u  // $sense-branco-25
#define NV_C_SENSE_CAMPO_1              0x2B5CB8FFu  // $sense-campo-1
#define NV_C_SENSE_CAMPO_2              0x244491FFu  // $sense-campo-2
#define NV_C_SENSE_CAMPO_3              0x1D2C62FFu  // $sense-campo-3
#define NV_C_SENSE_CAMPO_4              0x1B2350FFu  // $sense-campo-4
#define NV_C_SENSE_CAMPO_FUNDO          0x0B1120FFu  // $sense-campo-fundo
#define NV_C_SENSE_CAMPO_LUZ            0xFFFFFF17u  // $sense-campo-luz
#define NV_C_SENSE_CARD_SOMBRA          0x000000B3u  // $sense-card-sombra
#define NV_C_SENSE_CYAN                 0x12F2FFFFu  // $sense-cyan
#define NV_C_SENSE_DURACAO              0xAEBBF08Cu  // $sense-duracao
#define NV_C_SENSE_EPISODIO             0x232842F2u  // $sense-episodio
#define NV_C_SENSE_FAIXA                0x0D0F16D9u  // $sense-faixa
#define NV_C_SENSE_GELO                 0xCFDCFFFFu  // $sense-gelo
#define NV_C_SENSE_LINHA                0x14161BFFu  // $sense-linha
#define NV_C_SENSE_LINHA_FOCO           0x1E212FFFu  // $sense-linha-foco
#define NV_C_SENSE_MAGENTA              0xE24DFFFFu  // $sense-magenta
#define NV_C_SENSE_MOTIVO               0x17191FFFu  // $sense-motivo
#define NV_C_SENSE_MOTIVO_FOCO          0x22263AFFu  // $sense-motivo-foco
#define NV_C_SENSE_NOITE                0x07080BFFu  // $sense-noite
#define NV_C_SENSE_NOITE_00             0x07080B00u  // $sense-noite-00
#define NV_C_SENSE_NOITE_04             0x07080B0Au  // $sense-noite-04
#define NV_C_SENSE_NOITE_19             0x07080B30u  // $sense-noite-19
#define NV_C_SENSE_NOITE_38             0x07080B60u  // $sense-noite-38
#define NV_C_SENSE_NOITE_66             0x07080BA8u  // $sense-noite-66
#define NV_C_SENSE_NOITE_92             0x07080BEBu  // $sense-noite-92
#define NV_C_SENSE_PAGINA               0x08090CFFu  // $sense-pagina
#define NV_C_SENSE_PORTA                0x17191FFFu  // $sense-porta
#define NV_C_SENSE_SELO                 0x0B0D16FFu  // $sense-selo
#define NV_C_SENSE_SEM_FOTO             0x1B1E2BFFu  // $sense-sem-foto
#define NV_C_SENSE_VEU                  0x050608FFu  // $sense-veu
#define NV_C_SENSE_VIOLET               0x8A3BFFFFu  // $sense-violet
#define NV_C_SKY                        0x5AA9F0FFu  // $sky
#define NV_C_SOLID_CHIP                 0x24262CFFu  // $solid-chip
#define NV_C_SOLID_INFO                 0x1B1C21FFu  // $solid-info
#define NV_C_SOLID_KEY                  0x202127FFu  // $solid-key
#define NV_C_SOLID_LOBBY_BG             0x181A1FFFu  // $solid-lobby-bg
#define NV_C_SOLID_ROW_FOCUS            0x2B2D34FFu  // $solid-row-focus
#define NV_C_SOLID_SEG                  0x1D1E23FFu  // $solid-seg
#define NV_C_SOLID_SEG_ON               0x34363EFFu  // $solid-seg-on
#define NV_C_SOLID_SHEET_BG             0x121316FFu  // $solid-sheet-bg
#define NV_C_STATUS_GREEN               0x66DB8FFFu  // $status-green
#define NV_C_STATUS_RED                 0xEE4D4DFFu  // $status-red
#define NV_C_STATUS_RED_TINT            0xEE4D4D1Fu  // $status-red-tint
#define NV_C_STATUS_YELLOW              0xF5C84CFFu  // $status-yellow
#define NV_C_STROKE_SOFT                0xFFFFFF24u  // $stroke-soft
#define NV_C_SURFACE                    0xFFFFFF14u  // $surface
#define NV_C_SURFACE_ACTIVE             0xFFFFFF2Eu  // $surface-active
#define NV_C_TEXT_DIM                   0xFFFFFF80u  // $text-dim
#define NV_C_TEXT_MUTED                 0xFFFFFF99u  // $text-muted
#define NV_C_TEXT_PRIMARY               0xFFFFFFFFu  // $text-primary
#define NV_C_TEXT_SECONDARY             0xD2CBD9FFu  // $text-secondary
#define NV_C_TRILHO_OPCAO_SOMBRA        0x00000073u  // $trilho-opcao-sombra
#define NV_C_TRILHO_VEU_LATERAL         0x000000E6u  // $trilho-veu-lateral
#define NV_C_V3_AC                      0xEDC137FFu  // $v3-ac
#define NV_C_V3_BG                      0x0E0E11FFu  // $v3-bg
#define NV_C_V3_ERRO                    0xFF5A52FFu  // $v3-erro
#define NV_C_V3_FG                      0xF5F4F1FFu  // $v3-fg
#define NV_C_V3_FG2                     0xB9B8B4FFu  // $v3-fg2
#define NV_C_V3_FG3                     0x7B7A76FFu  // $v3-fg3
#define NV_C_V3_IRIS                    0x8E9CFFFFu  // $v3-iris
#define NV_C_V3_LINE                    0x2A2A30FFu  // $v3-line
#define NV_C_V3_OK                      0x4CC38AFFu  // $v3-ok
#define NV_C_V3_PANEL                   0x16161AFFu  // $v3-panel
#define NV_C_V3_PANEL_2                 0x1C1C21FFu  // $v3-panel-2
#define NV_C_VEU_MOMENTO_VIDRO          0x00000099u  // $veu-momento-vidro
#define NV_C_VEU_PERGUNTA_VIDRO         0x00000073u  // $veu-pergunta-vidro
#define NV_C_VEU_TELA_SOLIDO            0x0000006Bu  // $veu-tela-solido
#define NV_C_VEU_TELA_VIDRO             0x0000004Du  // $veu-tela-vidro

// Tabela estatica de materiais (Vidro + Solido) derivada de pencil-vars.json.
// vidro_densidade vem do alfa: (vidro_cor & 255u) / 255.0f.
// 0u em vidro_borda ou solido_borda indica contorno desligado (sem aro).
typedef enum {
  NV_MAT_CHROME = 0,
  NV_MAT_ILHA = 1,
  NV_MAT_MODAL = 2,
  NV_MAT_PAINEL = 3,
  NV_MAT_CHIP = 4,
  NV_MAT_BOTAO = 5,
  NV_MAT_COUNT = 6
} NvMaterialId;

typedef struct {
  NvMaterialId id;
  const char *nome;
  unsigned vidro_cor;
  float vidro_densidade;
  int vidro_desfoque;
  unsigned vidro_borda;
  unsigned solido_cor;
  unsigned solido_borda;
} NvMaterialSpec;

static inline const NvMaterialSpec *nv_material_spec(NvMaterialId id) {
  static const NvMaterialSpec tabela[NV_MAT_COUNT] = {
    /* chrome: vidro=$glass-island blur=$blur-capsule solido=$solid-info */
    {
      NV_MAT_CHROME, "chrome",
      NV_C_GLASS_ISLAND, ((float)(NV_C_GLASS_ISLAND & 255u) / 255.0f), NV_BLUR_CAPSULE, 0u,
      NV_C_SOLID_INFO, 0u
    },
    /* ilha: vidro=$glass-island blur=$blur-capsule solido=$island-solid-fill */
    {
      NV_MAT_ILHA, "ilha",
      NV_C_GLASS_ISLAND, ((float)(NV_C_GLASS_ISLAND & 255u) / 255.0f), NV_BLUR_CAPSULE, 0u,
      NV_C_ISLAND_SOLID_FILL, 0u
    },
    /* modal: vidro=$glass-modal blur=$blur-surface solido=$island-solid-fill-modal */
    {
      NV_MAT_MODAL, "modal",
      NV_C_GLASS_MODAL, ((float)(NV_C_GLASS_MODAL & 255u) / 255.0f), NV_BLUR_SURFACE, 0u,
      NV_C_ISLAND_SOLID_FILL_MODAL, 0u
    },
    /* painel: vidro=$glass-island blur=$blur-surface solido=$solid-info */
    {
      NV_MAT_PAINEL, "painel",
      NV_C_GLASS_ISLAND, ((float)(NV_C_GLASS_ISLAND & 255u) / 255.0f), NV_BLUR_SURFACE, 0u,
      NV_C_SOLID_INFO, 0u
    },
    /* chip: vidro=$glass-chip blur=$blur-capsule solido=$solid-chip */
    {
      NV_MAT_CHIP, "chip",
      NV_C_GLASS_CHIP, ((float)(NV_C_GLASS_CHIP & 255u) / 255.0f), NV_BLUR_CAPSULE, NV_C_STROKE_SOFT,
      NV_C_SOLID_CHIP, NV_C_STROKE_SOFT
    },
    /* botao: vidro=$glass-chip blur=$blur-capsule solido=$solid-chip */
    {
      NV_MAT_BOTAO, "botao",
      NV_C_GLASS_CHIP, ((float)(NV_C_GLASS_CHIP & 255u) / 255.0f), NV_BLUR_CAPSULE, NV_C_STROKE_SOFT,
      NV_C_SOLID_CHIP, NV_C_STROKE_SOFT
    }
  };
  if ((unsigned)id >= (unsigned)NV_MAT_COUNT) return &tabela[NV_MAT_ILHA];
  return &tabela[id];
}

#endif
