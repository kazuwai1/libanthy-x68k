#!/bin/bash
# libanthy for MoFEP device driver: driver dictionary buffer,
# user dictionary (/U) + learning record (/L) via anthy_x68k_set_paths
set -e
cd "$(dirname "$0")"
SRC=anthy-src
SRCS=$(ls $SRC/src-main/*.c $SRC/src-splitter/*.c $SRC/src-worddic/*.c $SRC/src-ordering/*.c $SRC/src-diclib/*.c)
export PATH=$HOME/workspace/elf2x68k/m68k-xelf/bin:$PATH
XCC=$HOME/workspace/elf2x68k/m68k-xelf/bin/m68k-xelf-gcc
mkdir -p x68k-obj-driver
rm -f x68k-obj-driver/*.o
for f in $SRCS; do $XCC -O2 -m68000 -I$SRC -DHAVE_CONFIG_H -DANTHY_X68K -DANTHY_X68K_DRIVER -c "$f" -o "x68k-obj-driver/$(basename ${f%.c}).o"; done
$HOME/workspace/elf2x68k/m68k-xelf/bin/m68k-xelf-ar rcs x68k-obj-driver/libanthy.a x68k-obj-driver/*.o
ls -l x68k-obj-driver/libanthy.a
