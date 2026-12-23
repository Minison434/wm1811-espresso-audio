#!/bin/sh
# SPDX-License-Identifier: Apache-2.0
# load-audio.sh: loads the Galaxy Tab 2 10.1 audio modules in order.
# Usage: sudo load-audio.sh [MODDIR]
#   MODDIR  directory with the built .ko files, default ../modules (subdirectories mfd/, codec/, ...)
# dmesg is checked for Oops/BUG after each module; the script stops on an error.
# Does not set up autoload. Sets the initial speaker volume to 39 at the end.
set -eu

die() { echo "load-audio: ERROR: $*" >&2; exit 1; }

HERE=$(cd "$(dirname "$0")" && pwd)
MODDIR=${1:-$HERE/../modules}
[ -d "$MODDIR" ] || die "module directory not found: $MODDIR"
[ "$(id -u)" -eq 0 ] || die "root required"

# dmesg lines after line $1: any Oops/BUG
check_dmesg() {
	if dmesg | tail -n +"$(($1 + 1))" | grep -E -q 'Oops|BUG:|Unable to handle kernel|Internal error'; then
		die "Oops/BUG in dmesg after $2, stopping"
	fi
}

# insmod in order; skip modules that are already loaded
load_ko() {
	name=$1
	file=$2
	sysname=$(echo "$name" | tr - _)
	if [ -d "/sys/module/$sysname" ]; then
		echo "already loaded: $name"
		return 0
	fi
	[ -r "$MODDIR/$file" ] || die "file not found: $MODDIR/$file"
	before=$(dmesg | wc -l)
	oops=$(cat /sys/kernel/oops_count)
	insmod "$MODDIR/$file" || die "insmod $file failed"
	sleep 1
	[ "$(cat /sys/kernel/oops_count)" = "$oops" ] || die "Oops after $name, stopping"
	check_dmesg "$before" "$name"
	echo "ok: $name"
}

# phandles in the kernel DTB must match those the overlay was built for (dt/gen-dtso.sh)
check_ph() {
	f="/proc/device-tree/$1/phandle"
	[ -r "$f" ] || die "no phandle in the tree: $1"
	got=$(hexdump -v -e '4/1 "%02x"' "$f")
	[ "$got" = "$2" ] || die "phandle $1 = $got, overlay was built for $2 (regenerate with dt/gen-dtso.sh)"
}
check_ph ocp/interconnect@48000000/segment@0/target-module@70000/i2c@0/pmic@48 000000b1
check_ph ocp/interconnect@48000000/segment@0/target-module@55000/gpio@0 00000070
check_ph ocp/interconnect@48000000/segment@0/target-module@59000/gpio@0 00000075
check_ph ocp/interconnect@48000000/segment@0/target-module@5d000/gpio@0 0000008d
echo "ok: phandles match the overlay"

# 1. McBSP3 (in-tree kernel module, needed by the machine driver)
if [ ! -d /sys/module/snd_soc_omap_mcbsp ]; then
	modprobe snd-soc-omap-mcbsp || die "modprobe snd-soc-omap-mcbsp"
	echo "ok: snd-soc-omap-mcbsp"
fi

# 2. Module order; snd-soc-wm-hubs is a dependency of snd-soc-wm8994
load_ko wm8994              mfd/wm8994.ko
load_ko wm8994-regulator    regulator/wm8994-regulator.ko
load_ko snd-soc-wm-hubs     codec/snd-soc-wm-hubs.ko
load_ko snd-soc-wm8994      codec/snd-soc-wm8994.ko
load_ko snd-soc-espresso-wm1811 machine/snd-soc-espresso-wm1811.ko

load_ko espresso-ovl        ovl/espresso-ovl.ko

# 3. Checks: codec i2c device and ALSA card
# The machine driver probe is deferred: wait up to 15 s for the card
i=0
while [ "$i" -lt 15 ] && ! aplay -l 2>/dev/null | grep -qi espresso; do
	sleep 1
	i=$((i + 1))
done
[ -e /sys/bus/i2c/devices/0-001a ] || die "no i2c device 0-001a (the overlay did not show up)"
echo "ok: i2c 0-001a"

card=$(aplay -l 2>/dev/null | sed -n 's/^card \([0-9]*\): .*[Ee]spresso.*/\1/p' | head -n 1)
if [ -z "$card" ]; then
	dmesg | grep -iE "wm8994|wm1811|espresso|asoc|mcbsp" | tail -20
	die "card espresso-wm1811 not found in aplay -l"
fi
echo "ok: ALSA card $card"

# 4. Quiet initial volume (39 of 57); raise it only by hand
amixer -q -c "$card" cset "name='Speaker Volume'" 39,39 || die "amixer Speaker Volume"
amixer -q -c "$card" cset "name='Speaker Boost Volume'" 0,0 || die "amixer Speaker Boost Volume"
echo "done: initial speaker volume 39 (card $card)"
