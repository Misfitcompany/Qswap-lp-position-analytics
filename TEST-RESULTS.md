# QSWAP LP Position Analytics — TEST RESULTS ✅  (2026-06-23)

## Result: ALL PASS — 21 / 21  +  subset-compliance PASS
Built and run against the **real Qubic core** (`core-main-June-23-2026`) with MSVC (VS Build Tools
2022, MSVC 14.44) + GoogleTest. The suite was **hardened in three passes**: a 3-way adversarial audit, a
coverage review (positive net-vs-hold, down-move IL, legacy re-entry, non-LP reads, multi-remove), and a
property-based **invariant fuzz** test. The additions also pass the official Qubic subset checker (below).

```
[==========] 21 tests from ContractSwap
[  PASSED  ] 21 tests.
EXIT: 0
```

### Our 11 new tests — all OK

**Entry accounting**
- ✅ `PositionAnalytics_EntryTracking` — entry == deposit on add; reduces proportionally on a partial
  remove; record (and entry) gone on full exit.
- ✅ `PositionAnalytics_EntryAccumulation` — a second add accumulates entry (200k+200k → 400k QU,
  100k+100k → 200k token), locking the existing-record `+=` path (the F5-guard *taken* branch).
- ✅ `PositionAnalytics_MultiRemove` — entry reduces proportionally across **two** sequential partial
  removes, stays > 0, and preserves the 2:1 deposit ratio throughout.

**Composition (Tier 1, idx 9)**
- ✅ `PositionComposition_FeeSplit` — composition = the LP's share of reserves on **both** sides;
  `earnedFeesQu` matches `GetLiquidityOf`; the fee split is a subset of the position, never additive.

**Net-vs-hold & IL (Tier 2, idx 10) — both directions**
- ✅ `PositionAnalytics_NetVsHold_and_IL` — price **up**: held-value correct; independent economic
  checks (`held > current`, `netVsHold < 0`); IL negative, sane band.
- ✅ `PositionAnalytics_PriceDown_IL` — price **down** (r < 1): IL still ≤ 0 (symmetric) and net-vs-hold
  negative in both units. Proves the math + signs handle r < 1, not only r > 1.
- ✅ `PositionAnalytics_NetVsHold_Positive` — the headline GREEN state: a joiner LP ends **ahead** of
  holding after fee round-trips that leave price ~entry — `netVsHoldQu > 0` and `netVsHoldTokenSide > 0`,
  IL ≈ 0. The only test exercising the positive branch.

**Legacy / robustness**
- ✅ `PositionAnalytics_F5_LegacyGuard` — a legacy (zeroed-entry) top-up stays `entryTracked == 0` /
  `netVsHoldQu == 0` (no inflated number); proves the guarded path ran (liquidity grew). **Fails without
  the F5 guard.**
- ✅ `PositionAnalytics_LegacyReentry` — a legacy position that **fully exits and re-enters** becomes a
  fresh *tracked* position; composition stays valid on a legacy record.
- ✅ `Position_NonLpAndEmptyQueries` — both getters return **clean zeros** for a non-existent pool and a
  non-LP account; a positive control confirms a real LP still reads non-zero.

**Property-based**
- ✅ `PositionAnalytics_InvariantFuzz` — a deterministic randomized walk (30 steps, price driven up *and*
  down, a position repeatedly shrunk) asserting the invariants that must hold for **every** reachable
  state, on both a creator and a joiner: entry ≥ 0; `netVsHoldQu == currentValueQu − heldValueQu`
  exactly; **`−1,000,000 ≤ impLossPpm ≤ 0`** (catches any `uint128` overflow garbage *and* sign bugs);
  token-side net mirrors the QU-side sign; `entryTracked ∈ {0,1}`. Fixed-seed LCG → fully reproducible.

### 10 existing QSWAP tests — all still OK (no regressions)
InvestRewardsInfoTest · QuoteTest · IssueAssetAndTransferShareManagementRights · SwapExactQuForAsset ·
SwapQuForExactAsset · SwapExactAssetForQu · SwapAssetForExactQu · CreatePool · LiqTest1 · LiqTest2.
→ The additions (entry fields, F5 guard, proportional remove, getters 9/10) leave existing
add / remove / swap behavior unchanged.

## Subset compliance — Qubic Contract Verification Tool ✅
Our additions **PASS** the official [Qubic Contract Verification Tool](https://github.com/Franziska-Mueller/qubic-contract-verify)
— the same forbidden-C++-construct checker the `qubic/core` CI runs automatically on every PR (it enforces:
no `/`/`%` → `div()`/`mod()`, no `[]` arrays, no pointers, no floats, no string/char literals, no globals,
integer-only public interface, locals only via `_WITH_LOCALS`, etc.).

- **Tool validated first:** built locally from source (MSVC + CMake + its bundled flex) and checked
  against its own corpus — `test_ok.h` → PASSED; `test_fail_div` / `_array_indexing` / `_float_literal`
  → FAILED with the correct messages. So the checker itself works and enforces the right rules.
- **Our code PASSES:** both getters (idx 9/10), the two `LiquidityInfo` fields, and the entry-accounting
  statements (F5 guard + proportional reduction) — extracted verbatim into a minimal contract
  (`reference/qswap_additions_check.h`, included in this proposal) — return **`Contract compliance check PASSED`**.
- **Full file via CI:** the local build can't parse the entire 2,500-line `Qswap.h` in reasonable time
  (a known CppParser limit on large files — the maintainers budget 15 min and note it "can get stuck");
  the **complete integrated `Qswap.h` is checked by this same tool automatically in the PR CI.**

This corroborates the line-by-line manual review: every `/` and `[]` in our `.h` is inside a comment, all
division uses `div()`, and there are no floats / pointers / globals / forbidden constructs.

## Two-way by design: what net-vs-hold vs IL actually report
LP is a two-way road, and the getters reflect that with **two different signed numbers**:
- **`netVsHoldQu` / `netVsHoldTokenSide`** — the all-in "am I ahead of just holding?" number. Fully
  two-way signed: **negative** when you're behind, **positive** once fees outrun divergence. Both
  branches are proven (NetVsHold_and_IL / PriceDown_IL negative; NetVsHold_Positive positive).
- **`impLossPpm` / `impLossQu`** — pure impermanent loss, **always ≤ 0 by definition**. IL is symmetric:
  a token that 4×'s up and one that 4×'s down both show the same −20% — *any* divergence from entry costs
  vs holding. That's the metric, not a missing downside. The relationship is `netVsHold = IL + fees`.

### A real finding from the positive test
The pool **creator** permanently forfeits the one-time `MIN_LIQUIDITY` lock (1000 units to SELF), worth
`≈ 2000 × √price` QU regardless of deposit size (~6,325 QU at price 10). So a creator can read *slightly
behind holding* until accrued fees clear that lock — which is **correct**, not a bug. The positive test
therefore measures a normal **joiner**, isolating pure fees-vs-IL. Worth a one-line UX note to reviewers.

## Audit (2026-06-23)
Three parallel adversarial audits + a convergence pass, then a coverage review, then a property-fuzz pass:
- **Implementation ↔ reference spec:** verified line-by-line identical — the `.h` we'd submit is exactly
  what was built and tested.
- **PROPOSAL ↔ code:** accurate end-to-end; precision touches applied (exact `impLossPpm = −26,992`; the
  `2^21 × X_MULTIPLIER` capacity phrasing).
- **Test adequacy:** pass 1 closed 3 gaps (additive-entry, token-side composition, net-vs-hold sign);
  pass 2 added 5 tests (positive net-vs-hold, down-move IL, legacy re-entry, non-LP reads, multi-remove);
  pass 3 added the invariant fuzz — taking the suite from 14 → 21.

## What this proves
The proposal is integrated into the real contract, compiles clean (0 warnings), passes a hardened
**21-test** behavioral suite (incl. an invariant fuzz and net-vs-hold proven in **both** directions), and
its additions **pass the official Qubic subset-compliance tool**. Submission-grade.

## Reproduce
1. Build + tests: `cmd /c "\"C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat\" && msbuild C:\Users\alanl\qsw\test\test.vcxproj /p:Configuration=Debug /p:Platform=x64 /m"`
2. Run tests: `C:\Users\alanl\qsw\test\x64\Debug\test.exe --gtest_filter=ContractSwap.*`
3. Subset check (after building the verification tool, see BUILD-AND-TEST-STATUS.md):
   `contractverify.exe reference\qswap_additions_check.h`  → `Contract compliance check PASSED`
