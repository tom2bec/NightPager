#!/bin/sh
# Delete only NightPager persistent config. Stock /data files are left intact.
# Next NightPager launch uses defaults (alarm disabled, 07:00).

set -e

if ! command -v adb >/dev/null 2>&1; then
	echo "error: adb not found" >&2
	exit 1
fi

adb shell 'rm -f /data/nightpager/config.ini /data/nightpager/config.ini.tmp'
adb shell 'rmdir /data/nightpager 2>/dev/null || true'

echo "NightPager persistent config removed."
