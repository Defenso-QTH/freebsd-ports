#!/bin/sh
#
# SPDX-License-Identifier: BSD-2-Clause
#
# Copyright (c) 2026 Defenso
#
# Collect what is needed to debug nested SVM in a running bhyve virtual
# machine: the vmm statistics of every vCPU sampled twice, the registers of
# each vCPU, the kernel messages of nested SVM, and a short DTrace profile of
# the exits of the nested guest (L2).  Everything goes to a report file; a
# summary short enough to read out goes to the terminal.
#
# Usage: bhyve-nested-debug [vm-name]
#
# With no name, the only running virtual machine is used.  INTERVAL (seconds
# between the two statistics samples, default 10) and TRACE (seconds of
# DTrace, default 5, 0 to skip) can be set in the environment.

set -u

INTERVAL=${INTERVAL:-10}
TRACE=${TRACE:-5}

die()
{
	echo "bhyve-nested-debug: $*" >&2
	exit 1
}

[ "$(id -u)" -eq 0 ] || die "must be run as root"

if [ $# -ge 1 ]; then
	VM=$1
else
	set -- $(ls /dev/vmm 2>/dev/null)
	case $# in
	0) die "no virtual machine is running" ;;
	1) VM=$1 ;;
	*) die "several virtual machines are running ($*): name one" ;;
	esac
fi
[ -e "/dev/vmm/${VM}" ] || die "no running virtual machine named ${VM}"

TMP=$(mktemp -d -t bhyve-nested-debug) || die "cannot create a temporary directory"
trap 'rm -rf "${TMP}"' EXIT
REPORT=/tmp/bhyve-nested-debug.${VM}.$(date +%Y%m%d-%H%M%S).txt
SUMMARY=${TMP}/summary

# The vCPUs bhyve has started, from "active cpus:	 0, 1, 2".
CPUS=$(bhyvectl --vm="${VM}" --get-active-cpus 2>/dev/null |
    sed -e 's/^[^:]*://' -e 's/,/ /g' -e 's/(none)//')
[ -n "${CPUS}" ] || die "cannot list the vCPUs of ${VM}"

# One "cpu<TAB>statistic<TAB>value" line per statistic and vCPU.
snapshot()
{
	for c in ${CPUS}; do
		bhyvectl --vm="${VM}" --cpu="${c}" --get-stats 2>/dev/null |
		    awk -F '\t' -v cpu="${c}" 'NF >= 2 {
			name = $1; sub(/[ ]+$/, "", name)
			print cpu "\t" name "\t" $NF
		    }'
	done
}

section()
{
	printf '\n===== %s =====\n' "$*"
}

{
	section "system"
	date -u '+%Y-%m-%d %H:%M:%S UTC'
	uname -a
	freebsd-version -ku 2>/dev/null
	sysctl hw.model hw.ncpu 2>/dev/null
	sysctl hw.vmm.svm 2>/dev/null
	kldstat | grep -E 'vmm|dtrace' || true
	echo "vm: ${VM}, active vCPUs: ${CPUS}"

	section "kernel messages of nested SVM"
	dmesg | grep -E 'nested svm|vmm' | tail -50 || true
} > "${REPORT}" 2>&1

echo "Sampling the statistics of ${VM} twice, ${INTERVAL}s apart..."
snapshot > "${TMP}/s0"
sleep "${INTERVAL}"
snapshot > "${TMP}/s1"

{
	section "statistics that changed in ${INTERVAL}s, per vCPU (delta, then total)"
	awk -F '\t' 'NR == FNR { v0[$1 "\t" $2] = $3; next }
	    {
		d = $3 - v0[$1 "\t" $2]
		if (d != 0)
			printf "cpu %-3s %12d %14d  %s\n", $1, d, $3, $2
	    }' "${TMP}/s0" "${TMP}/s1" | sort -k2,2n -k3,3nr

	section "registers of each vCPU (the nested guest's while it is current)"
	for c in ${CPUS}; do
		printf 'cpu %s: ' "${c}"
		bhyvectl --vm="${VM}" --cpu="${c}" --get-rip --get-cr0 \
		    --get-cr3 --get-efer 2>&1 | tr '\n' ' '
		echo
	done

	section "nested statistics, totals"
	grep -i nested "${TMP}/s1" |
	    awk -F '\t' '$3 != 0 { printf "cpu %-3s %14d  %s\n", $1, $3, $2 }'
} >> "${REPORT}"

# One line per vCPU that ran a nested guest in the interval.
awk -F '\t' 'NR == FNR { v0[$1 "\t" $2] = $3; next }
    {
	d = $3 - v0[$1 "\t" $2]
	if ($2 ~ /VMRUNs into L2/) vmrun[$1] = d
	else if ($2 ~ /#VMEXITs from L2 to L1/) vmexit[$1] = d
	else if ($2 ~ /exits of L2 handled by bhyve/) l2host[$1] = d
	else if ($2 ~ /nested page faults/) npf[$1] = d
	else if ($2 ~ /total number of vm exits/) total[$1] = d
	cpus[$1] = 1
    }
    END {
	n = 0
	for (c in cpus) {
		if (vmrun[c] == 0 && vmexit[c] == 0 && l2host[c] == 0)
			continue
		printf "cpu %s in %ss: VMRUN +%d, VMEXIT to L1 +%d, " \
		    "L2 exits kept by bhyve +%d, nested page faults +%d, " \
		    "all exits +%d\n", c, interval, vmrun[c], vmexit[c],
		    l2host[c], npf[c], total[c]
		n++
	}
	if (n == 0)
		printf "no vCPU ran a nested guest in %ss\n", interval
    }' interval="${INTERVAL}" "${TMP}/s0" "${TMP}/s1" | sort > "${SUMMARY}"

# Exits of L2, as svm_nested_l2_exit() sees them: by exit code, and by exit
# code and outcome (0 kept by bhyve, 2 sent to L1).  Nested page faults
# (0x400) and page faults (0x4e) also by error code and faulting address.
# SVM instructions of L1 by exit code.  Only fbt probes on global functions
# with integer arguments, so no CTF is needed.
D_SCRIPT='
fbt:vmm:svm_nested_l2_exit:entry
{
	self->in = 1;
	self->code = arg2;
	@exits[arg2] = count();
}

fbt:vmm:svm_nested_l2_exit:entry
/arg2 == 0x400 || arg2 == 0x4e/
{
	@faults[arg2, arg3, arg4] = count();
}

fbt:vmm:svm_nested_l2_exit:return
/self->in/
{
	@actions[self->code, arg1] = count();
	self->in = 0;
}

fbt:vmm:svm_nested_insn:entry
{
	@insns[arg2] = count();
}

fbt:vmm:svm_nested_inj_events:return
{
	@inj[arg1] = count();
}

tick-1s
/++secs >= $1/
{
	exit(0);
}

END
{
	printf("L2 exits by exit code:\n");
	printa("  code %#6x  %@10d\n", @exits);
	printf("L2 exits by exit code and outcome (0 kept by bhyve, 2 sent to L1):\n");
	printa("  code %#6x  outcome %d  %@10d\n", @actions);
	trunc(@faults, 20);
	printf("most frequent L2 faults (0x400 nested page fault, 0x4e page fault):\n");
	printa("  code %#6x  info1 %#x  address %#x  %@10d\n", @faults);
	printf("SVM instructions of L1 by exit code:\n");
	printa("  code %#6x  %@10d\n", @insns);
	printf("event injection while L2 ran (1 = ended in #VMEXIT to L1):\n");
	printa("  %d  %@10d\n", @inj);
}
'

if [ "${TRACE}" -gt 0 ]; then
	echo "Tracing the nested guest's exits for ${TRACE}s..."
	kldload -n dtraceall 2>/dev/null
	section "DTrace, ${TRACE}s" >> "${REPORT}"
	dtrace -Z -q -n "${D_SCRIPT}" "${TRACE}" > "${TMP}/dtrace" 2>&1 ||
	    echo "dtrace failed" >> "${TMP}/dtrace"
	cat "${TMP}/dtrace" >> "${REPORT}"

	# The three most frequent exit codes, for the summary.
	awk '/^L2 exits by exit code:/ { on = 1; next }
	    /^L2 exits by exit code and/ { on = 0 }
	    on && $1 == "code" { print $3 "\t" $2 }' "${TMP}/dtrace" |
	    sort -rn | head -3 |
	    awk -F '\t' 'BEGIN { s = "" }
		{ s = s (s == "" ? "" : ", ") "code " $2 " x" $1 }
		END { print "top L2 exits in the trace: " (s == "" ? "none" : s) }' \
	    >> "${SUMMARY}"
	# printa() sorts by count, smallest first: the last line is the top.
	awk '/^most frequent L2 faults/ { on = 1; next }
	    /^SVM instructions/ { on = 0 }
	    on && $1 == "code" { top = $0 }
	    END { if (top != "") print "top L2 fault: " top }' \
	    "${TMP}/dtrace" | sed 's/  */ /g' >> "${SUMMARY}"
fi

{
	section "summary"
	cat "${SUMMARY}"
} >> "${REPORT}"

echo
cat "${SUMMARY}"
echo
echo "Full report: ${REPORT}"
