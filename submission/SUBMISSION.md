# QSWAP LP Position Analytics — Submission Package

> Nothing here has been pushed anywhere. Opening the PR is your decision.

## The changeset — 2 files, purely additive
Against `qubic/core` (baseline `core-main`, 2026-06-23). **+224 / +583 lines added, 0 removed** — no
existing line is modified, so regression surface is minimal.

| File | What changes |
|---|---|
| `src/contracts/Qswap.h` | +2 `LiquidityInfo` fields (`entryQu`/`entryToken`); entry set/accrue at the 3 AddLiquidity write-sites + the **F5 legacy guard**; proportional entry reduction in RemoveLiquidity; **2 read-only getters** `GetPositionComposition` (fn index 9) and `GetPositionAnalytics` (fn index 10). |
| `test/contract_qswap.cpp` | **11 new GoogleTests** (entry lifecycle, composition, net-vs-hold & IL both directions, legacy guard + re-entry, non-LP reads, multi-remove, invariant fuzz). |

In this `submission/` folder:
- **`Qswap.h`** — the final modified contract (drop-in for `src/contracts/Qswap.h`).
- **`contract_qswap.cpp`** — the final modified test file (drop-in for `test/contract_qswap.cpp`).
- **`CHANGES.diff`** — unified diff vs the June-23 core, for review (`a/…` `b/…` repo-relative labels).

## How to open the PR
1. Fork / clone `qubic/core`, branch off `develop`.
2. Apply our changes:
   - **If your base ≈ June-23 core:** copy the two files above over the repo's versions (simplest), or `git apply submission/CHANGES.diff`.
   - **If upstream `Qswap.h` has since diverged:** integrate the additions by hand — they're +224 clearly-delineated lines, and `reference/qswap_position_analytics.h` is the annotated spec for each site.
3. Build + run: `test.exe --gtest_filter=ContractSwap.*` → expect **21 / 21**.
4. Subset check: rely on the repo's `contract-verify.yml` CI (runs the Qubic Contract Verification Tool automatically on the PR), or run it locally per `BUILD-AND-TEST-STATUS.md`.
5. Open the PR to `develop`; use **`PROPOSAL.md`** as the description; request a Core-dev review.

## Evidence (full detail in `TEST-RESULTS.md`)
- **21/21** `ContractSwap` tests on the real June-23 core — 11 new + 10 existing, no regressions.
- net-vs-hold proven **both** directions; invariant **fuzz**; F5 regression lock; non-LP clean-zero reads.
- **Subset compliance:** our additions **PASS** the official Qubic Contract Verification Tool
  (`reference/qswap_additions_check.h`). The full `Qswap.h` is checked by the same tool in the PR CI.

## Supporting docs (for reviewers)
- `PROPOSAL.md` — the full proposal (use as the PR description).
- `README.md` — brief index / table of contents.
- `REVIEW.md` — findings F1–F5 (incl. the F5 legacy-position fix).
- `reference/qswap_position_analytics.h` — annotated reference implementation.
- `CONTRACT-NOTES.md` — grounded QSWAP study.
- `TEST-RESULTS.md` / `BUILD-AND-TEST-STATUS.md` — test + build evidence and repro steps.
