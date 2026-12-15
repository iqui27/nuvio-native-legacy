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
#define NV_MOTION_BOOT_PANEL_MS         1000  // $motion-boot-panel-ms
#define NV_MOTION_BREATHE_MS            2000  // $motion-breathe-ms
#define NV_MOTION_ENTER_DY              24  // $motion-enter-dy
#define NV_MOTION_EXIT_MS               180  // $motion-exit-ms
#define NV_MOTION_FADE_REDUCED_MS       120  // $motion-fade-reduced-ms
#define NV_MOTION_FOCUS_K               25  // $motion-focus-k
#define NV_MOTION_GLIDE_W               11.5f  // $motion-glide-w
#define NV_MOTION_ISLAND_MODAL_W        7.5f  // $motion-island-modal-w
#define NV_MOTION_ISLAND_MODAL_Z        0.8f  // $motion-island-modal-z
#define NV_MOTION_ISLAND_PILL_W         10  // $motion-island-pill-w
#define NV_MOTION_ISLAND_PILL_Z         0.72f  // $motion-island-pill-z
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
#define NV_C_ADDON_CYAN                 0x1B8FB8FFu  // $addon-cyan
#define NV_C_ADDON_GREEN                0x4C9A4CFFu  // $addon-green
#define NV_C_ADDON_INDIGO               0x5B6BD6FFu  // $addon-indigo
#define NV_C_ADDON_OCHRE                0xD6A23CFFu  // $addon-ochre
#define NV_C_ADDON_PURPLE               0xA35BD6FFu  // $addon-purple
#define NV_C_ADDON_SLATE                0x7A7F8CFFu  // $addon-slate
#define NV_C_ADDON_TEAL                 0x2F9E8FFFu  // $addon-teal
#define NV_C_ADDON_TERRACOTA            0xC0563CFFu  // $addon-terracota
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
#define NV_C_BLUE                       0x5B9BFFFFu  // $blue
#define NV_C_CARD_SOFT                  0xFFFFFF0Du  // $card-soft
#define NV_C_CORAL                      0xE8844AFFu  // $coral
#define NV_C_CTA_BROTHERS               0xD9A25EFFu  // $cta-brothers
#define NV_C_CTA_BROTHERS_GLOW          0xD9A25E66u  // $cta-brothers-glow
#define NV_C_CTA_BROTHERS_TEXT          0x1A1100FFu  // $cta-brothers-text
#define NV_C_CTA_INVITE                 0xE9D23EFFu  // $cta-invite
#define NV_C_CTA_INVITE_GLOW            0xE9D23E66u  // $cta-invite-glow
#define NV_C_CTA_INVITE_TEXT            0x1A1600FFu  // $cta-invite-text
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
#define NV_C_FLOW00_HERO_SCRIM_65       0x080809A6u  // $flow00-hero-scrim-65
#define NV_C_FLOW00_HERO_SCRIM_90       0x080809E6u  // $flow00-hero-scrim-90
#define NV_C_FLOW00_HERO_SCRIM_95       0x080809F2u  // $flow00-hero-scrim-95
#define NV_C_FLOW00_HERO_SCRIM_OPEN     0x08080900u  // $flow00-hero-scrim-open
#define NV_C_FLOW00_MEDIA_LABEL_SCRIM   0x0B0B0CB3u  // $flow00-media-label-scrim
#define NV_C_FLOW00_MINI_HOME_SCRIM     0x0B0B0CE6u  // $flow00-mini-home-scrim
#define NV_C_FLOW00_PHOTO_FIXTURE_DARK  0x262A33FFu  // $flow00-photo-fixture-dark
#define NV_C_FLOW00_PHOTO_FIXTURE_LIGHT 0x5B6478FFu  // $flow00-photo-fixture-light
#define NV_C_FLOW00_PREVIEW_SCRIM       0x0B0B0CC7u  // $flow00-preview-scrim
#define NV_C_FLOW00_PROGRESS_TRACK      0xFFFFFF40u  // $flow00-progress-track
#define NV_C_FLOW00_SHADOW              0x0000005Cu  // $flow00-shadow
#define NV_C_FLOW00_TITLE_SCRIM         0x0B0B0CE0u  // $flow00-title-scrim
#define NV_C_FLOW00_TRANSPARENT         0x00000000u  // $flow00-transparent
#define NV_C_FLOW00_VIGNETTE_EDGE       0x0B0B0CCCu  // $flow00-vignette-edge
#define NV_C_FLOW00_VIGNETTE_OPEN       0x0B0B0C00u  // $flow00-vignette-open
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
#define NV_C_ROSE                       0xC0506AFFu  // $rose
#define NV_C_SENSE_BLUE                 0x3D7BFFFFu  // $sense-blue
#define NV_C_SENSE_CYAN                 0x12F2FFFFu  // $sense-cyan
#define NV_C_SENSE_MAGENTA              0xE24DFFFFu  // $sense-magenta
#define NV_C_SENSE_VIOLET               0x8A3BFFFFu  // $sense-violet
#define NV_C_SKY                        0x5AA9F0FFu  // $sky
#define NV_C_SOLID_CHIP                 0x24262CFFu  // $solid-chip
#define NV_C_SOLID_INFO                 0x1B1C21FFu  // $solid-info
#define NV_C_SOLID_KEY                  0x202127FFu  // $solid-key
#define NV_C_SOLID_ROW_FOCUS            0x2B2D34FFu  // $solid-row-focus
#define NV_C_SOLID_SEG                  0x1D1E23FFu  // $solid-seg
#define NV_C_SOLID_SEG_ON               0x34363EFFu  // $solid-seg-on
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
