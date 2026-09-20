#!/bin/sh
# Restore the official Ulanzi UI after a NightPager /tmp sideload.
# Removes only tmpfs files, then restarts zkswe.
# Never writes /res, MTD partitions, or update.img.
#
# Power-cycle is also a fallback: /tmp is volatile, so a reboot
# returns to the stock application without this script.

set -e

if ! command -v adb >/dev/null 2>&1; then
	echo "error: adb not found" >&2
	exit 1
fi

adb shell 'rm -f /tmp/EasyUI.cfg /tmp/libzkgui.so'
adb shell 'rm -rf /tmp/ui'
adb shell 'setprop ctl.restart zkswe'

echo "NightPager sideload removed; zkswe restarted (stock UI)."
