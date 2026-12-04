#!/bin/sh
set -eu
target=${1:?usage: ROLLBACK.sh TARGET_MAKEFILE [BASELINE_FILE]}
script_dir=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
baseline=${2:-"$script_dir/BASELINE.Makefile"}
[ -f "$target" ] || { echo "target not found: $target" >&2; exit 2; }
[ -f "$baseline" ] || { echo "baseline not found: $baseline" >&2; exit 2; }
cat "$baseline" > "$target"
