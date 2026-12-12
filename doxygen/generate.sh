#!/bin/sh
# Generate the API pages of the gh-pages branch from the sources.
#
#   doxygen/generate.sh <directory of a checkout of the master branch>
#
# Everything on this branch but doxygen/, README.md and .nojekyll is generated,
# and is replaced.
set -eu

src=$(cd "${1:?usage: generate.sh <checkout of the master branch>}" && pwd)
root=$(cd "$(dirname "$0")/.." && pwd)

[ -d "$src/DigitalPlayprint/lib/common/include/mle" ] || { echo "No sources in $src." >&2; exit 1; }
[ -f "$root/doxygen/Doxyfile" ] || { echo "No Doxyfile in $root/doxygen." >&2; exit 1; }

cd "$root"
find . -mindepth 1 -maxdepth 1 \
    ! -name .git ! -name .nojekyll ! -name README.md ! -name doxygen -exec rm -rf {} +
DPP_SRC="$src/DigitalPlayprint" doxygen doxygen/Doxyfile
# Doxygen writes the font \fC, which groff cannot select for a terminal.
find man/man3 -type f -exec sed -i 's/\\fC/\\fR/g' {} +
# Doxygen names the page of a directory after its full path on this system.
rm -f man/man3/_[!_]*_.3
tar --owner=0 --group=0 --numeric-owner --sort=name -czf dpp-man-pages.tar.gz -C man man3
