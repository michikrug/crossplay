#!/bin/sh
# Builds and runs the Bunny pet tests: the core model, the two-slot save record
# and the wall-clock adapter. All freestanding C++17 (PetStore's SD I/O is not
# covered here; the simulator exercises it).
#
#   host-tests/bunnypet/run.sh
set -e
cd "$(dirname "$0")"
BUILD_DIR="${TMPDIR:-/tmp}/$(basename "${CXX:-c++}")-bunnypet-tests-$(cd ../.. && pwd | cksum | cut -d" " -f1)"
mkdir -p "$BUILD_DIR"
SRC=../../src/apps_local
"${CXX:-c++}" -std=c++17 -Wall -Wextra -Werror -O2 \
  $SRC/bunny/PetCore.cpp $SRC/bunny/PetDialogue.cpp $SRC/bunny/PetIdle.cpp $SRC/bunny/PetOuting.cpp $SRC/bunny/PetSave.cpp $SRC/ClockFloor.cpp test_bunnypet.cpp \
  -o "$BUILD_DIR/test_bunnypet"
"$BUILD_DIR/test_bunnypet"
