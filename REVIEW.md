# Review findings + triage (from the smart-contract agent, 2026-06-22)

The SC agent reconciled the proposal against the **current** QSWAP source line-by-line. Verdict:
data model + IL math fundamentally sound; two strategic findings + concrete reconciliation fixes.
This file tracks the findings and our disposition. (Repo is DoM-owned; SC agent stays the contract
authority and out of these files.)

## ✅ Finding 1 — entry amounts emitted but NOT queryable per-wallet (RESOLVED 2026-06-22 → Tier 2 stands)
Current QSWAP `LOG_INFO`s the actual amounts on every add/remove:
- `AddLiquidityMessage { assetIssuer, assetName, userIncreaseLiquidity, quAmount, assetAmount }`
- `RemoveLiquidityMessage { quAmount, assetAmount }`

So "entry amounts can't be recovered off-chain" is too strong. Narrower real gaps:
- **Keying:** add-log omits `account` (only the tx source identifies it); remove-log omits `account`
  AND pool (`assetIssuer`/`assetName`). Attribution requires correlating to the tx — fragile.
- **Archival:** can the public archive return all historical add/remove logs from genesis (with tx source)?

**DoM side (what we already do):** `events.js` reconstructs adds/removes from transfer legs (QU logType 0
+ token logType 2, both WALLET↔QSWAP), accumulating `addQu`/`addTok` per pool, keyed to owner+pool. So
we already extract deposited amounts — BUT they UNDERCOUNT the position (WP ≈5.7M captured vs ≈24.5M
position at flat price / ~0 fees; previously attributed to thin-pool notional marking).

**TESTED (live, 2026-06-22):** queried `getEventLogs` for the owner wallet (source+destination) = 413
unique logs. logType tally = **{0:181, 2:116, 3:116}** — ONLY transfer types (QU / asset ownership /
possession). The QSWAP contract messages (type 4/5) **do NOT come back keyed to the wallet at all** — the
archive only surfaces transfer legs. Transfer-leg method detects 44 adds / 0 removes over 226 txs.

**RESULT → Tier 2 stands.** The amounts are emitted but are **not queryable per-position** via the
identity-keyed archive. Off-chain reconstruction would need a full-archive, QSWAP-wide indexer correlating
each tx to its invocator — and `RemoveLiquidityMessage` has no pool/account, so removes can't be attributed
at all. So the "just read/key the logs" shortcut is NOT viable for a client; the on-chain getter is the
clean, self-contained fix (and it *strengthens* the proposal). Corollary: **our dashboard's cost basis
stays on the rebased/Season-0 approach** — finding #1 did not unlock an off-chain fix.

Addressed head-on in PROPOSAL §1 + open-question #5 (offer the archive-indexer alternative, recommend the
getter). Reviewers will raise the logs; we get ahead of it.

## ✅ Finding 2 — Tier 1 fees are a SUBSET of position value, not additive (APPLIED to spec; ⏭ dashboard fee-framing check pending)
In this QSWAP the LP's fee share stays in the pool reserves (`accFeePerLPX64`/`accumulatedFee` is an
accounting overlay; no separate claim — full exit `remove()`s the record and discards `accumulatedFee`).
So `positionQuSide`/`positionTokenSide` ALREADY include earned fees. Showing "position + fees" double-counts.
- **Fix:** Tier 1 must label the fee fields as "of which, fees: X" (a breakdown), not an additive bucket.
- Tier 2 already correct (`netVsHoldQu` = fees INCLUDED).
- **DoM dashboard check:** confirm the live panel frames earned fees as part of the position, not on top
  (current copy "if you withdrew, this is roughly how it splits" already leans right — verify, tighten if needed).

## ✅ Finding 3 — IL numerator can wrap uint128 for high-supply tokens (APPLIED to reference 2026-06-22, by SC agent at owner's request)
Caught in the SC agent's verification pass on the committed reference (NOT in the first review). The 3-way
numerator `reservedQu * entryToken * 1e6` reaches ~1e39 for a near-max-supply token (entryToken up to ~9.2e18)
in a multi-trillion-QU pool — past uint128 max (3.4e38) — and would WRAP silently (no `.high` guard like the
swap helpers), emitting a garbage IL. Reachable only at ~25%-of-supply pool + near-max-supply token (improbable,
but possible as supply grows; a wrong number on a financial display).
- **Rejected the interleave-divide "fix"** (divide before the x1e6 scale): it UNDERFLOWS to 0 for a cheap-token /
  QU-heavy position (entryQu > reservedQu*entryToken) — *more* reachable than the overflow it would prevent.
- **Applied:** keep scale-first (precision-correct); compute `rNum2 = reservedQu*entryToken` (<= ~1e33, always fits),
  `rNum = rNum2 * 1e6`, and detect the wrap via `div(rNum, 1e6) != rNum2` -> skip IL (leave 0; netVsHold still valid).
  Plus a `rPpm.high != 0` guard before the `sint64(rPpm.low)` cast.

## ✅ Finding 4 — legacy positions reported a bogus net-vs-hold (APPLIED to reference + PROPOSAL 2026-06-22, by SC agent at owner's request)
Also from the verification pass. Only the IL sub-block was guarded by `entryQu>0 && entryToken>0`; `heldValueQu`
and `netVsHoldQu` were computed unconditionally. A pre-upgrade (untracked) position has entry==0 -> heldValueQu==0
-> `netVsHoldQu == currentValueQu`, i.e. a bogus "100% ahead of holding". And EVERY existing position is legacy
until its next add/remove, so this is the transition-period default.
- **Applied:** added `uint8 entryTracked` to `GetPositionAnalytics_output`; set it `(entryQu>0 && entryToken>0)`
  right after `currentValueQu`, and early-return if untracked (held/netVsHold/IL stay 0; entryQu/entryToken/
  currentValueQu/entryTracked still returned). PROPOSAL Tier-2 output block + legacy edge-case note updated to match.

## ✅ Finding 5 — legacy "top-up" left a position PARTIALLY tracked → inflated net-vs-hold (RESOLVED 2026-06-23, independent-reviewer pass)
F4's `entryTracked` flag only catches `entry == 0`. But a legacy (pre-upgrade) position that *adds*
liquidity after the upgrade hits the existing-record `replace` path, which unconditionally did
`entryQu += quTransferAmount` → entry becomes > 0 reflecting **only** the post-upgrade top-up, while
`currentValueQu`/`liquidity` reflect the **whole** position. Result: `entryTracked` flips to 1 and
`netVsHoldQu = currentValue(whole) − held(top-up only)` is wildly overstated. Topping up an existing LP
position is a common action, so for a public submission this would mislead.
- **Fix (zero extra storage):** the `replace` path is reached only for a pre-existing record; every
  post-upgrade record was created via `add()` with entry > 0, and partial removes can't floor entry to 0
  while liquidity > 0 — so `entry == 0` there reliably means "legacy". Guard the accrual:
  `if (entryQu != 0 || entryToken != 0) { entryQu += quTransferAmount; entryToken += assetTransferAmount; }`.
  Legacy positions stay untracked (read 0) until a full exit + fresh re-entry. No flag/byte needed.
- **Rejected** the heavier `uint8 entryTracked` record flag (≈ +8 B/record with alignment) — only worth it
  if legacy top-ups must self-track, which isn't required.
- **Applied** to `reference/qswap_position_analytics.h` (site (c) guard + F4/summary/header comments) and
  PROPOSAL §3/§5/§7-Q4. Verified against source: `quTransferAmount`/`assetTransferAmount` are the post-ratio
  deposits; the replace path is `Qswap.h:1320-1328`; both `add()` sites set entry > 0; the remove floor-div
  can't zero a tracked entry.

## Reconciliation fixes (✅ APPLIED 2026-06-22 to reference + PROPOSAL, verified against the source)
- **Record:** `struct LiquidityInfo { sint64 liquidity; uint128 feeDebtX64; uint64 accumulatedFee; }` →
  add `sint64 entryQu; sint64 entryToken;`. **Use `sint64`** (PROPOSAL table wrongly said uint64; the
  reference .h `sint64` is correct).
- **Deposit vars to credit:** `locals.quTransferAmount` / `locals.assetTransferAmount` (post optimal-ratio,
  after refund — NOT the desired inputs).
- **AddLiquidity = 3 write-sites:** (a) first-mint user record (`liquidity = increaseLiquidity − MIN_LIQUIDITY`),
  (b) subsequent-add new record (`add()`), (c) subsequent-add existing record (`replace()`). Set/`+=` entry in
  all three. (The `SELF` MIN_LIQUIDITY lock record keeps entry = 0.)
- **RemoveLiquidity:** `lpBurned = input.burnLiquidity`, `lpBefore = userLiquidity.liquidity` (capture BEFORE
  the `-=`). Proportional reduction → `replace()` (partial) / `remove()` (full exit → entry vanishes, correct).
- **Function indices:** `GetPositionComposition = 9`, `GetPositionAnalytics = 10` (functions stop at 8 =
  `InvestRewardsInfo`; procedures are a separate 1–11 list).
- **Getter template:** copy `GetLiquidityOf` (`FindPoolSlotReadOnly` → `mPoolBasicStates.get(slot)` →
  `liquidityPov(poolID, account, r)` → `mLiquidities.headIndex/element`). Reuse its earnedFees formula:
  `accumulatedFee + (uint128(liquidity) * (accFeePerLPX64 − feeDebtX64)).high`.
- **sqrt signature:** `static sint64 sqrt(sint64& a, sint64& b, uint128& prod, uint128& y, uint128& z)` →
  `floor(√(a·b))`, takes REFERENCES (can't bind a temporary). Call `sqrt(X, one, p, y, z)` with `one=1` as
  locals. (Same helper QSWAP uses to mint initial LP = `√(quIn·assetIn)` — name that call site.)
- **Overflow → uint128 throughout** the IL numerator: `div(uint128(reservedQu)*uint128(entryToken)*uint128(1000000),
  uint128(reservedAsset)*uint128(entryQu))` (`reservedQu·entryToken·1e6` ≈ 10³⁶, fits uint128, blows sint64).
- **QPI body style:** current QSWAP uses brace-bodied functions `PUBLIC_FUNCTION_WITH_LOCALS(X){ ... }` —
  swap the reference's `_` end-terminator → `{ }`.
- **Worked-example error:** IL at r=1.6 is **−2.70%** (`2·√1.6/2.6 − 1 = −0.0270`), not "≈ −2.0%". `impLossQu`
  ≈ −70.2k, so the "−40k behind, fees offset" narrative doesn't reconcile (−70k IL + 70k fees ≈ 0). Rewrite the example.
- **Storage — state honestly:** `mLiquidities = Collection<LiquidityInfo, QSWAP_MAX_POOL * QSWAP_MAX_USER_PER_POOL>`
  ≈ 8192 · X_MULTIPLIER · 256 records, statically allocated. +2 sint64 = +16 B/rec → **≈ 32 MiB × X_MULTIPLIER**
  always-on (record 32 B → 48 B, +50%). One-field fallback (`entryValueQu`) ≈ 16 MiB × X_MULTIPLIER. Lead the
  fallback as the conservative option.

## Submission-readiness checklist (SC agent's bottom line)
1. Resolve finding #1 (logs/archive) FIRST — may shrink to a few log fields or kill Tier 2.
2. Fix Tier 1 fee presentation (subset, not additive).
3. Reconcile impl details (sqrt sig, uint128, 3 add write-sites, sint64, brace bodies, indices 9/10).
4. Correct the worked example (−2.70%).
5. State storage in real numbers; lead with the one-field fallback.
6. ✅ Verification pass (SC agent) DONE — F3 (IL uint128 overflow/wrap guard) + F4 (entryTracked + legacy guard)
   applied to reference + PROPOSAL. IL block, the `sqrt(rPpm, 1e6)` usage, the 3 add write-sites, and the
   proportional remove all verified correct against the source.
7. ✅ Independent-reviewer pass (2026-06-23) DONE — full QSWAP source studied end-to-end (all 2,492 lines)
   + the `Collection` storage. F5 (legacy top-up → partial tracking) found and fixed via the zero-storage
   entry guard. 2^N capacity confirmed satisfied (storage change is element-size only); state-migration
   zero-extension flagged as the core-team crux (PROPOSAL §7 Q4). Grounded reference saved as `CONTRACT-NOTES.md`.

## Open offer from SC agent
Will draft a corrected `qswap_position_analytics.h` with real signatures/types if we want — but it
stays out of these files unless asked. Default plan: **DoM applies fixes in-repo against the source;
SC agent verifies.**
