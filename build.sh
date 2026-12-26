#!/bin/sh
# Usage: LLVM_MINGW=/path/to/llvm-mingw ./build.sh
set -e
cd "$(dirname "$0")"
CC="${LLVM_MINGW:+$LLVM_MINGW/bin/}i686-w64-mingw32-clang"
mkdir -p build
# Fixed link time (v1.3), so that the result is identical to the released file.
SOURCE_DATE_EPOCH=1798317000 "$CC" -O2 -Wall -shared -nostdlib -fno-builtin \
  -fno-stack-protector -o build/RallyXtremeWidescreenFix.asi src/RallyXtremeWidescreenFix.c \
  -lkernel32 -Wl,--entry,_DllMain@12 -Wl,--subsystem,windows
if cmp -s build/RallyXtremeWidescreenFix.asi bin/RallyXtremeWidescreenFix.asi; then
  echo "OK: identical to bin/RallyXtremeWidescreenFix.asi"
else
  echo "Built, but different from bin/RallyXtremeWidescreenFix.asi (other compiler version or changed source?)"
fi
