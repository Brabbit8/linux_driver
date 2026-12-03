#!/bin/sh
set -eu

target_dir=${1:?usage: ROLLBACK.sh TARGET_DIRECTORY}
script_dir=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
baseline_dir="$script_dir/BASELINE"

for name in led_device.c led_driver.c Makefile; do
	if [ ! -f "$baseline_dir/$name" ]; then
		echo "missing baseline file: $baseline_dir/$name" >&2
		exit 2
	fi
done
if [ ! -d "$target_dir" ]; then
	echo "target directory does not exist: $target_dir" >&2
	exit 2
fi
cp "$baseline_dir/led_device.c" "$target_dir/led_device.c"
cp "$baseline_dir/led_driver.c" "$target_dir/led_driver.c"
cp "$baseline_dir/Makefile" "$target_dir/Makefile"
