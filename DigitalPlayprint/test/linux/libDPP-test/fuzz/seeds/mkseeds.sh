#!/bin/bash
# Makes the seeds of fuzzDppInput from the golden files and the workprints of
# the unit tests. The first byte of a seed is the reader and the second is
# the byte order (1 for big endian). The playprints are made with the tools
# that are installed in $MLE_ROOT/bin.
#
#   usage: mkseeds.sh [directory]    (the directory of this script by default)
set -e
here=$(cd "$(dirname "$0")" && pwd)
out=${1:-$here}
wp=$here/../../workprints
export PATH=$MLE_ROOT/bin:$PATH
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT

prefix() {   # mode big file name
    { printf "\\x$(printf %02x "$1")\\x$(printf %02x "$2")"; cat "$3"; } > "$out/$4"
}

for order in b l; do
    big=0; [ $order = b ] && big=1
    d=$tmp/$order; mkdir $d
    cp $wp/HelloCube.dwp $d
    (cd $d
     gentables rehearsal HelloCube.dwp >/dev/null
     gengroup -$order rehearsal HelloCube.dwp a.h g.h >/dev/null
     genscene -$order rehearsal HelloCube.dwp s.h >/dev/null
     genmedia -$order rehearsal HelloCube.dwp m.bom >/dev/null
     genppscript rehearsal HelloCube.dwp p.dpp p.py toc >/dev/null
     gendpp -$order rehearsal HelloCube.dwp p.py >/dev/null)
    prefix 0 $big $d/p.dpp playprint_$order
    prefix 1 $big $d/group1.chk group_$order
    prefix 2 $big $d/scene1.chk scene_$order
    prefix 5 $big $d/group1.chk write_group_$order      # 5 = 0*6+5
    prefix 23 $big $d/scene1.chk write_scene_$order     # 23 = 3*6+5
    prefix 17 $big $d/3dSet.chk write_set_$order       # 17 = 2*6+5
done
prefix 1 1 $wp/golden/b/G1.chk group_g1_b
prefix 1 0 $wp/golden/l/G1.chk group_g1_l
prefix 2 1 $wp/golden/b/S1.chk scene_s1_b
prefix 2 0 $wp/golden/l/S1.chk scene_s1_l
for w in HelloCube.dwp golden/Items.dwp groupOutput/AllTypes.dwp dppImageTest/DppImageTest.dwp; do
    prefix 4 0 $wp/$w workprint_$(basename $w .dwp)
done
