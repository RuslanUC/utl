#!/bin/bash

if [[ $# -lt 1 ]]; then
    echo "Usage: $0 <destination>" >&2
    exit 1
fi

outdir="$( realpath "$1" )"
tmpdir=$( mktemp -d )
trap "rm -rf -- $tmpdir" SIGINT SIGTERM EXIT

git clone --depth 1 --revision 7431e55c6dde650dd6b8223e8a85e0f6fe319f70 https://github.com/simdutf/simdutf "$tmpdir" || exit 1
cd "$tmpdir"
mkdir _out

python singleheader/amalgamate.py --no-zip --no-readme --with-utf8 --output-dir "$tmpdir/_out" || exit 1
rm -f "$outdir/simdutf.cpp" "$outdir/simdutf.h" "$outdir/simdutf_c.h"
mkdir -p "$outdir"
cp "$tmpdir/_out/simdutf.cpp" "$outdir/simdutf.cpp"
cp "$tmpdir/_out/simdutf.h" "$outdir/simdutf.h"
cp "$tmpdir/_out/simdutf_c.h" "$outdir/simdutf_c.h"
