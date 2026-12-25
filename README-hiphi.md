# hiphi kernel 5.10

Motorola Edge 30 Pro (hiphi, SM8450) kernel, branch `hiphi-5.10`.

Base: stock Motorola source for hiphi (Linux 5.10.218), upstreamed to
5.10.276 by merging LineageOS `los/lineage-24.0` (local branch
`hiphi-clo-upstream`, HEAD 14a2641765f9). Snapshot branch: single orphan
commit, no imported history.

Local fixes on top of the base include: gpio_keys module enable
(14a2641), camera flash/ISP fixes, CFI signature fix in qcacld (in the
modules repo), WiFi qca6490 module naming/ini path. No KernelSU, no
preroot in this source.

Companion repos: `android_kernel_motorola_sm8450-modules` and
`android_kernel_qcom_sm8450-devicetrees`, same branch name.
