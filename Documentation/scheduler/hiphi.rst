.. SPDX-License-Identifier: GPL-2.0-only

Interactive scheduling on Motorola hiphi
=========================================

The hiphi configuration fragment selects CONFIG_SCHED_HIPHI. The default
mode is zero, so a single development image can run the control and each
experiment. Other devices leave the option unset. The policy uses the
existing fair class, scheduling attributes, cgroup hierarchy and runqueue
locks. It adds no fields to task_struct or sched_entity.

Interface
---------

The following writable sysctls are under /proc/sys/kernel/ when the option
is built. They are system-wide. Only change them on a development device.

======================== ======== ======= =================================
Name                     Range    Default Meaning
======================== ======== ======= =================================
sched_hiphi_mode         0-3      0       Cumulative policy level
sched_hiphi_min_util     1-1024   256     Minimum effective clamp threshold
sched_hiphi_slice_pct    25-100   50      Percentage of the base slice
======================== ======== ======= =================================

A normal user task qualifies when uclamp is active and both effective
clamps meet the threshold. The hint alone cannot identify UI threads.
Check the constraints of the CPU cgroup and the effective values
in /proc/PID/task/TID/sched. Android may apply a floor to every thread in
a group. Restrict boosts at the source and let them expire after an
interaction. Applications able to request a high enough floor can also
qualify. See :doc:`sched-util-clamp`.

0. Control
~~~~~~~~~~

Use normal fair-class requests and decisions. Changes apply to future
placements, wakeups and renewals. Switching modes does not edit deadlines
already in the runqueue. Allow outstanding requests to finish before
recording a new sample.

1. Shorter requests
~~~~~~~~~~~~~~~~~~~

Use the configured fraction of the effective base slice at placement and
renewal. Group entities, kernel threads and other policies keep the base
slice. EEVDF still converts the request using the entity's weight, tracks
executed time and bounds lag using the request size. A shorter request
does not change nice or guarantee a minimum CPU share.

2. Wakeup preemption
~~~~~~~~~~~~~~~~~~~~

When two tasks are compared in the same cfs_rq, a qualifying wakee with a
shorter request and earlier deadline may challenge RUN_TO_PARITY. The
wakee must be eligible and win the ordinary EEVDF search without the parity
shortcut. The current entity's parity marker is only cleared after the
vendor hooks allow rescheduling. Wakeup preemption must be enabled. Fork,
load balancing, throttling and competition between group entities do not
use this exception.

3. Cross-capacity migration hysteresis
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

After an energy comparison, prefer the previous idle CPU if changing to
another idle capacity class would save at most 1/16 of the previous cost.
The previous CPU must be active, allowed, able to serve the task and have
a known exit latency no greater than the destination's. The effective
floor must fit within its thermally available capacity.

The EAS path compares incremental energy estimates. The WALT path uses
its own estimates and requires membership in its candidate mask. WALT's
existing selection shortcuts and migration restrictions still apply.
The margin is an experimental starting point. Neither path forces a
particular CPU number, power state or frequency.

With CONFIG_SCHED_WALT=m, build the matching sched-walt.ko alongside the
kernel. It uses the GPL export sched_hiphi_keep_prev when the feature is
compiled. A distribution that trims symbols or enforces a KMI list needs
to account for this dependency. Do not mix this module with an older
kernel. Removing CONFIG_SCHED_HIPHI removes the dependency and controls.

Testing
-------

Build tools/testing/selftests/sched/hiphi.c as part of the sched selftests
and run it as root in an unrestricted CPU cgroup on an otherwise idle
development system. It requires CONFIG_SCHED_DEBUG and procfs. It briefly
changes the global knobs, checks their bounds, observes se.slice after
sleep and restores the original values on exit. Run without concurrent
sysctl writers. Check the values manually after an interrupted test.

For an A/B run, record the starting settings. For example, starting from
the defaults, in a privileged shell::

    cd /proc/sys/kernel
    cat sched_hiphi_mode sched_hiphi_min_util sched_hiphi_slice_pct
    echo 1 > sched_hiphi_mode

Repeat the same workload for modes 2 and 3 and restore mode 0 between
runs. Compare sched_wakeup to the next sched_switch for the waking TID,
frame deadlines, context switches, progress of equal-weight CPU workers,
idle residency, thermal pressure and energy per completed workload.
Check schedwalt/sched_task_util and schedwalt/sched_compute_energy when
the vendor module is active. Confirm which placement path ran before
attributing a change to mode 3. Do not infer power or latency improvements
from the selftest.
