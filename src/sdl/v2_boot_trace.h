#pragma once
#include <stdio.h>

static inline void v2_boot_trace(const char* message)
{
    FILE* f = fopen("sdmc:/switch/lost-vikings-nx/boot_trace.txt", "a");
    if (!f) return;
    fprintf(f, "%s\n", message);
    fflush(f);
    fclose(f);
}
