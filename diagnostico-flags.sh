#!/usr/bin/env bash
cd /c/Users/dias/Downloads/LostVikings-Switch || exit 1

echo "========== FLAGS EFETIVAS DO MAKE =========="
make -f Makefile.switch -pn 2>/dev/null | grep -E '^(CFLAGS|CXXFLAGS|CPPFLAGS|LDFLAGS|PLATFORM_LDFLAGS|PLATFORM_LIBS|SDL|SDL_CFLAGS|SDL_LIBS|CC|CXX) ?[:?+]?=' | head -n 50

echo
echo "========== PRIMEIRAS LINHAS DO BUILD =========="
head -n 35 build-switch.log

echo
echo "========== FLAGS DO SWITCH SPECS =========="
cat /opt/devkitpro/libnx/switch.specs

echo
echo "========== REGRAS BASE DO DEVKITPRO =========="
grep -n -E 'fPIE|fPIC|pie|LDFLAGS|CFLAGS|CXXFLAGS|switch\.specs' /opt/devkitpro/devkitA64/base_rules /opt/devkitpro/libnx/switch_rules

echo
echo "========== ARQUIVOS SDL2 PC =========="
find /opt/devkitpro/portlibs/switch/lib/pkgconfig -maxdepth 1 -iname '*sdl*' -print

echo
echo "========== FIM =========="
