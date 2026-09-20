#!/bin/sh
# Fetch the FlyThings cross toolchain and z21 packages.
# Large outputs are gitignored. Requires curl + unzip on the host.
set -e
cd "$(dirname "$0")/.."

TOOLCHAIN_URL="https://download.flythings.cn/toolchain/ssd.tar.gz"
API="https://package.flythings.cn/api/platforms/z21/packages"
# Registry packages used by the community flythings-build Makefile.
# mi_* are shared objects: linking them records DT_NEEDED (libmi_ao.so etc.).
# zkmedia is not published on the z21 registry; the community copies it from a
# TC002 dump into packages/device-audio/lib.
DEPS="easyui:2.6.0 log:0.0.0 zkhardware:0.0.0 base-utility:10.9.3 transfer-protocols:3.0.0 audio-utility:5.1.1 base-json:3.0.3 ffmpeg:4.1.9 z:1.2.11 mi_ao:0.0.0 mi_sys:0.0.0 mi_common:0.0.0 cam_os_wrapper:0.0.0"

if [ ! -x toolchain/toolchain/bin/arm-linux-gnueabihf-g++ ]; then
  echo "downloading toolchain (~133 MB)…"
  curl -L "$TOOLCHAIN_URL" -o toolchain.tar.gz
  mkdir -p toolchain && tar xzf toolchain.tar.gz -C toolchain && rm -f toolchain.tar.gz
fi

fetch_archive() {
  pkg="$1"
  ver="$2"
  curl -fL --retry 3 --retry-delay 1 --max-time 90 \
    "$API/$pkg/versions/$ver/archive" -o "packages/$pkg.zip"
  unzip -t "packages/$pkg.zip" >/dev/null
  rm -rf "packages/$pkg"
  unzip -oq "packages/$pkg.zip" -d "packages/$pkg"
  rm -f "packages/$pkg.zip"
}

fetch_shared_object() {
  pkg="$1"
  ver="$2"
  mkdir -p "packages/$pkg/lib"
  curl -fL --max-time 60 \
    "$API/$pkg/versions/$ver/files/lib/lib${pkg}.so" \
    -o "packages/$pkg/lib/lib${pkg}.so"
  file "packages/$pkg/lib/lib${pkg}.so" | grep -qi 'ELF 32-bit' || {
    echo "not an ELF32 library: packages/$pkg/lib/lib${pkg}.so" >&2
    return 1
  }
}

mkdir -p packages
for spec in $DEPS; do
  pkg=${spec%%:*}
  ver=${spec##*:}
  if [ -d "packages/$pkg/lib" ] || [ -d "packages/$pkg/include" ]; then
    echo "keeping $pkg@$ver"
    continue
  fi
  echo "fetching $pkg@$ver…"
  if ! fetch_archive "$pkg" "$ver"; then
    echo "archive failed for $pkg, trying files API…"
    case "$pkg" in
      mi_ao|mi_sys|mi_common|cam_os_wrapper)
        fetch_shared_object "$pkg" "$ver"
        ;;
      *)
        echo "failed to fetch $pkg@$ver" >&2
        exit 1
        ;;
    esac
  fi
done

# Community Makefile searches packages/device-audio/lib for the SigmaStar .so set.
mkdir -p packages/device-audio/lib
for lib in mi_ao mi_sys mi_common cam_os_wrapper; do
  if [ -f "packages/$lib/lib/lib${lib}.so" ]; then
    cp -f "packages/$lib/lib/lib${lib}.so" "packages/device-audio/lib/"
  fi
done

missing=""
for lib in libmi_ao.so libmi_sys.so libmi_common.so libcam_os_wrapper.so; do
  if [ ! -f "packages/device-audio/lib/$lib" ]; then
    missing="$missing $lib"
  fi
done
if [ -n "$missing" ]; then
  echo "missing device-audio libs:$missing" >&2
  echo "audio-utility needs these shared objects so DT_NEEDED is recorded." >&2
  exit 1
fi
if [ ! -f packages/device-audio/lib/libzkmedia.so ]; then
  echo "note: libzkmedia.so is not in the FlyThings registry."
  echo "the community tree copies it from a TC002 dump into packages/device-audio/lib."
  echo "the Makefile adds -lzkmedia only when that file is present."
fi

echo "toolchain + packages ready under $(pwd)"
