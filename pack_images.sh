#!/bin/bash

set -euo pipefail

root=${1:-.}
dest=${2:-"/home/ram/Projects/counter_strike_cv/solution/collection/labeled_images/2"}

dest_image_folder="${dest}/images"
dest_label_folder="${dest}/labels"

mkdir -p "${dest_image_folder}" "${dest_label_folder}"

find "$root" -type d -name images -print0 |
while IFS= read -r -d '' images_dir; do
    while IFS= read -r -d '' label_file; do
        image_file="${label_file%.txt}.png"
        if [[ ! -f "$image_file" ]]; then
            printf 'Missing image for label: %s\n' "$label_file" >&2
            exit 1
        fi

        cp "$label_file" "${dest_label_folder}/"
        cp "$image_file" "${dest_image_folder}/"
    done < <(find "$images_dir" -maxdepth 1 -type f -name '*.txt' -print0)
done
