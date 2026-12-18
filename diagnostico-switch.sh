#!/usr/bin/env bash
cd /c/Users/dias/Downloads/LostVikings-Switch || exit 1

export PKG_CONFIG_PATH=/opt/devkitpro/portlibs/switch/lib/pkgconfig

echo "========== COMPILACAO COM -fPIE =========="
make -f Makefile.switch -j2 > build-switch.log 2>&1
codigo=$?

echo
echo "========== ULTIMAS 80 LINHAS =========="
tail -n 80 build-switch.log

echo
echo "========== CODIGO DE SAIDA =========="
echo "$codigo"

echo
echo "========== ARQUIVOS GERADOS =========="
ls -lh vikings.elf vikings.nro 2>&1

exit 0
