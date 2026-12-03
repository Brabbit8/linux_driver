#!/bin/sh
set -u

label=${1:?usage: capture_build.sh LABEL BUILD_DIRECTORY}
build_dir=${2:?usage: capture_build.sh LABEL BUILD_DIRECTORY}
script_dir=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
tx_dir="$script_dir/../.transaction"

make -C "$build_dir" -j8 >"$tx_dir/$label.stdout" 2>"$tx_dir/$label.stderr"
status=$?
printf '%s\n' "$status" >"$tx_dir/$label.status"
exit 0
