# hiphi kernel 6.6

Motorola Edge 30 Pro (hiphi, SM8450) kernel, branch `hiphi-6.6`.

Base: LineageOS `android_kernel_qcom_sm8750`, branch `lineage-22.2`
(Linux 6.6.164), with hiphi config fragments and OpenSSL 4 host fix
(local HEAD 62ac158fd). Snapshot branch: single orphan commit, no
imported history.

Modules and devicetrees come from LineageOS sm8450 trees
(`lineage-23.2-6.6`); hiphi DTS and Motorola drivers were ported from
the 5.10 stock source. No KernelSU, no preroot in this source.

Status 2026-12-25: matched set packaged; first on-device test did not
boot into fastbootd/recovery, early failure under offline diagnosis.

Companion repos: `android_kernel_motorola_sm8450-modules` and
`android_kernel_qcom_sm8450-devicetrees`, same branch name.

## Experimental scheduler

The hiphi fragment builds the [interactive scheduling policy](Documentation/scheduler/hiphi.rst).
It starts in control mode (`kernel.sched_hiphi_mode=0`). Build the matching
`sched-walt.ko` with the kernel. With `CONFIG_SCHED_HIPHI=y` the module uses
the additional GPL symbol `sched_hiphi_keep_prev`, even when the runtime
mode is zero. Unset `CONFIG_SCHED_HIPHI` for a build without this dependency.
