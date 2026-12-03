#!/bin/sh

set -e
cd "$(dirname "$0")"
mkdir -p enduser
llvm-dlltool -m i386 -k -d build/kernel32.def -l build/kernel32.lib
llvm-dlltool -m i386 -k -d build/user32.def   -l build/user32.lib
llvm-dlltool -m i386 -k -d build/winmm.def    -l build/winmm.lib
clang --target=i686-pc-windows-msvc -O2 -Wall -Wextra -Wno-unused-function -ffreestanding -fno-builtin -nostdlib -DSA_ENDUSER \
      -c src/sa_runtime.c -o build/sa_runtime_eu.obj
lld-link /dll /entry:DllMain@12 /nodefaultlib /subsystem:windows /out:enduser/SADestruction.asi \
         build/sa_runtime_eu.obj build/kernel32.lib build/user32.lib build/winmm.lib
rm -f enduser/SADestruction.lib build/*.obj build/*.lib
echo "OK: enduser/SADestruction.asi"
