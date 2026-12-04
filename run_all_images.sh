#!/usr/bin/env bash
set -euo pipefail

root=${1:-.}
script_dir=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)
program=${IMAGE_PROCESSOR:-"$script_dir/out/build/BasicGNULinux/image_processor"}

if [[ ! -x "$program" ]]; then
    printf 'Image processor is not executable: %s\n' "$program" >&2
    exit 1
fi

find "$root" -type d -name images -print0 |
while IFS= read -r -d '' images_dir; do
    printf 'Processing %s\n' "$images_dir"
    "$program" "$images_dir"
done
