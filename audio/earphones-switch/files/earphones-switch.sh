#!/bin/sh
#
# SPDX-License-Identifier: BSD-2-Clause
#
# Connect Bluetooth earphones when they are on and move the sound of the main
# virtual_oss(8) to them.  The earphones are fed by a second virtual_oss(8),
# which records from the loopback device of the main one.

name=${earphones_name:-earphones}
hci=${earphones_hci:-ubt0hci}
ctl=/dev/${earphones_control:-vdsp.ctl}
loop=/dev/${earphones_loop:-dsp.loop}
out=${earphones_output:-/dev/bluetooth/${name}}
ptype=${earphones_packet_type:-ff1e}
interval=${earphones_interval:-20}
extra=${earphones_extra_args}

layer=
saved=
up=
next=0

say()	{ logger -t earphones "$*"; }
pause()	{ sleep "$1" & wait $!; }
now()	{ date +%s; }

# Current output device of the main virtual_oss.
output()
{
	virtual_oss_cmd "${ctl}" 2>/dev/null |
	    sed -n 's/^Output device name: //p'
}

remote_addr()
{
	awk -v n="${name}" '!/^#/ { for (i = 2; i <= NF; i++)
	    if ($i == n) { print tolower($1); exit } }' /etc/bluetooth/hosts
}

local_addr()
{
	hccontrol -N -n "${hci}" read_bd_addr 2>/dev/null |
	    awk '/BD_ADDR/ { print $2 }'
}

# Handle of the open connection to the earphones, if any.
handle()
{
	hccontrol -N -n "${hci}" read_connection_list 2>/dev/null |
	    awk -v a="${addr}" 'tolower($1) == a && $3 == "ACL" &&
	    $NF == "OPEN" { print $2; exit }'
}

# A2DP uses two channels on PSM 25: signalling and audio.
streaming()
{
	n=$(l2control -n -a "${laddr}" read_channel_list 2>/dev/null |
	    sed 's,/, ,g' | awk -v a="${addr}" 'tolower($1) == a &&
	    $4 == 25 && $NF == "OPEN"' | wc -l)
	[ "${n}" -ge 2 ] && kill -0 "${layer}" 2>/dev/null
}

stop_layer()
{
	[ -n "${layer}" ] || return
	kill "${layer}" 2>/dev/null
	pwait -t 5 "${layer}" 2>/dev/null
	kill -9 "${layer}" 2>/dev/null
	wait "${layer}" 2>/dev/null
	layer=
}

# Silence the main output.  devd(8) may have changed it in the meantime:
# remember its last choice.
divert()
{
	o=$(output)
	if [ -n "${o}" ] && [ "${o}" != /dev/null ]; then
		saved=${o}
		virtual_oss_cmd "${ctl}" -P /dev/null
	fi
}

restore()
{
	[ -n "${up}" ] || return
	up=
	if [ ! -c "${saved:-/nonexistent}" ]; then
		saved=$(ls /dev | grep -E '^dsp[0-9]+$' | sort -V | tail -n 1)
		saved=/dev/${saved:-null}
	fi
	[ -c "${ctl}" ] && virtual_oss_cmd "${ctl}" -P "${saved}"
	say "disconnected, sound goes to ${saved}"
}

connect()
{
	virtual_oss -C 2 -c 2 -r 48000 -b 16 -s 10ms -i 8 \
	    -R "${loop}" -P "${out}" \
	    -M i,0,0,0,0,0 -M i,1,1,0,0,0 ${extra} \
	    > /var/run/earphones.log 2>&1 &
	layer=$!
	i=0
	while [ ${i} -lt 12 ]; do
		pause 1
		if streaming; then
			up=yes
			hccontrol -n "${hci}" change_connection_packet_type \
			    "$(handle)" "${ptype}" > /dev/null ||
			    say "cannot set the packet type"
			divert
			say "connected, sound goes to ${name}"
			return
		fi
		i=$((i + 1))
	done
	stop_layer
}

finish()
{
	stop_layer
	restore
	exit 0
}
trap finish INT TERM

addr=$(remote_addr)
if [ -z "${addr}" ]; then
	say "${name} is not in /etc/bluetooth/hosts"
	exit 1
fi

while :; do
	if [ -n "${up}" ]; then
		if streaming; then
			divert
		else
			stop_layer
			restore
			next=$(($(now) + 5))
		fi
	elif [ -c "${ctl}" ] && [ -c "${loop}" ] && [ "$(now)" -ge "${next}" ]
	then
		laddr=$(local_addr)
		if [ -n "${laddr}" ] && { [ -n "$(handle)" ] ||
		    timeout 10 l2ping -a "${addr}" -c 1 > /dev/null 2>&1; }; then
			connect
		fi
		next=$(($(now) + interval))
	elif [ -n "$(handle)" ] && [ "${next}" -gt $(($(now) + 5)) ]; then
		# The earphones connected by themselves: do not wait.
		next=$(($(now) + 1))
	fi
	pause 2
done
