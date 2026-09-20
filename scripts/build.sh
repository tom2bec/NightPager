#!/bin/sh
# Cross-compile NightPager to the /tmp sideload bundle under dist/.
# Does not touch the TC002.
set -e
cd "$(dirname "$0")/.."

if [ ! -x toolchain/toolchain/bin/arm-linux-gnueabihf-g++ ]; then
  ./scripts/fetch-deps.sh
fi

docker build --platform linux/amd64 -t nightpager-build .

docker run --rm --platform linux/amd64 \
  -v "$PWD":/work \
  -w /work \
  nightpager-build \
  make

./scripts/check-artifact.sh
