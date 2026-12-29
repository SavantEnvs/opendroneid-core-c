#!/usr/bin/env bash
# Builds the sanitized fuzz harnesses (+ standalone reproducers) and the known-answer self test.
set -euo pipefail
[ -n "${SOURCE_DATE_EPOCH:-}" ] || unset SOURCE_DATE_EPOCH
: "${SANITIZER_FLAGS=-fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer}"
: "${DEBUG_FLAGS:=-g -gdwarf-3}"
: "${CC:=clang}" ; : "${CXX:=clang++}" ; : "${LIB_FUZZING_ENGINE:=-fsanitize=fuzzer}"
: "${MAYHEM_JOBS:=$(nproc)}"
: "${COVERAGE_FLAGS=}"
export SANITIZER_FLAGS DEBUG_FLAGS CC CXX LIB_FUZZING_ENGINE MAYHEM_JOBS COVERAGE_FLAGS

cd "$SRC"
# Pinned MAVLink headers (the upstream submodule is empty in a checkout); cached by the Dockerfile.
MAVLINK=/opt/toolchains/deps/mavlink-c-library-v2-4d11a4fc33c386c6a06aba68e7af8aa8b337b9f0/src
B="$SRC/build"
mkdir -p "$B/fuzz" "$B/test"

INC="-I$SRC/libopendroneid -I$SRC/libopendroneidcn -I$SRC/libmav2odid -I$MAVLINK"
LIBSRC="libopendroneid/opendroneid.c libopendroneid/wifi.c libopendroneidcn/opendroneidcn.c libmav2odid/mav2odid.c"
# upstream builds with -fwrapv -fno-delete-null-pointer-checks (CMakeLists.txt); keep them, not its -O0/_FORTIFY_SOURCE.
UPFLAGS="-fwrapv -fno-delete-null-pointer-checks -Wno-address-of-packed-member"

# 1) sanitized project objects, twice: with SanCov (-fsanitize=fuzzer-no-link, for the libFuzzer binaries,
#    so the library itself reports coverage) and without (for the -standalone reproducers).
mkdir -p "$B/fuzz/cov" "$B/fuzz/plain"
COV="-fsanitize=fuzzer-no-link"
[ -n "$LIB_FUZZING_ENGINE" ] || COV=""
objs_cov=(); objs=()
for s in $LIBSRC; do
  n="$(basename "${s%.c}").o"
  $CC $SANITIZER_FLAGS $DEBUG_FLAGS $COV $UPFLAGS -O1 $INC -c "$s" -o "$B/fuzz/cov/$n"
  $CC $SANITIZER_FLAGS $DEBUG_FLAGS $UPFLAGS -O1 $INC -c "$s" -o "$B/fuzz/plain/$n"
  objs_cov+=("$B/fuzz/cov/$n"); objs+=("$B/fuzz/plain/$n")
done
$CXX $SANITIZER_FLAGS $DEBUG_FLAGS -c mayhem/lsan_off.cc -o "$B/fuzz/lsan_off.o"
$CC $SANITIZER_FLAGS $DEBUG_FLAGS -c "$STANDALONE_FUZZ_MAIN" -o "$B/fuzz/standalone_main.o"

# 2) harnesses: fuzzer + standalone
for h in fuzz_message_pack fuzz_nan_action fuzz_odid_decode fuzz_cn46750 fuzz_mav2odid fuzz_mavlink_stream fuzz_wifi_roundtrip; do
  $CC $SANITIZER_FLAGS $DEBUG_FLAGS $COV $UPFLAGS -O1 $INC -c "mayhem/harness/$h.c" -o "$B/fuzz/$h.cov.o"
  $CC $SANITIZER_FLAGS $DEBUG_FLAGS $UPFLAGS -O1 $INC -c "mayhem/harness/$h.c" -o "$B/fuzz/$h.o"
  $CC $SANITIZER_FLAGS $DEBUG_FLAGS $LIB_FUZZING_ENGINE "$B/fuzz/$h.cov.o" "${objs_cov[@]}" "$B/fuzz/lsan_off.o" -lm -o "$SRC/$h"
  $CC $SANITIZER_FLAGS $DEBUG_FLAGS "$B/fuzz/$h.o" "$B/fuzz/standalone_main.o" "${objs[@]}" "$B/fuzz/lsan_off.o" -lm -o "$SRC/$h-standalone"
done

# 3) known-answer self test, project's normal flags, no sanitizers
$CC -O2 -fwrapv -fno-delete-null-pointer-checks -Wno-address-of-packed-member $COVERAGE_FLAGS $INC \
  mayhem/selftest.c $LIBSRC -lm -o "$B/test/selftest"

# 4) upstream's gtest suite (test/unit_odid_wifi_beacon.cpp, registered by gtest_add_tests in test/CMakeLists.txt),
#    normal flags, no sanitizers; the C library is compiled as C and linked in.
mkdir -p "$B/test/obj"
gt=()
for s in libopendroneid/opendroneid.c libopendroneid/wifi.c; do
  o="$B/test/obj/$(basename "${s%.c}").o"
  $CC -O2 -fwrapv -fno-delete-null-pointer-checks -Wno-address-of-packed-member $COVERAGE_FLAGS $INC -c "$s" -o "$o"
  gt+=("$o")
done
$CXX -O2 -fwrapv -fno-delete-null-pointer-checks $COVERAGE_FLAGS -I"$SRC/libopendroneid" \
  test/unit_odid_wifi_beacon.cpp "${gt[@]}" -lgtest -lgtest_main -lpthread -lm -o "$B/test/unit_odid_wifi_beacon"
