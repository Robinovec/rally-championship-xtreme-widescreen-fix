#!/bin/sh
# Usage: LLVM_MINGW=/path/to/llvm-mingw ./build.sh
set -e
cd "$(dirname "$0")"
CC="${LLVM_MINGW:+$LLVM_MINGW/bin/}i686-w64-mingw32-clang"
mkdir -p build
# Fixed link time (v1.2), so that the result is identical to the released file.
SOURCE_DATE_EPOCH=1797794549 "$CC" -O2 -Wall -shared -nostdlib -fno-builtin \
  -fno-stack-protector -o build/RallyXtremeFixCZ.asi src/RallyXtremeFixCZ.c \
  -lkernel32 -Wl,--entry,_DllMain@12 -Wl,--subsystem,windows
if cmp -s build/RallyXtremeFixCZ.asi bin/RallyXtremeFixCZ.asi; then
  echo "OK: identical to bin/RallyXtremeFixCZ.asi"
else
  echo "Built, but different from bin/RallyXtremeFixCZ.asi (other compiler version or changed source?)"
fi
