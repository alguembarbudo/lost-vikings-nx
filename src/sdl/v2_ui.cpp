// UX stage 3: options menu + debug tools overlay. See v2_ui.h.
#include "v2_ui.h"
#if defined(LOST_VIKINGS_SWITCH) && !defined(LOST_VIKINGS_PUBLIC_BUILD)
#include "sameboy_emulator.h"
#include "mgba_emulator.h"
#include "play.h"
#endif
#include "v2_boot_trace.h"
#include "v2_net.h"        // multiplayer host/join actions in the UI
#include "v2_coop.h"
#include <cstdio>
#include <cstring>
#include <string>
#include <cstdlib>
#ifdef LOST_VIKINGS_SWITCH
extern "C" {
#include <switch/applets/libapplet.h> // HOME-menu request for homebrew LibraryApplet mode
}
#endif

V2Options v2_options;
std::atomic<bool> v2_ui_menu_open{false};
std::atomic<bool> v2_ui_title_password_request{false};
std::atomic<bool> v2_ui_game_paused{false};
std::atomic<bool> v2_ui_inventory_open{false};
std::atomic<uint16_t> v2_ui_inventory_nav_edges{0};
std::atomic<bool> v2_ui_password_screen_active{false};
std::atomic<bool> v2_ui_password_error{false};
#if defined(LOST_VIKINGS_SWITCH) && !defined(LOST_VIKINGS_PUBLIC_BUILD)
std::atomic<bool> v2_ui_emulator_active{false};
#endif
static std::atomic<bool> v2_ui_gameplay_active{false};
static std::atomic<bool> v2_ui_title_screen_active{false};

void v2_ui_set_native_title_active(bool active) {
    const bool was_active = v2_ui_title_screen_active.exchange(active, std::memory_order_acq_rel);
    // These are mode transitions, not per-frame resets. Clearing inventory on
    // every gameplay tick was one source of the extra/misaligned cursor state.
    if (was_active != active) {
        v2_ui_password_screen_active.store(false, std::memory_order_release);
        v2_ui_password_error.store(false, std::memory_order_release);
        v2_ui_inventory_open.store(false, std::memory_order_release);
        v2_ui_inventory_nav_edges.store(0, std::memory_order_release);
    }
}

void v2_ui_set_gameplay_active(bool active) {
    const bool was_active = v2_ui_gameplay_active.exchange(active, std::memory_order_acq_rel);
    // The game thread calls this once per frame. Reset transient UI state only
    // when entering/leaving gameplay, never while a menu or inventory is open.
    if (was_active != active) {
        if (active) {
            v2_ui_title_screen_active.store(false, std::memory_order_release);
            v2_ui_password_screen_active.store(false, std::memory_order_release);
            v2_ui_password_error.store(false, std::memory_order_release);
            v2_ui_inventory_open.store(false, std::memory_order_release);
            v2_ui_inventory_nav_edges.store(0, std::memory_order_release);
        } else {
            v2_ui_menu_open.store(false, std::memory_order_release);
            v2_ui_game_paused.store(false, std::memory_order_release);
            v2_ui_inventory_open.store(false, std::memory_order_release);
            v2_ui_inventory_nav_edges.store(0, std::memory_order_release);
        }
    }
}
std::atomic<bool> v2_ui_req_restart{false};
std::atomic<int>  v2_ui_req_save{-1};
std::atomic<int>  v2_ui_req_load{-1};
std::atomic<int>  v2_ui_req_level{-1};
std::atomic<int>  v2_ui_req_character{-1};
std::atomic<int>  v2_ui_req_net_host{-1};
std::atomic<bool> v2_ui_req_net_join{false};
char              v2_ui_net_addr[64] = "127.0.0.1:7420";
std::atomic<int>  v2_ui_net_players{3};
std::atomic<int>  v2_ui_net_delay{2};
std::atomic<bool> v2_ui_rewind_hold{false};
V2UiLevel v2_ui_levels[64];
std::atomic<int> v2_ui_nlevels{0};
extern bool g_debug_mode;

// ---------------------------------------------------------------- options --
static const char* OPT_PATH = "v2_options.cfg";

// The Switch process working directory is not stable across homebrew launchers.
// Prefer the game's own SD directory, then keep the desktop/current-dir fallback.
static FILE* v2_options_open(const char* mode) {
#ifdef LOST_VIKINGS_SWITCH
    if (FILE* f = fopen("sdmc:/switch/lost-vikings-nx/v2_options.cfg", mode))
        return f;
#endif
    return fopen(OPT_PATH, mode);
}

char v2_options_lang_code[8] = "pt-BR";
char v2_options_sc55_roms[256] = "";
char v2_options_mt32_roms[256] = "";
void v2_options_ensure_loaded() {
    static std::atomic<bool> done{false};
    if (done.exchange(true)) return;
    FILE* f = v2_options_open("r");
    if (!f) {
#ifdef LOST_VIKINGS_SWITCH
        v2_options.subpixel = false;
#endif
        return;
    }
    char line[128];
    while (fgets(line, sizeof line, f)) {
        char key[64]; int val = 0; char sval[16];
        if (sscanf(line, " language = %15[A-Za-z-]", sval) == 1) { strncpy(v2_options_lang_code, sval, 7); v2_options_lang_code[7] = 0; continue; }
        { char pv[256]; if (sscanf(line, " sc55_roms = %255s", pv) == 1) { snprintf(v2_options_sc55_roms, sizeof v2_options_sc55_roms, "%s", pv); continue; } }
        { char pv[256]; if (sscanf(line, " mt32_roms = %255s", pv) == 1) { snprintf(v2_options_mt32_roms, sizeof v2_options_mt32_roms, "%s", pv); continue; } }
        if (sscanf(line, " %63[a-z_] = %d", key, &val) == 2) {
            if (!strcmp(key, "parallax")) v2_options.parallax = val != 0;
            else if (!strcmp(key, "scenes")) v2_options.scenes = val != 0;
            else if (!strcmp(key, "snes_balance")) v2_options.snes_balance = val != 0;
            else if (!strcmp(key, "smooth")) v2_options.smooth = (val >= 0 && val <= 2) ? val : 1;   // 0 NONE, 1 AUTO (an old cfg's ON = the new default), 2 ON
            else if (!strcmp(key, "console_finale")) v2_options.console_finale = val != 0;
            else if (!strcmp(key, "filter")) v2_options.filter = (val >= 0 && val <= 5) ? val : 1;   // out of range: the default, SHARP
            else if (!strcmp(key, "subpixel")) v2_options.subpixel = val != 0;   // 2026-09-15: the sub-pixel presentation (render_v2.h V2PresentLayers)
            else if (!strcmp(key, "motion")) v2_options.motion = (val >= 0 && val <= 1) ? val : 1;   // 2026-09-15: MOTION < ORIGINAL | EXACT >
            else if (!strcmp(key, "camera")) v2_options.camera = (val >= 0 && val <= 1) ? val : 1;   // 2026-09-15: CAMERA < ORIGINAL | SMOOTH >
            else if (!strcmp(key, "split_screen")) v2_options.split_screen = (val >= 0 && val <= 3) ? val : 0;
            else if (!strcmp(key, "frame_delay")) v2_options.frame_delay = val != 0;   // 2026-09-15: FRAME DLY (v2_timing.h)
            else if (!strcmp(key, "viking_keys")) v2_options.viking_keys = val != 0;   // 2026-10-06: KEYS 1/2/3 (direct viking selection)
            else if (!strcmp(key, "integer_scale")) v2_options.integer_scale = val != 0;
            // (square_pixels — the step-3 ASPECT toggle — is gone, 2026-09-06: the
            // canvas is always the 320x240 raster; an old cfg's key is ignored here)
            else if (!strcmp(key, "border")) v2_options.border = (val >= 0 && val <= 1) ? val : 0;
            else if (!strcmp(key, "snes_sound")) { if (val != 0) v2_options.sound_mode = 1; }   // the pre-UX11 key
            else if (!strcmp(key, "sound")) v2_options.sound_mode = (val >= 0 && val <= 3) ? val : 0;
            else if (!strcmp(key, "wide")) v2_options.wide = (val >= 0 && val <= 2) ? val : 0;
            else if (!strcmp(key, "audio_buffer")) v2_options.audio_buffer = (val == 256 || val == 512 || val == 1024) ? val : 512;
            else if (!strcmp(key, "pacing")) v2_options.pacing = (val >= 0 && val <= 1) ? val : 0;
            else if (!strcmp(key, "music_volume")) v2_options.music_volume = (val >= 0 && val <= 100) ? val : 100;
            else if (!strcmp(key, "sfx_volume")) v2_options.sfx_volume = (val >= 0 && val <= 100) ? val : 100;
            else if (!strcmp(key, "ui_language")) v2_options.ui_language = (val == 0) ? 0 : 1;
            else if (!strcmp(key, "ui_high_contrast")) v2_options.ui_high_contrast = val != 0;
        }
    }
    fclose(f);
#ifdef LOST_VIKINGS_SWITCH
    v2_options.subpixel = false;
#endif
}
// UX9 step 4: the WIDE option's view width. The DOS raster is 320x240 Mode X —
// 4:3 with SQUARE pixels — so a picture of R:1 keeping the 240-row height and
// square pixels is W = 240 * R columns: 16:10 -> 384, 16:9 -> 426.
int v2_wide_view_width() {
    switch (v2_options.wide.load()) {
        case 1: return 384;   // 16:10 = 240 * 16/10
        case 2: return 426;   // 16:9  = 240 * 16/9
        default: return 320;
    }
}
void v2_options_save() {
    FILE* f = v2_options_open("w");
    if (!f) {
#ifdef LOST_VIKINGS_SWITCH
        fprintf(stderr, "V2-OPTIONS: cannot write sdmc:/switch/lost-vikings-nx/v2_options.cfg or %s\n", OPT_PATH);
#else
        fprintf(stderr, "V2-OPTIONS: cannot write %s\n", OPT_PATH);
#endif
        return;
    }
    fprintf(f, "parallax=%d\nscenes=%d\nsnes_balance=%d\nlanguage=%s\nsmooth=%d\nconsole_finale=%d\n", (int)v2_options.parallax.load(), (int)v2_options.scenes.load(), (int)v2_options.snes_balance.load(), v2_locale_code_at(v2_options.language.load()), (int)v2_options.smooth.load(), (int)v2_options.console_finale.load());
    fprintf(f, "filter=%d\ninteger_scale=%d\nborder=%d\nsound=%d\nwide=%d\n", v2_options.filter.load(), (int)v2_options.integer_scale.load(), v2_options.border.load(), v2_options.sound_mode.load(), v2_options.wide.load());
    fprintf(f, "audio_buffer=%d\npacing=%d\n", v2_options.audio_buffer.load(), v2_options.pacing.load());
    fprintf(f, "music_volume=%d\nsfx_volume=%d\n", v2_options.music_volume.load(), v2_options.sfx_volume.load());
    fprintf(f, "ui_language=%d\nui_high_contrast=%d\n", v2_options.ui_language.load(), (int)v2_options.ui_high_contrast.load());
    fprintf(f, "subpixel=%d\nmotion=%d\ncamera=%d\nframe_delay=%d\n", (int)v2_options.subpixel.load(), v2_options.motion.load(), v2_options.camera.load(), (int)v2_options.frame_delay.load());
    fprintf(f, "split_screen=%d\n", v2_options.split_screen.load());
    fprintf(f, "viking_keys=%d\n", (int)v2_options.viking_keys.load());
    if (v2_options_sc55_roms[0]) fprintf(f, "sc55_roms=%s\n", v2_options_sc55_roms);
    if (v2_options_mt32_roms[0]) fprintf(f, "mt32_roms=%s\n", v2_options_mt32_roms);
    fclose(f);
}

// ------------------------------------------------------------------- font --
// 5x7 glyphs, one string per row, '#' = pixel.
struct Glyph { char ch; const char* rows[7]; };
static const Glyph FONT[] = {
    {'A', {" ### ", "#   #", "#   #", "#####", "#   #", "#   #", "#   #"}},
    {'B', {"#### ", "#   #", "#   #", "#### ", "#   #", "#   #", "#### "}},
    {'C', {" ####", "#    ", "#    ", "#    ", "#    ", "#    ", " ####"}},
    {'D', {"#### ", "#   #", "#   #", "#   #", "#   #", "#   #", "#### "}},
    {'E', {"#####", "#    ", "#    ", "#### ", "#    ", "#    ", "#####"}},
    {'F', {"#####", "#    ", "#    ", "#### ", "#    ", "#    ", "#    "}},
    {'G', {" ####", "#    ", "#    ", "# ###", "#   #", "#   #", " ####"}},
    {'H', {"#   #", "#   #", "#   #", "#####", "#   #", "#   #", "#   #"}},
    {'I', {"#####", "  #  ", "  #  ", "  #  ", "  #  ", "  #  ", "#####"}},
    {'J', {"    #", "    #", "    #", "    #", "    #", "#   #", " ### "}},
    {'K', {"#   #", "#  # ", "# #  ", "##   ", "# #  ", "#  # ", "#   #"}},
    {'L', {"#    ", "#    ", "#    ", "#    ", "#    ", "#    ", "#####"}},
    {'M', {"#   #", "## ##", "# # #", "# # #", "#   #", "#   #", "#   #"}},
    {'N', {"#   #", "##  #", "# # #", "#  ##", "#   #", "#   #", "#   #"}},
    {'O', {" ### ", "#   #", "#   #", "#   #", "#   #", "#   #", " ### "}},
    {'P', {"#### ", "#   #", "#   #", "#### ", "#    ", "#    ", "#    "}},
    {'Q', {" ### ", "#   #", "#   #", "#   #", "# # #", "#  # ", " ## #"}},
    {'R', {"#### ", "#   #", "#   #", "#### ", "# #  ", "#  # ", "#   #"}},
    {'S', {" ####", "#    ", "#    ", " ### ", "    #", "    #", "#### "}},
    {'T', {"#####", "  #  ", "  #  ", "  #  ", "  #  ", "  #  ", "  #  "}},
    {'U', {"#   #", "#   #", "#   #", "#   #", "#   #", "#   #", " ### "}},
    {'V', {"#   #", "#   #", "#   #", "#   #", "#   #", " # # ", "  #  "}},
    {'W', {"#   #", "#   #", "#   #", "# # #", "# # #", "## ##", "#   #"}},
    {'X', {"#   #", "#   #", " # # ", "  #  ", " # # ", "#   #", "#   #"}},
    {'Y', {"#   #", "#   #", " # # ", "  #  ", "  #  ", "  #  ", "  #  "}},
    {'Z', {"#####", "    #", "   # ", "  #  ", " #   ", "#    ", "#####"}},
    {'0', {" ### ", "#   #", "#  ##", "# # #", "##  #", "#   #", " ### "}},
    {'1', {"  #  ", " ##  ", "  #  ", "  #  ", "  #  ", "  #  ", " ### "}},
    {'2', {" ### ", "#   #", "    #", "   # ", "  #  ", " #   ", "#####"}},
    {'3', {"#####", "   # ", "  #  ", "   # ", "    #", "#   #", " ### "}},
    {'4', {"   # ", "  ## ", " # # ", "#  # ", "#####", "   # ", "   # "}},
    {'5', {"#####", "#    ", "#### ", "    #", "    #", "#   #", " ### "}},
    {'6', {"  ## ", " #   ", "#    ", "#### ", "#   #", "#   #", " ### "}},
    {'7', {"#####", "    #", "   # ", "  #  ", " #   ", " #   ", " #   "}},
    {'8', {" ### ", "#   #", "#   #", " ### ", "#   #", "#   #", " ### "}},
    {'9', {" ### ", "#   #", "#   #", " ####", "    #", "   # ", " ##  "}},
    {' ', {"     ", "     ", "     ", "     ", "     ", "     ", "     "}},
    {':', {"     ", "  #  ", "  #  ", "     ", "  #  ", "  #  ", "     "}},
    {'-', {"     ", "     ", "     ", "#####", "     ", "     ", "     "}},
    {'[', {" ### ", " #   ", " #   ", " #   ", " #   ", " #   ", " ### "}},
    {']', {" ### ", "   # ", "   # ", "   # ", "   # ", "   # ", " ### "}},
    {'<', {"   # ", "  #  ", " #   ", "#    ", " #   ", "  #  ", "   # "}},
    {'>', {" #   ", "  #  ", "   # ", "    #", "   # ", "  #  ", " #   "}},
    {'=', {"     ", "     ", "#####", "     ", "#####", "     ", "     "}},
    {'+', {"     ", "  #  ", "  #  ", "#####", "  #  ", "  #  ", "     "}},
    {'%', {"##  #", "#   #", "   # ", "  #  ", " #   ", "#   #", "##  #"}},
    {'(', {"   # ", "  #  ", " #   ", " #   ", " #   ", "  #  ", "   # "}},
    {')', {" #   ", "  #  ", "   # ", "   # ", "   # ", "  #  ", " #   "}},
    {'.', {"     ", "     ", "     ", "     ", "     ", " ##  ", " ##  "}},
    {'/', {"    #", "    #", "   # ", "  #  ", " #   ", "#    ", "#    "}},
};
static const Glyph* glyph(char c) {
    if (c >= 'a' && c <= 'z') c = (char)(c - 'a' + 'A');
    for (const Glyph& g : FONT) if (g.ch == c) return &g;
    return nullptr;
}
static uint32_t utf8_next(const char*& s) {
    const uint8_t c = (uint8_t)*s++;
    if (c < 0x80) return c;
    if ((c & 0xE0) == 0xC0) {
        const uint8_t b = (uint8_t)*s;
        if (!b) return '?';
        s++;
        return ((uint32_t)(c & 0x1F) << 6) | (b & 0x3F);
    }
    if ((c & 0xF0) == 0xE0) {
        const uint8_t b = (uint8_t)s[0], d = (uint8_t)s[1];
        if (!b || !d) { while (*s) s++; return '?'; }
        s += 2;
        return ((uint32_t)(c & 0x0F) << 12) | ((uint32_t)(b & 0x3F) << 6) | (d & 0x3F);
    }
    return '?';
}
static int utf8_length(const char* s) {
    if (!s) return 0;
    int n = 0;
    while (*s) { utf8_next(s); ++n; }
    return n;
}
static char ui_glyph_base(uint32_t cp, int* mark) {
    *mark = 0;
    if (cp < 0x80) return (char)cp;
    switch (cp) {
    case 0x00C0: case 0x00E0: *mark = 2; return 'A';
    case 0x00C1: case 0x00E1: *mark = 1; return 'A';
    case 0x00C2: case 0x00E2: *mark = 3; return 'A';
    case 0x00C3: case 0x00E3: *mark = 4; return 'A';
    case 0x00C4: case 0x00E4: *mark = 5; return 'A';
    case 0x00C7: case 0x00E7: *mark = 6; return 'C';
    case 0x00C8: case 0x00E8: *mark = 2; return 'E';
    case 0x00C9: case 0x00E9: *mark = 1; return 'E';
    case 0x00CA: case 0x00EA: *mark = 3; return 'E';
    case 0x00CB: case 0x00EB: *mark = 5; return 'E';
    case 0x00CC: case 0x00EC: *mark = 2; return 'I';
    case 0x00CD: case 0x00ED: *mark = 1; return 'I';
    case 0x00CE: case 0x00EE: *mark = 3; return 'I';
    case 0x00CF: case 0x00EF: *mark = 5; return 'I';
    case 0x00D1: case 0x00F1: *mark = 4; return 'N';
    case 0x00D2: case 0x00F2: *mark = 2; return 'O';
    case 0x00D3: case 0x00F3: *mark = 1; return 'O';
    case 0x00D4: case 0x00F4: *mark = 3; return 'O';
    case 0x00D5: case 0x00F5: *mark = 4; return 'O';
    case 0x00D6: case 0x00F6: *mark = 5; return 'O';
    case 0x00D9: case 0x00F9: *mark = 2; return 'U';
    case 0x00DA: case 0x00FA: *mark = 1; return 'U';
    case 0x00DB: case 0x00FB: *mark = 3; return 'U';
    case 0x00DC: case 0x00FC: *mark = 5; return 'U';
    case 0x00DD: case 0x00FD: *mark = 1; return 'Y';
    case 0x2013: case 0x2014: return '-';
    case 0x2018: case 0x2019: return '\'';
    case 0x201C: case 0x201D: return '"';
    case 0x2026: return '.';
    default: return '?';
    }
}
static void put_text(uint32_t* rgba, int w, int h, SDL_PixelFormat* fmt, int x, int y, const char* s, uint32_t color) {
    (void)fmt;
    if (!rgba || !s) return;
    while (*s) {
        int mark = 0;
        const char base = ui_glyph_base(utf8_next(s), &mark);
        const Glyph* g = glyph(base);
        if (g) {
            for (int r = 0; r < 7; r++)
                for (int c = 0; c < 5; c++)
                    if (g->rows[r][c] == '#') {
                        const int px = x + c, py = y + r;
                        if (px >= 0 && px < w && py >= 0 && py < h) rgba[py * w + px] = color;
                    }
        }
        auto dot = [&](int dx, int dy) {
            const int px = x + dx, py = y + dy;
            if (px >= 0 && px < w && py >= 0 && py < h) rgba[py * w + px] = color;
        };
        switch (mark) {
        case 1: dot(3,-1); dot(2,0); break;
        case 2: dot(1,-1); dot(2,0); break;
        case 3: dot(1,0); dot(2,-1); dot(3,0); break;
        case 4: dot(1,-1); dot(2,0); dot(3,-1); break;
        case 5: dot(1,-1); dot(3,-1); break;
        case 6: dot(3,7); dot(2,8); break;
        default: break;
        }
        x += 6;
    }
}
static bool g_ui_transparent = false; // v2_ui_draw(transparent): the buffer is an overlay blended over the picture on the GPU
static void darken_box(uint32_t* rgba, int w, int h, SDL_PixelFormat* fmt, int x0, int y0, int bw, int bh) {
    const uint32_t veil = SDL_MapRGBA(fmt, 0, 0, 0, v2_options.ui_high_contrast.load() ? 255 : 192);
    for (int y = y0; y < y0 + bh && y < h; y++)
        for (int x = x0; x < x0 + bw && x < w; x++) {
            if (x < 0 || y < 0) continue;
            if (g_ui_transparent) { rgba[y * w + x] = veil; continue; }
            Uint8 r, g, b, a;
            SDL_GetRGBA(rgba[y * w + x], fmt, &r, &g, &b, &a);
            const int dim=v2_options.ui_high_contrast.load()?8:4;
            rgba[y*w+x]=SDL_MapRGBA(fmt,r/dim,g/dim,b/dim,255);
        }
}

// Pixel-art phone chassis for the transient in-game overlay. The screen content
// remains the existing menu, so navigation/actions are unchanged by this visual pass.
static void draw_phone_chassis(uint32_t* rgba, int w, int h, SDL_PixelFormat* fmt,
                               int sx, int sy, int sw, int sh) {
    const int x = sx - 10, y = sy - 17, cw = sw + 20, ch = sh + 36;
    const uint32_t shell = SDL_MapRGBA(fmt, 13, 21, 34, 255);
    const uint32_t edge  = SDL_MapRGBA(fmt, 105, 143, 169, 255);
    const uint32_t inner = SDL_MapRGBA(fmt, 39, 62, 82, 255);
    const uint32_t screen = SDL_MapRGBA(fmt, 5, 12, 22, 255);
    const uint32_t accent = SDL_MapRGBA(fmt, 75, 190, 188, 255);
    auto fill = [&](int rx, int ry, int rw, int rh, uint32_t color) {
        const int x0 = rx < 0 ? 0 : rx;
        const int y0 = ry < 0 ? 0 : ry;
        const int x1 = rx + rw > w ? w : rx + rw;
        const int y1 = ry + rh > h ? h : ry + rh;
        for (int py = y0; py < y1; ++py)
            for (int px = x0; px < x1; ++px) rgba[py * w + px] = color;
    };
    auto outline = [&](int rx, int ry, int rw, int rh, uint32_t color) {
        fill(rx, ry, rw, 2, color);
        fill(rx, ry + rh - 2, rw, 2, color);
        fill(rx, ry, 2, rh, color);
        fill(rx + rw - 2, ry, 2, rh, color);
    };
    fill(x, y, cw, ch, shell);
    outline(x, y, cw, ch, edge);
    outline(x + 3, y + 3, cw - 6, ch - 6, inner);
    fill(sx - 2, sy - 2, sw + 4, sh + 4, screen);
    // Earpiece, front camera, side keys and the small home/gesture mark.
    fill(x + cw / 2 - 11, y + 6, 20, 2, edge);
    fill(x + cw / 2 + 14, y + 5, 3, 3, accent);
    fill(x - 2, y + 31, 2, 13, edge);
    fill(x + cw, y + 48, 2, 16, edge);
    fill(x + cw / 2 - 6, y + ch - 7, 12, 2, accent);
}
// Compact 3x4 pixel text for the small in-game phone display.
static void put_text_compact(uint32_t* rgba, int w, int h, SDL_PixelFormat* fmt,
                             int x, int y, const char* text, uint32_t color) {
    if (!rgba || !text || !*text) return;
    int len = (int)strlen(text);
    if (len > 47) len = 47;
    const int tw = 48 * 6, th = 9;
    uint32_t tmp[48 * 6 * 9] = {};
    put_text(tmp, tw, th, fmt, 0, 0, text, color);
    for (int oy = 0; oy < 4; ++oy) {
        for (int ox = 0; ox < len * 3; ++ox) {
            bool on = false;
            for (int dy = 0; dy < 2 && !on; ++dy)
                for (int dx = 0; dx < 2; ++dx)
                    if (tmp[(oy * 2 + dy) * tw + ox * 2 + dx] == color) { on = true; break; }
            const int px = x + ox, py = y + oy;
            if (on && px >= 0 && px < w && py >= 0 && py < h) rgba[py * w + px] = color;
        }
    }
}
// ------------------------------------------------------------------- menu --
static const char* ui_text(const char* en, const char* pt);
void v2_ui_toast(const char* text) {
    if (text) fprintf(stderr, "TOAST: %s\n", text);
}


static const char* ui_text(const char* en, const char* pt) {
    return v2_options.ui_language.load() ? pt : en;
}
static void push_game_key(SDL_Keycode key) {
    SDL_Event ev; SDL_zero(ev);
    ev.type=SDL_KEYDOWN; ev.key.type=SDL_KEYDOWN; ev.key.state=SDL_PRESSED; ev.key.keysym.sym=key;
    SDL_PushEvent(&ev);
    ev.type=SDL_KEYUP; ev.key.type=SDL_KEYUP; ev.key.state=SDL_RELEASED;
    SDL_PushEvent(&ev);
}

void v2_ui_shutdown() {
    v2_ui_inventory_open.store(false, std::memory_order_release);
    v2_ui_inventory_nav_edges.store(0, std::memory_order_release);
}

// the simulation-shaping options as one line, and back (v2_ui.h)
void v2_options_sim_string(char* buf, size_t n) {
    v2_options_ensure_loaded();
    snprintf(buf, n, "snes_balance=%d scenes=%d console_finale=%d wide=%d language=%s viking_keys=%d",
             (int)v2_options.snes_balance.load(), (int)v2_options.scenes.load(),
             (int)v2_options.console_finale.load(), v2_options.wide.load(), v2_options_lang_code,
             (int)v2_options.viking_keys.load());
}
void v2_options_sim_apply(const char* opts) {
    v2_options_ensure_loaded();      // the cfg first, the given values over it
    int v; char lang[16];
    const char* c = opts;
    while (*c) {
        while (*c == ' ') c++;
        if (sscanf(c, "snes_balance=%d", &v) == 1) v2_options.snes_balance = v != 0;
        else if (sscanf(c, "scenes=%d", &v) == 1) v2_options.scenes = v != 0;
        else if (sscanf(c, "console_finale=%d", &v) == 1) v2_options.console_finale = v != 0;
        else if (sscanf(c, "wide=%d", &v) == 1) v2_options.wide = (v >= 0 && v <= 2) ? v : 0;
        else if (sscanf(c, "viking_keys=%d", &v) == 1) v2_options.viking_keys = v != 0;
        else if (sscanf(c, "language=%15[A-Za-z-]", lang) == 1) { strncpy(v2_options_lang_code, lang, 7); v2_options_lang_code[7] = 0; }
        while (*c && *c != ' ') c++;
    }
}

namespace {
enum PadNav { NAV_NONE = 0, NAV_UP, NAV_DOWN, NAV_LEFT, NAV_RIGHT };
int      g_nav_held = NAV_NONE;
uint32_t g_nav_next_ms = 0;
int16_t  g_nav_ax = 0, g_nav_ay = 0;
int16_t  g_inventory_nav_ax = 0, g_inventory_nav_ay = 0;
int      g_inventory_stick_nav = NAV_NONE;
uint32_t g_inventory_nav_next_ms = 0;
bool g_l2_pressed = false, g_r2_pressed = false;
const int NAV_DEADZONE = 16000;
const uint32_t NAV_REPEAT_DELAY_MS = 400, NAV_REPEAT_MS = 100;

uint16_t inventory_nav_bit(int nav) {
    switch (nav) {
    case NAV_UP: return 0x0800;
    case NAV_DOWN: return 0x0400;
    case NAV_LEFT: return 0x0200;
    case NAV_RIGHT: return 0x0100;
    default: return 0;
    }
}
int inventory_nav_of_stick() {
    const int ax = g_inventory_nav_ax, ay = g_inventory_nav_ay;
    if (ax > -NAV_DEADZONE && ax < NAV_DEADZONE &&
        ay > -NAV_DEADZONE && ay < NAV_DEADZONE) return NAV_NONE;
    if ((ax < 0 ? -ax : ax) >= (ay < 0 ? -ay : ay))
        return ax < 0 ? NAV_LEFT : NAV_RIGHT;
    return ay < 0 ? NAV_UP : NAV_DOWN;
}
void inventory_nav_press(int nav) {
    if (g_inventory_stick_nav == nav) return;
    g_inventory_stick_nav = nav;
    if (nav == NAV_NONE) {
        g_inventory_nav_next_ms = 0;
        return;
    }
    v2_ui_inventory_nav_edges.fetch_or(inventory_nav_bit(nav), std::memory_order_release);
    g_inventory_nav_next_ms = SDL_GetTicks() + NAV_REPEAT_DELAY_MS;
}
int nav_of_button(Uint8 b) {
    switch (b) {
    case SDL_CONTROLLER_BUTTON_DPAD_UP:    return NAV_UP;
    case SDL_CONTROLLER_BUTTON_DPAD_DOWN:  return NAV_DOWN;
    case SDL_CONTROLLER_BUTTON_DPAD_LEFT:  return NAV_LEFT;
    case SDL_CONTROLLER_BUTTON_DPAD_RIGHT: return NAV_RIGHT;
    default: return NAV_NONE;
    }
}
// the stick as a d-pad: one direction at a time, the larger axis wins, edges on crossing the dead zone
int nav_of_stick() {
    const int ax = g_nav_ax, ay = g_nav_ay;
    if (ax > -NAV_DEADZONE && ax < NAV_DEADZONE && ay > -NAV_DEADZONE && ay < NAV_DEADZONE) return NAV_NONE;
    if ((ax < 0 ? -ax : ax) >= (ay < 0 ? -ay : ay)) return ax < 0 ? NAV_LEFT : NAV_RIGHT;
    return ay < 0 ? NAV_UP : NAV_DOWN;
}
int g_stick_nav = NAV_NONE;            // the stick's current direction (edge detection)
} // namespace

static void reset_pad_navigation() {
    g_nav_held = NAV_NONE;
    g_nav_next_ms = 0;
    g_nav_ax = 0;
    g_nav_ay = 0;
    g_inventory_nav_ax = 0;
    g_inventory_nav_ay = 0;
    g_inventory_stick_nav = NAV_NONE;
    g_inventory_nav_next_ms = 0;
    v2_ui_inventory_nav_edges.store(0, std::memory_order_release);
    g_l2_pressed = false;
    g_r2_pressed = false;
    g_stick_nav = NAV_NONE;
}


extern int v2_coop_pad_joycon_side(int instance_id);

bool v2_ui_handle_pad(const SDL_Event* e) {
    if (!e) return false;
    v2_options_ensure_loaded();

    // L2/R2 have exactly two UI meanings: BACK/OK in the gameplay overlay
    // and BACK/OK in the shared native inventory. Consume them everywhere
    // else so they cannot become emulator or gameplay shortcuts.
    if (e->type == SDL_CONTROLLERAXISMOTION) {
        const Uint8 axis = e->caxis.axis;
        const bool left_trigger = axis == SDL_CONTROLLER_AXIS_TRIGGERLEFT;
        const bool right_trigger = axis == SDL_CONTROLLER_AXIS_TRIGGERRIGHT;
        if (left_trigger || right_trigger) {
            bool& held = left_trigger ? g_l2_pressed : g_r2_pressed;
            const bool inventory = v2_ui_inventory_open.load(std::memory_order_acquire);
            const bool pressed = e->caxis.value > 16000;

            if (!inventory ||
                v2_coop_pad_joycon_side((int)e->caxis.which) != 0 ||
                v2_coop_pad_player_index((int)e->caxis.which) != 0) {
                held = false;
                return true;
            }
            if (pressed && !held) {
                v2_ui_inventory_nav_edges.fetch_or(
                    left_trigger ? 0x1000u : 0x8000u, std::memory_order_release);
            }
            held = pressed;
            return true;
        }
    }
#ifdef LOST_VIKINGS_SWITCH
    // L3/R3 are reserved globally for the title-screen emulator toggles.
    // Consume both edges in every context so they can never reach gameplay,
    // native title options, or either emulated console as ordinary buttons.
    if (e->type == SDL_CONTROLLERBUTTONDOWN || e->type == SDL_CONTROLLERBUTTONUP) {
        const Uint8 button = e->cbutton.button;
        if (e->type == SDL_CONTROLLERBUTTONDOWN && v2_ui_password_screen_active.load(std::memory_order_acquire))
            v2_ui_password_error.store(false, std::memory_order_release);
#if !defined(LOST_VIKINGS_PUBLIC_BUILD)
        // L3/R3 launch the emulators only in the private friend edition.
        if (button == SDL_CONTROLLER_BUTTON_LEFTSTICK ||
            button == SDL_CONTROLLER_BUTTON_RIGHTSTICK) {
            if (e->type == SDL_CONTROLLERBUTTONDOWN && title_emulator_hotkeys_allowed()) {
                if (button == SDL_CONTROLLER_BUTTON_LEFTSTICK) toggle_sameboy_from_title();
                else toggle_mgba_from_title();
            }
            return true;
        }
#endif
        if (v2_ui_password_screen_active.load(std::memory_order_acquire) &&
            button == SDL_CONTROLLER_BUTTON_BACK) {
            if (e->type == SDL_CONTROLLERBUTTONDOWN) {
                push_game_key(SDLK_ESCAPE);
                v2_ui_password_screen_active.store(false, std::memory_order_release);
                v2_ui_password_error.store(false, std::memory_order_release);
                v2_ui_title_password_request.store(false, std::memory_order_release);
            }
            return true;
        }
        if (v2_ui_inventory_open.load(std::memory_order_acquire) &&
            !v2_ui_menu_open.load(std::memory_order_acquire) &&
            v2_coop_pad_player_index((int)e->cbutton.which) == 0) {
            const int nav = nav_of_button(button);
            if (nav != NAV_NONE) {
                if (e->type == SDL_CONTROLLERBUTTONDOWN)
                    v2_ui_inventory_nav_edges.fetch_or(inventory_nav_bit(nav), std::memory_order_release);
                return true;
            }
        }
    }
#if !defined(LOST_VIKINGS_PUBLIC_BUILD)
    if (g_mgba_browser_active) {
        if (e->type == SDL_CONTROLLERDEVICEREMOVED) {
            g_mgba_browser_axis = 0;
            return true;
        }
        if (e->type == SDL_CONTROLLERBUTTONDOWN || e->type == SDL_CONTROLLERBUTTONUP) {
            const bool down = e->type == SDL_CONTROLLERBUTTONDOWN;
            const Uint8 b = e->cbutton.button;
            const int side = v2_coop_pad_joycon_side((int)e->cbutton.which);
            const bool sl = ((side < 0 || side == 0) && b == SDL_CONTROLLER_BUTTON_PADDLE2) ||
                            ((side > 0 || side == 0) && b == SDL_CONTROLLER_BUTTON_PADDLE3);
            const bool sr = ((side < 0 || side == 0) && b == SDL_CONTROLLER_BUTTON_PADDLE4) ||
                            ((side > 0 || side == 0) && b == SDL_CONTROLLER_BUTTON_PADDLE1);
            if (sl || b == SDL_CONTROLLER_BUTTON_B || b == SDL_CONTROLLER_BUTTON_BACK) {
                if (down) {
                    g_mgba_browser_active = false;
                    g_mgba_browser_axis = 0;
                    set_emulator_session_active(false);
                    v2_ui_game_paused.store(false, std::memory_order_release);
                }
                return true;
            }
            if (b == SDL_CONTROLLER_BUTTON_DPAD_UP) {
                if (down) g_mgba_emu.move_selection(-1);
                return true;
            }
            if (b == SDL_CONTROLLER_BUTTON_DPAD_DOWN) {
                if (down) g_mgba_emu.move_selection(1);
                return true;
            }
            if (sr || b == SDL_CONTROLLER_BUTTON_A) {
                if (down && g_mgba_emu.rom_count() > 0) launch_mgba_selected_rom();
                return true;
            }
            return true;
        }
        if (e->type == SDL_CONTROLLERAXISMOTION) {
            if (e->caxis.axis == SDL_CONTROLLER_AXIS_LEFTY) {
                const int direction = e->caxis.value < -16000 ? -1 : (e->caxis.value > 16000 ? 1 : 0);
                if (direction != 0 && direction != g_mgba_browser_axis) g_mgba_emu.move_selection(direction);
                g_mgba_browser_axis = direction;
            }
            return true;
        }
        return false;
    }
    if (g_mgba_active && g_mgba_emu.active()) {
        if (e->type == SDL_CONTROLLERDEVICEREMOVED) {
            g_mgba_emu.release_all_keys();
            return true;
        }
        if (e->type == SDL_CONTROLLERBUTTONDOWN || e->type == SDL_CONTROLLERBUTTONUP) {
            const bool down = e->type == SDL_CONTROLLERBUTTONDOWN;
            const Uint8 b = e->cbutton.button;
            const int side = v2_coop_pad_joycon_side((int)e->cbutton.which);
            const bool sl = ((side < 0 || side == 0) && b == SDL_CONTROLLER_BUTTON_PADDLE2) ||
                            ((side > 0 || side == 0) && b == SDL_CONTROLLER_BUTTON_PADDLE3);
            const bool sr = ((side < 0 || side == 0) && b == SDL_CONTROLLER_BUTTON_PADDLE4) ||
                            ((side > 0 || side == 0) && b == SDL_CONTROLLER_BUTTON_PADDLE1);
            if (sl) g_mgba_emu.handle_pad(SDL_CONTROLLER_BUTTON_BACK, down);
            else if (sr) g_mgba_emu.handle_pad(SDL_CONTROLLER_BUTTON_START, down);
            else g_mgba_emu.handle_pad(b, down);
            return true;
        }
        if (e->type == SDL_CONTROLLERAXISMOTION) {
            g_mgba_emu.handle_axis(e->caxis.axis, e->caxis.value);
            return true;
        }
        return false;
    }
    if (g_sameboy_active) {
        if (e->type == SDL_CONTROLLERBUTTONDOWN || e->type == SDL_CONTROLLERBUTTONUP) {
            const bool down = e->type == SDL_CONTROLLERBUTTONDOWN;
            const Uint8 b = e->cbutton.button;
            const int side = v2_coop_pad_joycon_side((int)e->cbutton.which);
            const bool sl = ((side < 0 || side == 0) && b == SDL_CONTROLLER_BUTTON_PADDLE2) ||
                            ((side > 0 || side == 0) && b == SDL_CONTROLLER_BUTTON_PADDLE3);
            const bool sr = ((side < 0 || side == 0) && b == SDL_CONTROLLER_BUTTON_PADDLE4) ||
                            ((side > 0 || side == 0) && b == SDL_CONTROLLER_BUTTON_PADDLE1);

            // Detached Joy-Con SL/SR use the same mapping as mGBA:
            // SL=SELECT, SR=START. L3/R3 were consumed above.
            if (sl) g_sameboy_emu.set_key(GB_KEY_SELECT, down);
            else if (sr) g_sameboy_emu.set_key(GB_KEY_START, down);
            else g_sameboy_emu.handle_pad(b, down);
            return true;
        }
        if (e->type == SDL_CONTROLLERAXISMOTION) {
            g_sameboy_emu.handle_axis(e->caxis.axis, e->caxis.value);
            return true;
        }
        return false; // allow SDL_QUIT and non-controller events to reach the main dispatcher
    }
#endif
#endif // LOST_VIKINGS_SWITCH

    if (e->type == SDL_CONTROLLERDEVICEREMOVED) {
        reset_pad_navigation();
        return false;
    }

    if (e->type == SDL_CONTROLLERBUTTONDOWN || e->type == SDL_CONTROLLERBUTTONUP) {
        const Uint8 b = e->cbutton.button;
        if (v2_ui_password_screen_active.load(std::memory_order_acquire) &&
            b == SDL_CONTROLLER_BUTTON_START) return true;
    }

    if (e->type == SDL_CONTROLLERAXISMOTION) {
        const int side = v2_coop_pad_joycon_side(e->caxis.which);
        const bool joycon = side != 0;
        const Uint8 axis = e->caxis.axis;

        const bool lx = axis == SDL_CONTROLLER_AXIS_LEFTX;
        const bool ly = axis == SDL_CONTROLLER_AXIS_LEFTY;
        const bool rx = axis == SDL_CONTROLLER_AXIS_RIGHTX;
        const bool ry = axis == SDL_CONTROLLER_AXIS_RIGHTY;

        if (!lx && !ly && !rx && !ry) return false;
        if (joycon && (rx || ry)) return false;

        // During the native inventory the right stick is a dedicated cursor.
        // Its synthetic direction edges never enter gameplay movement.
        if (v2_ui_inventory_open.load(std::memory_order_acquire) &&
            !v2_ui_menu_open.load(std::memory_order_acquire)) {
            if (v2_coop_pad_player_index((int)e->caxis.which) != 0)
                return false; // only P1 owns the shared inventory cursor
            if (rx || ry) {
                if (rx) g_inventory_nav_ax = e->caxis.value;
                else g_inventory_nav_ay = e->caxis.value;
                inventory_nav_press(inventory_nav_of_stick());
                return true;
            }
            // Left stick belongs to the live player while the right stick
            // keeps its independent inventory cursor/repeat state.
            return false;
        }

    }

    return false;
}

void v2_ui_pad_tick() {
    const uint32_t now = SDL_GetTicks();
    if (v2_ui_inventory_open.load(std::memory_order_acquire) &&
        !v2_ui_menu_open.load(std::memory_order_acquire)) {
        if (g_inventory_stick_nav != NAV_NONE &&
            g_inventory_nav_next_ms != 0 &&
            (int32_t)(now - g_inventory_nav_next_ms) >= 0) {
            v2_ui_inventory_nav_edges.fetch_or(
                inventory_nav_bit(g_inventory_stick_nav), std::memory_order_release);
            g_inventory_nav_next_ms = now + NAV_REPEAT_MS;
        }
    } else if (g_inventory_stick_nav != NAV_NONE) {
        g_inventory_nav_ax = g_inventory_nav_ay = 0;
        g_inventory_stick_nav = NAV_NONE;
        g_inventory_nav_next_ms = 0;
        v2_ui_inventory_nav_edges.store(0, std::memory_order_release);
    }

}

// Keyboard only: the controller events go through the event loop's controller case, which
// calls v2_ui_handle_pad AND the pads' state machine for every event (an early dispatch here
// starved the state machine of the events taken by the menu — a d-pad direction released
// inside the menu stayed "held" and its next press after the menu produced no edge).
bool v2_ui_handle_event(const SDL_Event* e) {
    if (e->type != SDL_KEYDOWN && e->type != SDL_KEYUP) return false;
    if (e->type == SDL_KEYDOWN && v2_ui_password_screen_active.load(std::memory_order_acquire))
        v2_ui_password_error.store(false, std::memory_order_release);
    v2_options_ensure_loaded();
    const SDL_Keycode k = e->key.keysym.sym;
    const bool down = e->type == SDL_KEYDOWN, rep = e->key.repeat != 0;
    if (v2_ui_inventory_open.load(std::memory_order_acquire) &&
        !v2_ui_menu_open.load(std::memory_order_acquire) && down && !rep) {
        uint16_t nav = 0;
        switch (k) {
        case SDLK_UP: case SDLK_KP_8: nav = 0x0800; break;
        case SDLK_DOWN: case SDLK_KP_2: nav = 0x0400; break;
        case SDLK_LEFT: case SDLK_KP_4: nav = 0x0200; break;
        case SDLK_RIGHT: case SDLK_KP_6: nav = 0x0100; break;
        default: break;
        }
        if (nav) v2_ui_inventory_nav_edges.fetch_or(nav, std::memory_order_release);
    }
    if (down && k == SDLK_ESCAPE &&
        v2_ui_password_screen_active.load(std::memory_order_acquire)) {
        v2_ui_password_screen_active.store(false, std::memory_order_release);
        v2_ui_password_error.store(false, std::memory_order_release);
        v2_ui_title_password_request.store(false, std::memory_order_release);
    }
    return false;
}

bool v2_ui_draw(uint32_t* rgba, int w, int h, SDL_PixelFormat* fmt, bool transparent) {
    g_ui_transparent = transparent;
    bool drew = false;
#ifdef LOST_VIKINGS_SWITCH
    static bool options_loaded_once = false;
    if (!options_loaded_once) {
        options_loaded_once = true;
        v2_options_ensure_loaded();
    }
#endif
    const bool hc=v2_options.ui_high_contrast.load();
    const uint32_t WHITE=SDL_MapRGBA(fmt,255,255,255,255);
    const uint32_t YELLOW=hc?SDL_MapRGBA(fmt,80,255,255,255):SDL_MapRGBA(fmt,255,230,80,255);
    const uint32_t GREY=hc?WHITE:SDL_MapRGBA(fmt,160,160,160,255);
    if (v2_ui_password_screen_active.load(std::memory_order_acquire) &&
        !v2_ui_menu_open.load(std::memory_order_acquire) && w > 40 && h > 28) {
        // Keep the native DOS password text/glyphs untouched; this thin chrome
        // only labels the page and explains the existing controls.
        darken_box(rgba, w, h, fmt, 0, 0, w, 13);
        put_text(rgba, w, h, fmt, 7, 3,
                 ui_text("PASSWORD", "SENHA"), YELLOW);
        const char* help = v2_ui_password_error.load(std::memory_order_acquire)
            ? ui_text("CODE NOT FOUND - TRY AGAIN", "CODIGO NAO ENCONTRADO - TENTE NOVAMENTE")
            : ui_text("4-LETTER LEVEL CODE", "CODIGO DE FASE COM 4 LETRAS");
        put_text(rgba, w, h, fmt, w - utf8_length(help) * 6 - 8, 3, help,
                 v2_ui_password_error.load(std::memory_order_relaxed) ? YELLOW : GREY);
        darken_box(rgba, w, h, fmt, 0, h - 12, w, 12);
        put_text(rgba, w, h, fmt, 7, h - 9,
                 ui_text("USE THE ORIGINAL PASSWORD CONTROLS",
                         "USE OS CONTROLES NATIVOS DA SENHA"), WHITE);
        drew = true;
    }
#if defined(LOST_VIKINGS_SWITCH) && !defined(LOST_VIKINGS_PUBLIC_BUILD)
    if (g_sameboy_active && g_sameboy_emu.active() && rgba && fmt && w > 0 && h > 0) {
        const uint32_t black = SDL_MapRGBA(fmt, 0, 0, 0, 255);
        const uint32_t white = SDL_MapRGBA(fmt, 255, 255, 255, 255);
        const std::size_t count = (std::size_t)w * (std::size_t)h;
        for (std::size_t i = 0; i < count; ++i) rgba[i] = black;
        g_sameboy_emu.step();
        g_sameboy_emu.draw(rgba, w, h, fmt);
        put_text(rgba, w, h, fmt, 8, h - 12,
                 ui_text("L3 TO RETURN", "L3 PARA VOLTAR"), white);
        return true;
    }
    if (g_mgba_browser_active && rgba && fmt && w > 0 && h > 0) {
        const uint32_t background = SDL_MapRGBA(fmt, 5, 9, 18, 255);
        const uint32_t yellow = SDL_MapRGBA(fmt, 255, 220, 96, 255);
        const uint32_t white = SDL_MapRGBA(fmt, 235, 240, 248, 255);
        const uint32_t dim = SDL_MapRGBA(fmt, 140, 154, 176, 255);
        const std::size_t pixels = static_cast<std::size_t>(w) * static_cast<std::size_t>(h);
        for (std::size_t i = 0; i < pixels; ++i) rgba[i] = background;

        const int box_x = 8;
        const int box_y = 7;
        const int box_w = w - 16;
        const int box_h = h - 14;
        darken_box(rgba, w, h, fmt, box_x, box_y, box_w, box_h);
        put_text(rgba, w, h, fmt, box_x + 10, box_y + 7, "mGBA  /  GAME BOY ADVANCE", yellow);

        const std::size_t count = g_mgba_emu.rom_count();
        char count_text[64];
        snprintf(count_text, sizeof count_text, ui_text("%lu GBA ROM(S) FOUND", "%lu ROM(S) GBA ENCONTRADA(S)"), static_cast<unsigned long>(count));
        put_text(rgba, w, h, fmt, box_x + 10, box_y + 18, count_text, dim);

        const int row_top = box_y + 34;
        int visible_rows = (box_h - 58) / 12;
        if (visible_rows < 1) visible_rows = 1;
        const std::size_t selected = g_mgba_emu.selected_index();
        const std::size_t first = count > 0 ? (selected / static_cast<std::size_t>(visible_rows)) * static_cast<std::size_t>(visible_rows) : 0;
        if (count == 0) {
            put_text(rgba, w, h, fmt, box_x + 12, row_top + 8,
                     ui_text("NO .GBA OR .AGB FILES FOUND", "NENHUMA ROM .GBA OU .AGB ENCONTRADA"), white);
            put_text(rgba, w, h, fmt, box_x + 12, row_top + 22,
                     ui_text("COPY GBA ROMS INTO /roms", "COPIE AS ROMS GBA PARA /roms"), dim);
        } else {
            for (int row = 0; row < visible_rows; ++row) {
                const std::size_t index = first + static_cast<std::size_t>(row);
                if (index >= count) break;
                const int y = row_top + row * 12;
                const bool is_selected = index == selected;
                if (is_selected) darken_box(rgba, w, h, fmt, box_x + 6, y - 1, box_w - 12, 11);
                char name[160];
                snprintf(name, sizeof name, "%c %s", is_selected ? '>' : ' ', g_mgba_emu.rom_name(index));
                const int max_chars = (box_w - 26) / 6;
                if (max_chars > 0 && static_cast<int>(std::strlen(name)) > max_chars) name[max_chars] = '\0';
                put_text(rgba, w, h, fmt, box_x + 12, y, name, is_selected ? yellow : white);
            }
        }
        put_text(rgba, w, h, fmt, box_x + 10, h - 17,
                 ui_text("D-PAD/STICK NAV   A OPEN   B/R3 BACK", "DIRECIONAL/ANALOGICO   A ABRIR   B/R3 VOLTAR"), white);
        return true;
    }
    if (g_mgba_active && g_mgba_emu.active() && rgba && fmt && w > 0 && h > 0) {
        const uint32_t black = SDL_MapRGBA(fmt, 0, 0, 0, 255);
        const uint32_t white = SDL_MapRGBA(fmt, 255, 255, 255, 255);
        const std::size_t count = static_cast<std::size_t>(w) * static_cast<std::size_t>(h);
        for (std::size_t i = 0; i < count; ++i) rgba[i] = black;
        g_mgba_emu.step();
        g_mgba_emu.draw(rgba, w, h, fmt);
        put_text(rgba, w, h, fmt, 8, h - 12, ui_text("R3 TO RETURN", "R3 PARA VOLTAR"), white);
        return true;
    }
#endif
    return drew;
}
