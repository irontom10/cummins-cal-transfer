#!/usr/bin/env bash
# Analyze the shared C core, not platform frontends or vendor DLLs.
set -euo pipefail
cd "$(dirname "$0")/.."
out="$PWD/build/ikos"
mkdir -p "$out"
rm -f "$out/core.db" "$out/core.bc" "$out/core.log"

clang=${CLANG:-clang-14}
link=${LLVM_LINK:-llvm-link-14}
nm=${LLVM_NM:-llvm-nm-14}
for tool in "$clang" "$link" "$nm" ikos; do
    command -v "$tool" >/dev/null
done

# Keep the core source list in sync automatically; link the pinned utilities
# used by both production frontends so calls are visible to the analyzer.
shopt -s nullglob
core=(src/core/*.c)
(("${#core[@]}" > 0))
shared=(errs-lib/src/j_endian.c errs-lib/src/j_string.c
        errs-lib/src/j_int.c errs-lib/src/j_config.c errs-lib/src/j_time.c)
objects=()
core_objects=()
for source in "${core[@]}" "${shared[@]}"; do
    object="$out/${source//\//_}.bc"
    "$clang" -std=c89 -g -O0 -Xclang -disable-O0-optnone \
        -D_FORTIFY_SOURCE=0 -D__IKOS__ -Isrc/core -Ierrs-lib/include \
        -emit-llvm -c "$source" -o "$object"
    objects+=("$object")
    if [[ "$source" == src/core/* ]]; then
        core_objects+=("$object")
    fi
done
"$link" "${objects[@]}" -o "$out/core.bc"

# There is no main() in the library. Analyze every exported core function
# independently with unconstrained inputs; callees remain linked.
"$nm" --defined-only --extern-only --format=posix "${core_objects[@]}" |
    awk '$2 == "T" {print $1}' | sort -u > "$out/entry-points.txt"
test -s "$out/entry-points.txt"
entries=$(paste -sd, "$out/entry-points.txt")
ikos --entry-points="$entries" --format=text --color=no --display-summary=full \
    -o "$out/core.db" "$out/core.bc" 2>&1 | tee "$out/core.log"
test -s "$out/core.db"

# IKOS can exit successfully even when it detects runtime errors.
# Missing/empty summaries are also fatal. Warnings remain in the report.
awk '
    /Total number of checks[[:space:]]*:/ {
        if ($NF ~ /^[0-9]+$/) { total = $NF; seen_total++ }
    }
    /Total number of definite unsafe checks[[:space:]]*:/ {
        if ($NF ~ /^[0-9]+$/) { errors = $NF; seen_errors++ }
    }
    END {
        if (seen_total != 1 || seen_errors != 1 || total == 0) {
            print "IKOS: missing or empty analysis summary" > "/dev/stderr"
            exit 1
        }
        if (errors != 0) {
            print "IKOS: definite unsafe checks block publication" > "/dev/stderr"
            exit 1
        }
    }
' "$out/core.log"
