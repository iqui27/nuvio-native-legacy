#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
test "$(uname -s)" = Darwin
work=$(mktemp -d /tmp/nv-mac-dados-XXXXXXXX)
trap 'rm -rf "$work"' EXIT
export NUVIO_DADOS="$work" NV_CAPTURA=1 NV_CAPTURA_DIR="$work" NV_CAPTURA_GL=1
export SDL_MAC_BACKGROUND_APP=1 SDL_WINDOW_NO_ACTIVATION_WHEN_SHOWN=1
cc -DNV_TOUCH_UI -DNV_DESKTOP_UI -Isrc -I/opt/homebrew/include -I/opt/homebrew/include/SDL2 \
  -Wno-deprecated-declarations -Wl,-dead_strip -Wl,-undefined,dynamic_lookup \
  -L/opt/homebrew/lib -lSDL2 -framework Cocoa -framework QuartzCore -framework OpenGL \
  src/layout.c -x objective-c - -o "$work/mac-m1" <<'OBJC'
#include "desktop_mac.m"
#include <assert.h>

static int expanded;
static int language;
static NSString *edited;
int ajustes_idioma(void) { return language; }
float ajustes_acento_tinta(float *red, float *green, float *blue) {
  *red = *green = *blue = 1;
  return 0;
}
const char *i18n(const char *key) { return language && !strcmp(key, "Buscar") ? "Search" : key; }
const char *menu_rotulo(int destination) { return "Item"; }
int menu_destino(void) { return MENU_INICIO; }
int menu_desktop_foco(void) { return -1; }
int menu_desktop_streaming(void) { return expanded; }
int home_streaming_barra(const int **folders) {
  static int indexes[20];
  *folders = indexes;
  return 20;
}
const ColFolder *col_folder(int index) { return NULL; }
const ContaPerfil *perfis_item_ativo(void) { return NULL; }
void gfx_arte_caminho(const char *name, char *out, unsigned capacity) {
  snprintf(out, capacity, "deploy/app/art/%s", name);
}
void busca_desktop_editar(const char *value) { edited = [NSString stringWithUTF8String:value]; }

static void checkLayout(int width, int height, int scale) {
  layout_janela_definir(width, height);
  layout_tela_definir(width * scale, height * scale);
  assert(layout_desktop_ativo() == (width >= 1000));
  [nativeWindow setContentSize:NSMakeSize(width, height)];
  desktop_native_sidebar(layout_desktop_ativo() ? NV_DESKTOP_SIDEBAR_W / nv_layout_w : 0, 1);
  desktop_native_finish();
  assert(sidebar.hidden == (width < 1000));
  if (sidebar.hidden) return;
  assert(rows.count == 10 && groupLabels.count == 3);
  for (NSButton *row in rows) {
    assert(row.image.size.width == 18 && row.font.pointSize == 15 && row.frame.size.height == 35);
    assert(NSMidX([row.cell imageRectForBounds:row.bounds]) == 12);
    assert(NSContainsRect(sidebar.bounds, row.frame));
    for (NSButton *other in rows)
      assert(row == other || !NSIntersectsRect(row.frame, other.frame));
    for (NSView *label in groupLabels) assert(!NSIntersectsRect(row.frame, label.frame));
    if (!serviceScroll.hidden) assert(!NSIntersectsRect(row.frame, serviceScroll.frame));
  }
  assert(serviceScroll.hidden == !expanded);
}

int main(void) {
  @autoreleasepool {
    assert(SDL_Init(SDL_INIT_VIDEO) == 0);
    SDL_Window *window = SDL_CreateWindow("M1", 0, 0, 1280, 800, SDL_WINDOW_HIDDEN | SDL_WINDOW_ALLOW_HIGHDPI);
    assert(window);
    desktop_native_init(window);
    assert(nativeWindow && !nativeWindow.isKeyWindow && !nativeWindow.isVisible);
    unsetenv("NV_CAPTURA_GL");
    for (int scale = 1; scale <= 2; scale++) {
      for (expanded = 0; expanded <= 1; expanded++) {
        checkLayout(1280, 800, scale);
        checkLayout(1920, 1080, scale);
        checkLayout(1000, 800, scale);
        checkLayout(999, 800, scale);
        checkLayout(1000, 800, scale);
      }
    }
    NSArray *appearances = @[NSAppearanceNameAqua, NSAppearanceNameDarkAqua];
    for (NSString *mode in appearances) {
      BOOL dark = [mode isEqualToString:NSAppearanceNameDarkAqua];
      desktop_native_appearance(dark ? "DarkAqua" : "Aqua");
      desktop_native_finish();
      assert([[sidebar.effectiveAppearance bestMatchFromAppearancesWithNames:appearances] isEqualToString:mode]);
      NSColor *ink = [rows.firstObject.contentTintColor colorUsingColorSpace:NSColorSpace.sRGBColorSpace];
      assert((ink.redComponent > .5) == dark);
      NSColor *surface = [NSColor colorWithCGColor:sidebarControls.layer.backgroundColor];
      assert(dark ? surface.alphaComponent == 0 : surface.alphaComponent >= .75 && surface.redComponent > .9);
    }
    assert(desktop_native_search("ação", .3, .1, .5, .05));
    assert([searchField.stringValue isEqualToString:@"ação"]);
    [searchField.delegate controlTextDidChange:[NSNotification notificationWithName:NSControlTextDidChangeNotification object:searchField]];
    assert([edited isEqualToString:@"ação"]);
    language = 1;
    desktop_native_finish();
    assert(desktop_native_search("ação", .3, .1, .5, .05));
    assert([searchField.placeholderString isEqualToString:@"Search"]);
    assert([searchField.accessibilityLabel isEqualToString:searchField.placeholderString]);
    [searchField selectText:nil];
    NSTextView *editor = (NSTextView *)searchField.currentEditor;
    assert(editor && [editor.string isEqualToString:@"ação"]);
    assert(NSEqualRanges(editor.selectedRange, NSMakeRange(0, editor.string.length)));
    NSPasteboard *board = [NSPasteboard pasteboardWithUniqueName];
    assert([editor writeSelectionToPasteboard:board types:editor.writablePasteboardTypes]);
    assert([[board stringForType:NSPasteboardTypeString] isEqualToString:@"ação"]);
    editor.string = @"";
    assert([editor readSelectionFromPasteboard:board]);
    assert([editor.string isEqualToString:@"ação"]);
    [board releaseGlobally];
    [editor setMarkedText:@"ã" selectedRange:NSMakeRange(1, 0) replacementRange:NSMakeRange(NSNotFound, 0)];
    assert(editor.hasMarkedText);
    assert(desktop_native_search("ação", .3, .1, .5, .05));
    assert(editor.hasMarkedText);
    assert(![searchField.delegate control:searchField textView:editor doCommandBySelector:@selector(insertNewline:)]);
    [editor unmarkText];
    SEL commands[] = {@selector(insertNewline:), @selector(cancelOperation:), @selector(moveDown:), @selector(moveUp:)};
    SDL_Keycode keys[] = {SDLK_RETURN, SDLK_ESCAPE, SDLK_DOWN, SDLK_UP};
    SDL_FlushEvents(SDL_KEYDOWN, SDL_KEYUP);
    for (NSUInteger index = 0; index < sizeof(keys)/sizeof(*keys); index++) {
      assert([searchField.delegate control:searchField textView:editor doCommandBySelector:commands[index]]);
      SDL_Event events[3];
      assert(SDL_PeepEvents(events, 3, SDL_GETEVENT, SDL_KEYDOWN, SDL_KEYUP) == 2);
      assert(events[0].type == SDL_KEYDOWN && events[1].type == SDL_KEYUP);
      for (int edge = 0; edge < 2; edge++) {
        assert(events[edge].key.keysym.sym == keys[index]);
        assert(events[edge].key.windowID == SDL_GetWindowID(window));
      }
    }
    desktop_native_finish();
    desktop_native_finish();
    assert(searchField.hidden && !nativeWindow.isKeyWindow && !nativeWindow.isVisible);
    desktop_native_sidebar(0, 0);
    captureFullscreen = YES;
    desktop_native_finish();
    assert(sidebar.hidden && nativeWindow.contentView.layer.cornerRadius == 0);
    captureFullscreen = NO;
    desktop_native_finish();
    assert(nativeWindow.contentView.layer.cornerRadius > 0);
    puts("PASS: AppKit sidebar, services, appearance, 999/1000 pt, 1x/2x layout, Unicode, clipboard, IME, Enter/Esc/arrows, language, fullscreen corners, hidden window");
    SDL_DestroyWindow(window);
    SDL_Quit();
  }
  return 0;
}
OBJC
"$work/mac-m1"
