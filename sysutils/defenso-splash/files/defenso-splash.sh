#!/bin/sh
# Choose the animated boot splash screen, for the next boots.

conf=/boot/loader.conf.d/defenso-splash.conf

case "$1" in
gear)	frames=20 delay=80 repeat=1 ;;
reveal)	frames=24 delay=100 repeat=0 ;;
off)	rm -f "$conf"; echo "Removed $conf"; exit 0 ;;
*)	echo "usage: ${0##*/} gear | reveal | off" >&2; exit 64 ;;
esac

mkdir -p "${conf%/*}" && cat > "$conf" <<EOF || exit 1
splash="/boot/images/defenso-$1.png"
boot_mute="YES"
kern.vt.splash_hold="1"
kern.vt.splash_frames="$frames"
kern.vt.splash_frame_delay="$delay"
kern.vt.splash_frame_repeat="$repeat"
EOF
echo "Wrote $conf, used at the next boot"
