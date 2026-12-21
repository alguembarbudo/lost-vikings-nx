#include "v2_boot_trace.h"
// V2_ONLY entry point — replaces orig m2c main entry.
// No m2c-decompiled code is linked. v2 phase functions handle game on shadow DS.

// (VI.4) Windows: SDL2 renames main to SDL_main and expects its own WinMain
// bootstrap; the test-mode entry (asm.cpp) never includes SDL.h before
// main so it dodges this — V2_ONLY must opt out explicitly.
#define SDL_MAIN_HANDLED
#include "v2_midi.h"   // UX stage 11: V2_MIDI_DUMP is written before the _exit paths
#include "v2_sc55.h"   // UX stage 11: the SC-55 module boots before the game thread starts
#include "v2_mt32.h"   // UX stage 11: the MT-32 world (chunks, Munt) comes up before the game thread starts
#include "v2_ui.h"     // v2_options
#include <SDL2/SDL.h>
#include "v2_timing.h"
#include <cstdio>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>
#include "v2_input_recorder.h"
#include "v2_keymap.h"
#include "v2_coop.h"          // UX stage 8: --coop=N
#include "v2_net.h"           // UX stage 8 step 3: --host / --join / --delay
#include "v2_gamestate.h"   // stage 4 II.c: evac refresh after teleport load
#include "render_v2.h"   // V2_EXE_STATIC_SIZE
#include <csignal>
#ifdef _WIN32
// The console's output code page (main): SetConsoleOutputCP, and GetConsoleMode/GetStdHandle for the test
// whether the log reaches a console at all. WIN32_LEAN_AND_MEAN leaves out the halves of <windows.h> nothing
// here uses (winsock.h, ole2.h, shellapi.h, mmsystem.h, ...) and with them a third of the macro record the
// -ggdb3 build writes into the object (.debug_macro of v2_main.o: 1169 KB against 1557 KB with the full
// header, 506 KB without it). NOMINMAX is not needed: libstdc++'s os_defines.h for the mingw target defines
// it already, so <windows.h> never defines min/max in a C++ unit here (a second definition only draws a warning).
#define WIN32_LEAN_AND_MEAN
#include <windows.h>  // SetConsoleOutputCP
#else
#include <unistd.h>   // _exit (glibc pulls it in through other headers, other libcs do not)
#endif
extern int v2_dbg_pre_vm_iter;   // game-frame counter (v2_vm.cpp), C++ linkage — declared once at file scope (clang rejects block externs inside extern "C" functions)

extern bool need_quit;

static void sigint_handler(int) {
    need_quit = true;
}
extern void render_init_v2(void* state);
extern void sound_init();
void v2_fatal_box_at_exit(void);   // v2_vm.cpp: a fatal exit raised by the game thread (sub_10dba) shows its console text in a message box here, on the presenter thread
extern SDL_threadID v2_main_thread_id;   // v2_vm.cpp: the thread a message box belongs to

// v2 phase dispatcher: V2Phase enum + v2_signal_phase come from render_v2.h.
extern void v2_set_m2c_base(void* base);
extern void v2_vm_init_shadow_early(uint16_t ds_val);
extern void v2_run_animation_vm(uint16_t ds_val);
extern void v2_vm_verify_after_init(uint16_t ds_val);
extern void v2_game_thread_start();
extern void v2_game_thread_stop();

// Stubs for missing m2c globals (referenced by v2_vm.cpp / render.cpp etc).
namespace m2c {
    struct _STATE {};
    static _STATE _the_state;
    _STATE* k_state = &_the_state;
}

// Static EXE data: exe_static.bin is dumped from test-mode m2c::m[0..0x29F00]
// after the C++ Initializer in vikings.exe.cpp populates it. Without this data,
// seg001 text/menu region (+0x9480) is zero, sub_12529 reads width=0, sub_12388
// LOOPs cx=0xFFFE = 65k iterations → hang.
// V2_EXE_STATIC_SIZE comes from render_v2.h (shared with v2_resolve_segment's
// V2_ONLY fallback classifier).
static uint8_t v2_m2c_buf[0x100000] = {0};

// #104: LVX1 trailer parser lives in v2_vm.cpp (file-scope extern "C" —
// a block-scope extern would mangle as C++ and fail to link).
extern "C" void v2_lvx_load(const uint8_t* img, uint32_t size);

// The console content pack (the SNES / Genesis material of the UX plan —
// tools/assets/build_content.py, `make content`): a content/ directory with
// .compiled/ and exe_static.bin, beside the executable or in the working
// directory, is the asset store when neither V2_ASSETS_DIR nor V2_EXE_STATIC
// is set; either variable keeps precedence and disables the lookup for both
// (the store and the image must come from one tree). V2_CONTENT=0 turns the
// lookup off — the A/B benches of tests/ run the canon content from the repo
// root, where content/ may sit.
extern "C" void v2_assets_set_dir(const char* dir);   // v2_assets.cpp
static std::string g_content_dir;

static bool v2_content_dir_ok(const std::string& dir) {
    FILE* a = fopen((dir + "/.compiled/0000.bin").c_str(), "rb");
    FILE* b = fopen((dir + "/exe_static.bin").c_str(), "rb");
    if (a) fclose(a);
    if (b) fclose(b);
    return a && b;
}

static void v2_find_content() {
    const char* a = getenv("V2_ASSETS_DIR");
    const char* e = getenv("V2_EXE_STATIC");
    const char* c = getenv("V2_CONTENT");
    if ((a && *a) || (e && *e)) return;
    if (c && *c == '0') return;
    std::vector<std::string> cands;
    cands.push_back("content");
    char* base = SDL_GetBasePath();
    if (base) { cands.push_back(std::string(base) + "content"); SDL_free(base); }
    for (const std::string& d : cands) {
        if (v2_content_dir_ok(d)) { g_content_dir = d; break; }
    }
    if (g_content_dir.empty()) return;
    v2_assets_set_dir((g_content_dir + "/.compiled").c_str());
    printf("console content pack %s (V2_CONTENT=0 plays the archive as is)\n",
           g_content_dir.c_str());
}

static FILE* v2_open_static_basepath(const char* name, const char* mode) {
    FILE* f = fopen(name, mode);
    if (f) return f;

    const int cwd_error = errno;
    { char sp[512]; snprintf(sp, sizeof sp, "sdmc:/switch/lost-vikings-nx/%s", name);
      FILE* fs = fopen(sp, mode);
      v2_boot_trace(fs ? "STATIC: sdmc OK" : "STATIC: sdmc FALHOU");
      if (fs) return fs; }
    char* base = SDL_GetBasePath();

    if (base) {
        char fullpath[4096];
        snprintf(fullpath, sizeof(fullpath), "%s%s", base, name);
        f = fopen(fullpath, mode);
        SDL_free(base);
        if (f) return f;
    }

    errno = cwd_error;
    return nullptr;
}

// V2_OPEN_STATIC_BASEPATH
static void v2_load_static_data() {
    // V2_EXE_STATIC: alternate image path (task #108 — the dialog texts
    // live in seg001 of this image; the editor plays patched copies);
    // else the content pack's image, else exe_static.bin of the working directory.
    const char* p = getenv("V2_EXE_STATIC");
    const bool explicit_path = (p && *p);
    const bool content_path = !explicit_path && !g_content_dir.empty();

    const std::string path = explicit_path ? std::string(p)
                           : content_path ? g_content_dir + "/exe_static.bin"
                           : std::string("exe_static.bin");

    FILE* f = (explicit_path || content_path)
              ? fopen(path.c_str(), "rb")
              : v2_open_static_basepath("exe_static.bin", "rb");
    if (!f) {
        fprintf(stderr,
            "V2_ONLY: exe_static.bin not found — text/menu rendering will hang.\n"
            "  Run default build once: `make -j$(nproc) && ./vikings` to generate it,\n"
            "  then rebuild with `V2_ONLY=1 make`.\n");
        return;
    }
    size_t n = fread(v2_m2c_buf, 1, V2_EXE_STATIC_SIZE, f);
    { char m[160]; snprintf(m, sizeof m, "STATIC: exe_static.bin n=%zu b9480=%02X%02X%02X%02X", n, v2_m2c_buf[0x9480], v2_m2c_buf[0x9481], v2_m2c_buf[0x9482], v2_m2c_buf[0x9483]); v2_boot_trace(m); }
    // The quit prompt and the title menu row read "QUIT TO DOS" in the
    // original text bank; the console has no DOS, so they are shortened to
    // "QUIT" here (the first two occurrences in the image: the "QUIT TO DOS?"
    // prompt and the standalone menu record). The villains' line later in the
    // bank uses the same record and reads "QUIT" too.
    {
        static const char FROM1[] = "QUIT TO DOS?";
        static const char TO1[]   = "QUIT?       ";
        static const char FROM2[] = "QUIT TO DOS";
        static const char TO2[]   = "QUIT       ";
        long at1 = -1, at2 = -1;
        for (size_t i = 0; i + sizeof(FROM1) - 1 <= n; i++) {
            if (memcmp(v2_m2c_buf + i, FROM1, sizeof(FROM1) - 1) == 0) {
                memcpy(v2_m2c_buf + i, TO1, sizeof(FROM1) - 1);
                at1 = (long)i;
                break;
            }
        }
        for (size_t i = 0; i + sizeof(FROM2) - 1 <= n; i++) {
            if (memcmp(v2_m2c_buf + i, FROM2, sizeof(FROM2) - 1) == 0) {
                memcpy(v2_m2c_buf + i, TO2, sizeof(FROM2) - 1);
                at2 = (long)i;
                break;
            }
        }
        char m[80]; snprintf(m, sizeof m, "QUIT-TEXT: prompt %ld menu %ld", at1, at2); v2_boot_trace(m);
    }
    // #104: LVX1 trailer (extra level slots + their passwords) — it sits
    // PAST the 0x29F00 image, so it must be read separately (the fread
    // above stops exactly at the image size). Absent -> tn == 0 -> no-op.
    uint8_t lvx_tail[4096];
    size_t tn = fread(lvx_tail, 1, sizeof(lvx_tail), f);
    fclose(f);
    if (tn) v2_lvx_load(lvx_tail, (uint32_t)tn);
    else    v2_lvx_load(v2_m2c_buf, (uint32_t)n);
    printf("V2_ONLY: loaded %zu bytes from %s (seg001 sample @0x9480: "
           "%02X %02X %02X %02X)\n",
           n, path.c_str(), v2_m2c_buf[0x9480], v2_m2c_buf[0x9481], v2_m2c_buf[0x9482], v2_m2c_buf[0x9483]);
}

// --debug CLI flag: enable orig debug-build cheats (F4 INT 3, F5/F6 level cheats).
// Mirrors orig DOS conditional gated by word_286E2 (ds:0x202) being non-zero.
extern bool g_debug_mode;

// №59: --max-frames limit for plain V2_ONLY builds (0 = unlimited). The
// HEADLESS hook keeps its own enforcement; this one stops the main loop.
extern int g_v2only_max_frames;   // read by the frame-boundary stop (v2_vm.cpp) and the main-loop fallback below

extern "C" int v2_state_save(const char*);   // v2_vm.cpp (direction V step 2)
extern "C" void headless_golden_dump(void);  // v2_gamestate.cpp (all builds)
extern "C" int v2_state_load(const char*);
extern "C" void v2_midi_shutdown(void);      // v2_midi.cpp (UX stage 11)
extern uint8_t* v2_vm_get_shadow_ds(); // C++ linkage, matching render_v2.h


extern "C" int v2_main(int argc, char* argv[]) {
    v2_boot_trace("ENTRY: v2_main");
#ifdef _WIN32
    // The Windows game build is a console program (-mconsole: the Makefile's choice over SDL2main's WinMain),
    // so the log goes to a console window — the one the game is started from, or its own for a double-clicked
    // exe. A console decodes what is written to it by its output code page, by default the system's OEM page
    // (437 on an English Windows, 850, 866), while the engine's string literals are UTF-8: the em dash E2 80 94
    // showed as `ΓÇö` (437), the arrows and the ± of the log likewise; 65001 makes the console decode UTF-8.
    // The page is the console's property, not the process's — a console the game was started from keeps it
    // after the game exits, as after `chcp 65001`; the console of a double-clicked exe closes with the game —
    // so it is changed only when the log actually reaches a console: GetConsoleMode succeeds on a console
    // handle alone and fails on a file, a pipe or no handle at all (`vikings.exe > log.txt` with the errors
    // still on the window sets it as before; both streams redirected leave the window as it was — the bytes
    // in the file are UTF-8 either way).
    {
        DWORD con_mode;
        if (GetConsoleMode(GetStdHandle(STD_OUTPUT_HANDLE), &con_mode) || GetConsoleMode(GetStdHandle(STD_ERROR_HANDLE), &con_mode))
            SetConsoleOutputCP(CP_UTF8); // output code page to UTF-8
    }
#endif
    // stdout line-buffered in every build: a run log that captures stdout and stderr
    // together otherwise gets a stdout buffer chunk written in the middle of a line
    // ("sub_171dc: si=... dx=d4" + a stderr line + the rest), and a debug line falls
    // out of every grep; a line is now written whole at its newline.
    setvbuf(stdout, nullptr, _IOLBF, 1 << 16);
    v2_main_thread_id = SDL_ThreadID();
    printf("V2_ONLY: starting standalone v2 build (no m2c)\n");
    v2_find_content();   // before any chunk read: the store is settled at its first use

    const char* record_input = nullptr;
    const char* replay_input = nullptr;
    const char* keymap_path  = nullptr;
    bool strict_replay = false;
    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--debug") == 0) {
            g_debug_mode = true;
            fprintf(stderr, "[v2_main] --debug enabled: F4/F5/F6 cheats active\n");
        } else if (strncmp(argv[i], "--record-input=", 15) == 0) {
            record_input = argv[i] + 15;
        } else if (strncmp(argv[i], "--replay-input=", 15) == 0) {
            replay_input = argv[i] + 15;
        } else if (strcmp(argv[i], "--replay-strict") == 0) {
            strict_replay = true;
        } else if (strncmp(argv[i], "--keymap=", 9) == 0) {
            keymap_path = argv[i] + 9;
        } else if (strncmp(argv[i], "--coop=", 7) == 0) {
            // UX stage 8: 2 or 3 players in one game (v2_coop.h); 1 = the original
            v2_coop_set_players(atoi(argv[i] + 7));
            fprintf(stderr, "[v2_main] --coop: %d players\n", atoi(argv[i] + 7));
        } else if (strncmp(argv[i], "--player=", 9) == 0) {
            // UX stage 8 step 2: the player this client presents (1..3; the
            // camera and the badge); step 3's lobby sets it from the host
            int pl = atoi(argv[i] + 9);
            g_v2_local_player = (pl < 1) ? 0 : (pl > V2_COOP_MAX) ? V2_COOP_MAX - 1 : pl - 1;
            fprintf(stderr, "[v2_main] --player: this client is player %d\n", g_v2_local_player + 1);
        }
        else if (strncmp(argv[i], "--max-frames=", 13) == 0) {
            // №59: parsed in ALL V2_ONLY builds (used to be HEADLESS-only —
            // a plain V2_ONLY replay silently ignored the limit and ran on).
            g_v2only_max_frames = atoi(argv[i] + 13);
#ifdef HEADLESS
            extern int g_headless_max_frames;
            g_headless_max_frames = g_v2only_max_frames;
#endif
        }
#ifdef HEADLESS
        else if (strncmp(argv[i], "--dump-dir=", 11) == 0) {
            extern const char* g_headless_dump_dir;
            g_headless_dump_dir = argv[i] + 11;
        }
#endif
    }

    SDL_SetMainReady();   // pairs with SDL_MAIN_HANDLED above

    // Load keymap before recorder init (recorder consults v2_keymap).
    v2_keymap_load(keymap_path);

    // SIGINT (Ctrl-C) → graceful shutdown.
    signal(SIGINT, sigint_handler);
    signal(SIGTERM, sigint_handler);

    // Init SDL window + sound (only v2 window — orig render not needed since m2c disabled)
    v2_boot_trace("MAIN: antes de render_init_v2");
    render_init_v2(nullptr);
    v2_boot_trace("MAIN: depois de render_init_v2");
    v2_boot_trace("MAIN: antes de sound_init");
    sound_init();
    v2_boot_trace("MAIN: depois de sound_init");
    // UX stage 11: the SC-55 option boots its module now, ahead of the game's
    // first music (the firmware needs 0.2 s on the SC-55mk2, 2 s on the SC-55
    // v1.21); until it is up the OPL render stays audible (the boot gate in
    // v2_sc55). A failure is reported by v2_ui_service's own attempt (toast, back to PC).
    v2_options_ensure_loaded();
    if (v2_options.sound_mode.load() == 2) v2_sc55_start();
    // the MT-32 world likewise: the chunks and Munt (the ROMs) before the driver
    // boots, so the module carries the music from its first note (v2_mt32_prepare)
    if (v2_options.sound_mode.load() == 3) v2_mt32_prepare();

    // Input record/replay (V2_ONLY only). File format is SDL-independent.
    v2_input_recorder_init(record_input, replay_input, strict_replay ? 1 : 0);


    // Load baked static EXE data, then point v2 base at it.
    v2_boot_trace("MAIN: antes de v2_load_static_data");
    v2_load_static_data();
    v2_boot_trace("MAIN: depois de v2_load_static_data");
    v2_set_m2c_base(v2_m2c_buf);
    v2_boot_trace("MAIN: antes de v2_vm_init_shadow_early");
    v2_vm_init_shadow_early(0);
    v2_boot_trace("MAIN: depois de v2_vm_init_shadow_early");
    v2_boot_trace("MAIN: antes de v2_run_animation_vm");
    v2_run_animation_vm(0);
    v2_boot_trace("MAIN: depois de v2_run_animation_vm");
    // --debug shadow_ds[0x202] write happens inside v2_startup() (called from
    // v2_run_animation_vm above). g_debug_mode parsed from argv at top of main.

    // (direction V step 2) teleport: load a full state snapshot before the
    // first frame (the game thread starts below, after the fill, so the fill is
    // single-threaded). With V2_SAVE_STATE also set, save back
    // immediately — the file pair is a byte-roundtrip channel for tests.
    { const char* lp = getenv("V2_LOAD_STATE");
      if (lp) {
          if (v2_state_load(lp)) { fprintf(stderr, "V2: teleport load FAILED\n"); return 1; }
          // Stage 4 II.c: the load rewrote the image wholesale — refresh
          // the evacuated members before the first frame runs.
          v2_gs_evac_refresh(v2_vm_get_shadow_ds());
          const char* sp = getenv("V2_SAVE_STATE");
          if (sp) v2_state_save(sp);
      } }

    // The simulation runs in its own thread (2026-09-15): the frame loop itself lives there
    // (v2_game_thread_func in v2_vm.cpp — the twelve phases of a game frame in the orig's order,
    // the FPS instrumentation, the pacing); this thread is the SDL events and the presenter.
    v2_boot_trace("MAIN: antes de v2_game_thread_start");
    v2_game_thread_start();
    v2_boot_trace("MAIN: depois de v2_game_thread_start");

    // The main thread is the presenter (2026-09-15): the SDL events, the vsync latch, the frame
    // composed from the newest snapshots, the present — until the quit. The frame loop that
    // used to be here (the phases signalled one by one through the barrier, with the FPS
    // instrumentation and the --max-frames fallback) runs in the game thread now
    // (v2_game_thread_func, v2_vm.cpp); the fallback sits in v2_presenter_iteration.
    // Orig timing note kept from that loop (measured on Linux ARM64 by adding a tick counter
    // to render.cpp): the render thread ticked at ≈ 57 Hz (SDL_Delay(15) → ~17.5 ms on the
    // Linux scheduler), one word_3287c DEC per tick → ~17.5 ms per sub_10130 wait, three
    // flips + three waits per game frame ≈ 53 ms ≈ 18.9 FPS.
    v2_presenter_loop();
    v2_fatal_box_at_exit();     // a fatal exit raised by the game thread: the box, then the process leaves (never returns then)

    printf("V2_ONLY: quitting\n");
    v2_game_thread_stop();
    v2_midi_shutdown();   // UX stage 11: V2_MIDI_DUMP
    // Golden end-state channel at the max-frames/window-close exit — same
    // idempotent dump the quit sites call (V2_GOLDEN_DUMP / V2_SAVE_STATE).
    headless_golden_dump();
    return 0;
}
