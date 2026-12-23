#!/bin/sh
# SPDX-License-Identifier: Apache-2.0
# gen-dtso.sh: builds espresso-audio.dtso from the espresso-audio.dtso.in template.
# Phandles are read from the DTB with fdtget. The script fails if a node is missing or has no phandle.
#
# Usage: gen-dtso.sh DTB [OUTDIR]
#   DTB     required: the DTB of the kernel the overlay will run on
#   OUTDIR  where to put espresso-audio.dtbo and espresso-audio.dtbo.h, default ../modules/ovl
# The generated espresso-audio.dtso is written next to the template.
set -eu

die() { echo "gen-dtso: ERROR: $*" >&2; exit 1; }

HERE=$(cd "$(dirname "$0")" && pwd)
ROOT=$(cd "$HERE/.." && pwd)
DTB=${1:?specify a DTB: gen-dtso.sh DTB [OUTDIR]}
OUTDIR=${2:-$ROOT/modules/ovl}

[ -r "$DTB" ] || die "cannot read DTB: $DTB"
command -v fdtget >/dev/null 2>&1 || die "fdtget not found (package device-tree-compiler)"
command -v dtc >/dev/null 2>&1 || die "dtc not found (package device-tree-compiler)"
TPL="$HERE/espresso-audio.dtso.in"
[ -r "$TPL" ] || die "template not found: $TPL"

# the node must exist
need_node() {
	fdtget -l "$DTB" "$1" >/dev/null 2>&1 || die "node not found in $DTB: $1"
}

# phandle of a node, decimal
get_ph() {
	need_node "$1"
	ph=$(fdtget -t u "$DTB" "$1" phandle 2>/dev/null) || die "node has no phandle in $DTB: $1"
	case "$ph" in
		''|*[!0-9]*) die "bad phandle of $1: '$ph'" ;;
	esac
	echo "$ph"
}

# overlay target nodes: check that they exist in the DTB
for p in \
	/ocp/interconnect@4a000000/segment@100000/target-module@0/pinmux@40 \
	/ocp/interconnect@48000000/segment@0/target-module@70000/i2c@0 \
	/ocp/interconnect@40100000/segment@0/target-module@26000/mcbsp@0
do
	need_node "$p"
done

PH_TWL=$(get_ph /ocp/interconnect@48000000/segment@0/target-module@70000/i2c@0/pmic@48)
PH_GPIO2=$(get_ph /ocp/interconnect@48000000/segment@0/target-module@55000/gpio@0)
PH_GPIO4=$(get_ph /ocp/interconnect@48000000/segment@0/target-module@59000/gpio@0)
PH_GPIO6=$(get_ph /ocp/interconnect@48000000/segment@0/target-module@5d000/gpio@0)

DTSO="$HERE/espresso-audio.dtso"
sed -e "s/@PH_TWL@/$PH_TWL/g" \
	-e "s/@PH_GPIO2@/$PH_GPIO2/g" \
	-e "s/@PH_GPIO4@/$PH_GPIO4/g" \
	-e "s/@PH_GPIO6@/$PH_GPIO6/g" \
	"$TPL" > "$DTSO.tmp"
if grep -q '@PH_' "$DTSO.tmp"; then
	rm -f "$DTSO.tmp"
	die "unfilled @PH_ marks left in the template"
fi
mv "$DTSO.tmp" "$DTSO"

mkdir -p "$OUTDIR"
# No -@: without it there is no __symbols__, which the live tree rejects.
# gpios_property, clocks_property, reg_format, avoid_default_addr_size, unique_unit_address: dtc does not see
# the base DTB nodes (no parent #address-cells, numeric phandles), so these warnings are false.
dtc -W no-gpios_property -W no-clocks_property -W no-reg_format -W no-avoid_default_addr_size -W no-unique_unit_address -I dts -O dtb -o "$OUTDIR/espresso-audio.dtbo" "$DTSO" \
	|| die "dtc failed to compile $DTSO"

# The live tree rejects an overlay with __symbols__ (-EINVAL, drivers/of/overlay.c); /__local_fixups__ is required
if fdtget -l "$OUTDIR/espresso-audio.dtbo" /__symbols__ >/dev/null 2>&1; then
	die "$OUTDIR/espresso-audio.dtbo has /__symbols__ (the live tree would reject the overlay)"
fi
fdtget -l "$OUTDIR/espresso-audio.dtbo" /__local_fixups__ >/dev/null 2>&1 \
	|| die "$OUTDIR/espresso-audio.dtbo has no /__local_fixups__"

# built-in blob for espresso-ovl.c
od -An -v -tx1 "$OUTDIR/espresso-audio.dtbo" \
	| awk 'BEGIN { n = 0 }
		{ for (i = 1; i <= NF; i++) {
			printf "0x%s,", $i; n++
			if (n % 12 == 0) printf "\n"; else printf " "
		} }
		END { printf "\n" }' > "$OUTDIR/espresso-audio.dtbo.h.tmp" \
	|| die "failed to write the blob header"
mv "$OUTDIR/espresso-audio.dtbo.h.tmp" "$OUTDIR/espresso-audio.dtbo.h"

echo "gen-dtso: OK: twl=$PH_TWL gpio2=$PH_GPIO2 gpio4=$PH_GPIO4 gpio6=$PH_GPIO6"
echo "gen-dtso: $DTSO, $OUTDIR/espresso-audio.dtbo, $OUTDIR/espresso-audio.dtbo.h"
