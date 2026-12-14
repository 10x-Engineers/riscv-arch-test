# Milk-V Megrez (ESWIN EIC7700X, SiFive P550) ACT configuration with H

DUT name `milkv-megrez-p550-h`. The hypervisor variant of
[`milkv-megrez-p550`](../milkv-megrez-p550/README.md): same board, runner, memory map and
macros, plus the H extension so the H suites are generated. CI runs it in
`megrez-uart-hypervisor`; the weekly job keeps `milkv-megrez-p550`, which declares the
hardware's privileged ISA 1.11 and no H.

Everything not listed here is identical to `milkv-megrez-p550` (board facts, sources and
evidence are in its README). Keep the two in step when the weekly config changes.

| File | Difference from `milkv-megrez-p550` |
|---|---|
| `milkv-megrez-p550-h.yaml` | H 1.0 and its parameters; S/Sm 1.12 (deviation, below); H trap causes in `medeleg`/`mideleg` |
| `sail.json` | `Privileged_ISA_1_12`; `geilen` 0 (no guest external interrupts) |
| `rvmodel_macros.h` | Drops the derived 1.12 `*envcfg` markers; emulates the absent `htimedelta` |
| `test_config*.yaml` | Name and UDB file of this variant |
| `link.ld` | Same |

## Hypervisor

The TRM labels H as draft 0.6, but its H CSR set (mtinst, mtval2, htinst,
htval, hvip, hgeie/hgeip, hcounteren) matches ratified H 1.0, which is the
only H version UDB and ACT model. This config enables H for test generation.

Deliberate deviations, for test selection only:

| Item | Config | Hardware | Why |
|---|---|---|---|
| S, Sm version | 1.12.0 | 1.11 (TRM, OpenSBI) | UDB H 1.0 requires S >= 1.12 |
| CONFIG_PTR_ADDRESS | 0 | no mconfigptr (1.11) | required by Sm 1.12 |

`sail.json` declares `Privileged_ISA_1_12`, the same version as the UDB
config. With `Privileged_ISA_1_11` the two disagreed: the tests assume
`menvcfg` exists (S/Sm 1.12), Sail had none, so the SvH/SvHSm writes to
`menvcfg.ADUE`/`PBMTE` through T-SBI trapped in M-mode and looped until the
trap signature overflowed (`TRAP_SIGUPD_COUNT`); 39 of 41 SvH/SvHSm tests
failed their Sail self-check and never reached the board (riscv-arch-test
issue #2717, analysis by David Harris). With 1.12 all 121 H-suite tests
build and pass the Sail self-check (Sail 0.14.1, 2026-10-12).

Consequence on hardware: expected values now model privileged 1.12, so a
test that touches a 1.12-only CSR (`menvcfg`, `senvcfg`, `henvcfg`,
`mconfigptr`) fails on this priv-1.11 core with an illegal-instruction trap
on that CSR. That is a known deviation of the board, not a hardware bug: the
SvH/SvHSm tests write `menvcfg` in the test body and cannot pass on a
priv-1.11 hart as written (#2717). The boot code's `*envcfg` writes stay
skipped (`#undef SM1P12P0_OR_LATER_SUPPORTED` in `rvmodel_macros.h`).
`extensions.H.geilen` is 0 to match `NUM_EXTERNAL_GUEST_INTERRUPTS: 0`.

H parameter sources: TRM tables 3-13 (hgatp Sv39x4/Sv48x4, 14-bit VMID
field), 3-30 (H CSRs), 3-31 (hstatus), 3-60 (hideleg 2/6/10), 3-61 (hedeleg
0-8,12,13,15). VMID width, guest external interrupts, tinst values, VS
tval/GPA reporting and misa.H mutability are UNVERIFIED.

Not applicable to P550: ExceptionsHV (needs V), InterruptsHGei (AIA), SstcH,
SvinvalH, SmstateenH, SsstateenH, SsnpmH, ZicfilpH, SmcntrpmfH, SvHZicbo*.

Earlier build on the hypervisor branch (2026-10-03, Sail 0.14.1): 82 hardware ELFs for H, HSm, ExceptionsH,
ExceptionsHSm, ExceptionsHF, InterruptsH, InterruptsHSm, PMPH, ZicntrH,
ZicntrHSm and 2 SvH tests; all inside the runner window. 39 SvH/SvHSm tests
fail in the Sail signature run with "Trap signature overflow" (cause under
investigation; candidate: A/D-bit handling, Svade/Svadu not declared).

## Validation (offline)

- UDB validation: pass.
- `sail_riscv_sim --validate-config`: pass.
- Build with Sail 0.14.1: committed `Zba,Zbb,Zihpm,PMPSm,SvSm` (400 steps) and
  generated `InterruptsSm,InterruptsS,ExceptionsSm,Sm,S,U,ZicntrSm,Sstvecd,Sscounterenw`
  (410 steps) all succeeded; 162 hardware ELFs load and enter inside
  `0x90000000`-`0xB0000000`.
- Not yet run on Megrez hardware.

## Probe-measured values (2026-10-05)

Ported from the `sifive_u74` Megrez config (csr_probe on the board): medeleg
writable mask 0xf0b55d (sail.json), IDs, HPM width 48, VMID width 0, and Sail
resolved from PATH. The probe also measured hedeleg mask 0xb1ff and hideleg
0x444, and that `menvcfg`, `henvcfg`, `mconfigptr` and `stimecmp` trap: tests
that need those CSRs because S/Sm are declared 1.12 for UDB are expected to
fail on this priv-1.11 core.
