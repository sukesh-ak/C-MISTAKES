#!/bin/bash
#
# compile.sh — Build all C mistake-demonstration samples
#
# Usage: ./compile.sh         (build all)
#        ./compile.sh clean   (remove binaries)
#

set -e

CC="${CC:-gcc}"
CFLAGS="-Wall -Wextra -g"
OUTDIR="bin"

# Files that need -pthread
THREADED="03_deadlock 04_leaked_critical_section 05_orphaned_critical_section 10_race_condition"

# Win32-only files (compile as stubs on Linux — they print a message and exit)
WIN32_ONLY="03w_deadlock_win32 04w_leaked_critical_section_win32 05w_orphaned_critical_section_win32"

build_all() {
    mkdir -p "$OUTDIR"
    echo "Compiling all samples into $OUTDIR/ ..."

    for src in *.c; do
        name="${src%.c}"
        extra_flags=""

        # Add -pthread for threaded samples
        for t in $THREADED; do
            if [ "$name" = "$t" ]; then
                extra_flags="-pthread"
                break
            fi
        done

        echo "  $CC $CFLAGS $extra_flags -o $OUTDIR/$name $src"
        $CC $CFLAGS $extra_flags -o "$OUTDIR/$name" "$src"
    done

    echo ""
    echo "Done. Binaries are in $OUTDIR/"
}

clean() {
    echo "Removing $OUTDIR/ ..."
    rm -rf "$OUTDIR"
    echo "Done."
}

case "${1:-build}" in
    clean)
        clean
        ;;
    build|"")
        build_all
        ;;
    *)
        echo "Usage: $0 [build|clean]"
        exit 1
        ;;
esac
