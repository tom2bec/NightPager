#!/bin/sh
# Verify the NightPager sideload bundle:
#   dist/libzkgui.so
#   dist/ui/main.ftu
#   dist/ui/audio/ding.mp3
#   dist/ui/audio/alarm.mp3
#   dist/EasyUI.cfg
set -e
cd "$(dirname "$0")/.."

SO="${1:-dist/libzkgui.so}"
FTU="${2:-dist/ui/main.ftu}"
AUDIO="${3:-dist/ui/audio/ding.mp3}"
ALARM="${5:-dist/ui/audio/alarm.mp3}"
CFG="${4:-dist/EasyUI.cfg}"
# Official empty-window stub used by every TC002 .ftu in the references.
FTU_SHA256="cfd891aba792ab2b73681a78a5fa09d69bf7c5a54857ec038493dd3958a6d799"

if [ ! -f "$SO" ]; then
  echo "missing $SO" >&2
  exit 1
fi

info=$(file -b "$SO")
echo "file: $info"

echo "$info" | grep -qi 'ELF 32-bit' || {
  echo "expected ELF 32-bit, got: $info" >&2
  exit 1
}
echo "$info" | grep -qi 'ARM' || {
  echo "expected ARM, got: $info" >&2
  exit 1
}
echo "$info" | grep -qi 'shared object' || {
  echo "expected shared object, got: $info" >&2
  exit 1
}

if [ ! -f "$FTU" ]; then
  echo "missing $FTU" >&2
  exit 1
fi
ftu_size=$(wc -c < "$FTU" | tr -d ' ')
echo "ftu: $FTU ($ftu_size bytes)"
[ "$ftu_size" = "162" ] || {
  echo "expected $FTU to be 162 bytes (official empty stub), got $ftu_size" >&2
  exit 1
}
ftu_head=$(dd if="$FTU" bs=4 count=1 2>/dev/null)
ftu_tail=$(dd if="$FTU" bs=1 skip=158 count=4 2>/dev/null)
[ "$ftu_head" = "ZKSW" ] && [ "$ftu_tail" = "ZKSW" ] || {
  echo "expected $FTU to start and end with ZKSW magic" >&2
  exit 1
}
ftu_hash=$(shasum -a 256 "$FTU" | awk '{print $1}')
[ "$ftu_hash" = "$FTU_SHA256" ] || {
  echo "expected $FTU sha256 $FTU_SHA256, got $ftu_hash" >&2
  exit 1
}
echo "ok: $FTU is the official empty EasyUI stub"

if [ ! -f "$AUDIO" ]; then
  echo "missing $AUDIO" >&2
  exit 1
fi
echo "ok: $AUDIO ($(wc -c < "$AUDIO" | tr -d ' ') bytes)"

if [ ! -f "$ALARM" ]; then
  echo "missing $ALARM" >&2
  exit 1
fi
echo "ok: $ALARM ($(wc -c < "$ALARM" | tr -d ' ') bytes)"

if [ ! -f "$CFG" ]; then
  echo "missing $CFG" >&2
  exit 1
fi
grep -q '"startupLibPath":"/tmp/libzkgui.so"' "$CFG" || {
  echo "$CFG must keep startupLibPath=/tmp/libzkgui.so" >&2
  exit 1
}
grep -q '"resPath":"/tmp/ui/"' "$CFG" || {
  echo "$CFG must keep resPath=/tmp/ui/ (do not point at /res/ui/)" >&2
  exit 1
}
echo "ok: $CFG sideloads from /tmp"

readelf_runs() {
  "$1" -h "$SO" >/dev/null 2>&1
}

READELF=""
if command -v readelf >/dev/null 2>&1 && readelf_runs readelf; then
  READELF="readelf"
elif command -v docker >/dev/null 2>&1 && docker image inspect nightpager-build >/dev/null 2>&1; then
  header=$(docker run --rm --platform linux/amd64 \
    -v "$PWD":/work -w /work nightpager-build \
    readelf -h "$SO")
elif [ -x toolchain/toolchain/bin/arm-linux-gnueabihf-readelf ] && \
     readelf_runs toolchain/toolchain/bin/arm-linux-gnueabihf-readelf; then
  READELF="toolchain/toolchain/bin/arm-linux-gnueabihf-readelf"
else
  echo "readelf not found (install binutils, or build the Docker image first)" >&2
  exit 1
fi

if [ -z "${header-}" ]; then
  header=$($READELF -h "$SO")
fi

echo "$header" | grep -E 'Class|Machine|Type'

echo "$header" | grep -q 'ELF32' || {
  echo "readelf: expected Class ELF32" >&2
  exit 1
}
echo "$header" | grep -q 'ARM' || {
  echo "readelf: expected Machine ARM" >&2
  exit 1
}
echo "$header" | grep -q 'DYN (Shared object file)' || {
  echo "readelf: expected Type DYN (Shared object file)" >&2
  exit 1
}

if [ -n "${READELF}" ]; then
  needed=$($READELF -d "$SO")
else
  needed=$(docker run --rm --platform linux/amd64 \
    -v "$PWD":/work -w /work nightpager-build \
    readelf -d "$SO")
fi
echo "$needed" | grep NEEDED || true
echo "$needed" | grep -q 'libmi_ao\.so' || {
  echo "readelf: missing DT_NEEDED libmi_ao.so" >&2
  exit 1
}
echo "$needed" | grep -q 'libmi_sys\.so' || {
  echo "readelf: missing DT_NEEDED libmi_sys.so" >&2
  exit 1
}
echo "$needed" | grep -q 'libmi_common\.so' || {
  echo "readelf: missing DT_NEEDED libmi_common.so" >&2
  exit 1
}
echo "$needed" | grep -q 'libcam_os_wrapper\.so' || {
  echo "readelf: missing DT_NEEDED libcam_os_wrapper.so" >&2
  exit 1
}

echo "ok: $SO is an ELF 32-bit ARM shared object"
echo "ok: NightPager sideload bundle is complete"
