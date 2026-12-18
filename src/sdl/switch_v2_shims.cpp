#include <cstdlib>
#include <cstdio>
#include "v2_boot_trace.h"

#ifdef LOST_VIKINGS_SWITCH
#include <switch.h>

// devkitPro SDL2's Switch joystick backend calls this system applet whenever
// an Npad changes its style. Interpose only this call: SDL/libnx keep their
// full HID ID range, while the system pairing UI offers at most three players.
extern "C" Result __real_hidLaShowControllerSupportForSystem(
    HidLaControllerSupportResultInfo* result_info,
    const HidLaControllerSupportArg* arg,
    bool flag);

extern "C" Result __wrap_hidLaShowControllerSupportForSystem(
    HidLaControllerSupportResultInfo* result_info,
    const HidLaControllerSupportArg* arg,
    bool flag) {
    if (!arg) {
        v2_boot_trace("CONTROLLERS: system applet args=null max unchanged");
        return __real_hidLaShowControllerSupportForSystem(result_info, arg, flag);
    }

    HidLaControllerSupportArg limited = *arg;
    const int requested_max = (int)limited.hdr.player_count_max;
    if (limited.hdr.player_count_max > 3) {
        limited.hdr.player_count_max = 3;
    }
    if (limited.hdr.player_count_min > limited.hdr.player_count_max) {
        limited.hdr.player_count_min = limited.hdr.player_count_max;
    }

    char msg[144];
    std::snprintf(msg, sizeof(msg),
                  "CONTROLLERS: system applet player limit %d -> %d",
                  requested_max, (int)limited.hdr.player_count_max);
    v2_boot_trace(msg);
    std::fprintf(stderr, "%s\n", msg);
    return __real_hidLaShowControllerSupportForSystem(result_info, &limited, flag);
}
#endif
extern "C" int v2_main(int argc, char* argv[]) __attribute__((weak));

bool g_debug_mode = false;
int g_v2only_max_frames = 0;

void v2_only_clean_exit(const char* why) {
    char msg[160];
    std::snprintf(msg, sizeof(msg), "EXIT: v2_only_clean_exit why=%s", why ? why : "null");
    v2_boot_trace(msg);
    std::fprintf(stderr, "%s\n", msg);
    std::fflush(stderr);
    std::exit(0);
}

int main(int argc, char* argv[]) {
    if (v2_main) {
        return v2_main(argc, argv);
    }
    return 0;
}
