#!/usr/bin/env bash
# Builds the tests with coverage instrumentation, runs them and writes a report.
#
# Usage: scripts/coverage.sh <gcc|clang> [cmake configure args...]
#
# Uses the linux-<compiler>-coverage preset, so the instrumented build lives
# in build/linux-<compiler>-coverage/ apart from the normal ones. The report
# covers the libraries' src/ and include/ folders only and is written to
# build/linux-<compiler>-coverage/coverage/: index.html, plus coverage.lcov
# (clang) or cobertura.xml (gcc) for CI services. Extra arguments go to the
# configure step, e.g. -DCMAKE_CXX_COMPILER=clang++-22.
# gcc needs gcovr; set GCOV to the gcov matching the compiler (e.g. gcov-16).
# clang needs llvm-profdata and llvm-cov of the compiler's version; set
# LLVM_PROFDATA and LLVM_COV to pick them (e.g. llvm-cov-22).
set -euo pipefail

cd "$(git rev-parse --show-toplevel)"
root=$PWD

compiler=${1:-}
case $compiler in
    gcc|clang) shift ;;
    -h|--help) sed -n '2,15s/^# \{0,1\}//p' "$0"; exit 0 ;;
    *) echo "error: first argument must be 'gcc' or 'clang'" >&2; exit 1 ;;
esac

preset=linux-$compiler-coverage
build=build/$preset
out=$build/coverage

require() {
    if ! command -v "$1" >/dev/null; then
        echo "error: '$1' not found${2:+; $2}" >&2
        exit 1
    fi
}

if [[ $compiler == gcc ]]; then
    gcov=${GCOV:-gcov}
    require gcovr "install it with your package manager or 'pip install gcovr'"
    require "$gcov" "set GCOV"
else
    llvm_profdata=${LLVM_PROFDATA:-llvm-profdata}
    llvm_cov=${LLVM_COV:-llvm-cov}
    require "$llvm_profdata" "set LLVM_PROFDATA"
    require "$llvm_cov" "set LLVM_COV"
fi

cmake --preset "$preset" "$@"
cmake --build --preset "$preset"

# Counters from an earlier run would add to this one.
rm -rf "$out" "$build/profiles"
find "$build" -name '*.gcda' -delete
mkdir -p "$out"

# The clang test preset points LLVM_PROFILE_FILE at $build/profiles/.
ctest --preset "$preset"

# Only the libraries' own sources: <lib>/src/ and <lib>/include/.
mapfile -t sources < <(find . -mindepth 2 -maxdepth 2 -type d \( -name src -o -name include \) \
    -not -path './build*' -not -path './vcpkg/*' | sort)

if [[ $compiler == gcc ]]; then
    filters=()
    for dir in "${sources[@]}"; do
        filters+=(--filter "$root/${dir#./}/")
    done
    # Branches the compiler adds for exceptions are noise, not untested code.
    gcovr --root "$root" --gcov-executable "$gcov" "${filters[@]}" \
        --exclude-throw-branches --exclude-unreachable-branches \
        --html-details "$out/index.html" --cobertura "$out/cobertura.xml" \
        --print-summary "$build"
else
    "$llvm_profdata" merge -sparse "$build"/profiles/*.profraw -o "$out/coverage.profdata"
    objects=()
    while IFS= read -r binary; do
        objects+=(-object "$binary")
    done < <(find "$build" -type f -executable -name 'aest_*_tests')
    # The first binary is positional, the rest go through -object.
    args=("${objects[@]:1}" -instr-profile "$out/coverage.profdata")
    "$llvm_cov" show "${args[@]}" -format=html -output-dir "$out" \
        -show-line-counts-or-regions "${objects[1]}" "${sources[@]}"
    "$llvm_cov" export "${args[@]}" -format=lcov "${objects[1]}" "${sources[@]}" > "$out/coverage.lcov"
    "$llvm_cov" report "${args[@]}" "${objects[1]}" "${sources[@]}"
fi

echo "Report: $root/$out/index.html"
