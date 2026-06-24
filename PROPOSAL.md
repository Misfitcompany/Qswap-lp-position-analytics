# QSWAP — LP Position Analytics (fee split + impermanent loss) — PROPOSAL DRAFT

**Status:** DRAFT for internal review (Den of Misfits). **Not submitted.**
**Target:** Qubic core / `QSWAP` (contract index **13**).
**Motivation source:** the Den of Misfits LP & NFT tracker ([denofmisfits.com/impermanence](https://denofmisfits.com/impermanence)), which had to
reconstruct this off-chain and hit a hard wall on one piece (entry price / cost basis) — and absent a
canonical on-chain source, **clients will easily and incorrectly report this data, either knowingly or
unknowingly**.

> ⚠️ Process note: QSWAP is a **core-protocol** contract, not an independently deployable one.
> Nothing here goes live by our hand — this is a *proposal* for the Qubic core team, which would
> be adopted (if accepted) via a network upgrade at an epoch boundary. Submitting it means engaging
> the **public** Qubic repo/process.

> 🙏 We're outside contributors, not core maintainers — you know the roadmap, the storage budget, and
> the upgrade mechanics far better than we do. Please treat this as a worked-out **starting point, not a
> finished answer**: we'd be glad to be steered to the minimal **Option B**, the logs-indexer route
> (§7.5), or a different design entirely.

> 📄 **Reference implementation:** [`reference/qswap_position_analytics.h`](reference/qswap_position_analytics.h)
> — reconciled line-by-line against the live QSWAP source (record layout, `sqrt(a,b)` signature, the 3 add
> write-sites, function indices 9/10, `state.get()/.mut()`, `uint128` IL math).
>
> ✅ **Validated, not just sketched.** These changes were integrated into the contract, compiled, and run
> against the real Qubic core (`core-main`, June 2026) — **all 21 `ContractSwap` tests pass**: our 11 new
> analytics tests (entry tracking + accumulation, composition/fee-split, net-vs-hold & IL in *both*
> directions incl. a positive LP-ahead case, non-LP/empty-pool reads, multi-remove, an invariant **fuzz**
> test, and a regression test that locks the legacy-position fix) *plus* the 10 existing QSWAP tests, so
> nothing regresses.
>
> 🛡️ **Subset-compliant.** Our additions also **PASS the official [Qubic Contract Verification Tool](https://github.com/Franziska-Mueller/qubic-contract-verify)** — the same forbidden-C++-construct checker the core CI runs on PRs (no `/`/`%`, no `[]`, no pointers/floats/strings/globals). Full breakdown + repro steps in [`TEST-RESULTS.md`](TEST-RESULTS.md). We did the build-and-test work to lighten your review — not to presume the outcome.

---

## 1. Summary

Two additions so an LP position can be fully understood from chain state by *any* client:

1. **(Easy) Composition view** — return, in actual QU and token amounts, what a position holds right
   now: its **QU side** and **token side**, plus the **earned-fee split** (QU side / token side).
   *Purely derived from data the contract already exposes — so any client shows it with zero math.*

2. **(Substantive / the real ask) Entry tracking → impermanent loss & net-vs-hold** — record each
   position's **net deposited QU and token**, enabling **exact impermanent loss** and **"ahead of /
   behind simply holding"** to be read on-chain.
   *Requires a small amount of new per-position state. This is the piece that cannot be reconstructed
   off-chain today.*

**Why #2 matters (the logs, addressed head-on):** QSWAP *does* emit the deposit amounts —
`AddLiquidityMessage` / `RemoveLiquidityMessage` carry `quAmount` / `assetAmount`. But they are **not
usable for per-position reconstruction**:
- Contract `LOG_INFO` messages are **not returned by the identity-keyed event archive**. We tested a
  live wallet query against `rpc.qubic.org/query/v1/getEventLogs` and got back **only transfer logTypes
  0/2/3** (QU transfer, asset ownership/possession) — never the QSWAP messages.
- `AddLiquidityMessage` omits the **account** (only the tx source identifies it); `RemoveLiquidityMessage`
  omits **both account and pool** (`assetIssuer`/`assetName`).
- So off-chain reconstruction would require a full-archive, QSWAP-wide indexer correlating every tx to
  its invocator — and removes still couldn't be attributed to a pool.

Storing two numbers per position and serving them via a getter (exactly like the existing
`GetLiquidityOf`) makes this a simple, reliable per-position read for **everyone**, no indexer required —
and yields accurate IL *and* true cost basis.

---

## 2. Current state (as observed from the deployed contract)

- `GetPoolBasicState(issuer, name) → { poolExists, reservedQuAmount, reservedAssetAmount, totalLiquidity, accFeePerLP }`
- `GetLiquidityOf(issuer, name, account) → { liquidity, earnedFees }`
  - `earnedFees` is the position's total fee claim **in QU**, updates **per swap** (event-driven).
  - formula: `accumulatedFee + (uint128(liquidity) × (accFeePerLPX64 − feeDebtX64)).high`
- Per-position record: `struct LiquidityInfo { sint64 liquidity; uint128 feeDebtX64; uint64 accumulatedFee; }`
- Derived today by clients:
  - `share = liquidity / totalLiquidity` · `price = reservedQuAmount / reservedAssetAmount`
  - `value = 2 × share × reservedQuAmount`  (position value, both sides, in QU)

> Note: the LP fee share **stays in the pool reserves** (no separate claim; full exit `remove()`s the
> record and discards `accumulatedFee`). So a position's reserve share **already includes its fees**.

---

## 3. Proposed additions

### Tier 1 — Position & fee composition (NO new state) · function index 9

A read-only getter returning, in actual QU and token amounts, *what you hold right now* — position and
fee split — so no LP does any math in any client:

```
GetPositionComposition(issuer, name, account) -> {
  positionQuSide,      // = share × reservedQuAmount        (QU)
  positionTokenSide,   // = share × reservedAssetAmount     (token units)
  earnedFeesQu,        // = existing earnedFees             (QU)
  feeQuSide,           // = earnedFeesQu / 2                (QU)
  feeTokenSide         // = (earnedFeesQu / 2) at price     (token units)
}
```

Pure arithmetic on existing state (no new storage). **KEPT in the proposal** — it lets any LP, in any
client, see how much QU and token they hold with zero extra steps.

> ⚠️ **`positionQuSide`/`positionTokenSide` ALREADY INCLUDE earned fees** (the fee share lives in the
> reserves). So `feeQuSide`/`feeTokenSide` are an *"of which, fees"* breakdown — **not** a bucket to add
> on top of the position. Clients must not sum them.

### Tier 2 — Entry tracking → IL & net-vs-hold (NEW state, the real change) · function index 10

**New per-position state** (added to `LiquidityInfo`):

| field | type | meaning |
|---|---|---|
| `entryQu`    | sint64 | cumulative QU deposited, net of removes |
| `entryToken` | sint64 | cumulative token deposited, net of removes |

(`sint64` to match `liquidity`/reserves and the signed net-vs-hold math.)

**Maintenance (the only logic change):**

- **Add liquidity:** credit `entryQu += quTransferAmount; entryToken += assetTransferAmount` (the
  post-optimal-ratio amounts). In the live source this is **3 write-sites**: initial-mint user record,
  subsequent-add new record, subsequent-add existing record (`replace`). The SELF MIN_LIQUIDITY lock
  record keeps entry = 0. The existing-record path accrues entry only for **already-tracked** records
  (entry ≠ 0), so a legacy pre-upgrade position is never left *partially* tracked — see §5 and the F5
  guard in the reference.
- **Remove liquidity** of fraction `f = burnLiquidity / lpBefore` (capture `lpBefore` before the `-=`):
  `entryQu -= f × entryQu; entryToken -= f × entryToken`  *(proportional — preserves entry-per-LP).*
  Full exit (`liquidity == 0`) `remove()`s the record → entry vanishes (correct).
- **Fees auto-compounding do NOT touch entry** (they aren't deposits).

**New read-only getter — returns FINISHED numbers (no client math):**

```
GetPositionAnalytics(issuer, name, account) -> {
  entryQu, entryToken,   // your deposit (cost basis), raw
  currentValueQu,        // = 2 × share × reservedQuAmount   (position now, both sides, in QU)
  heldValueQu,           // = entryQu + entryToken × price    (if you'd simply HELD your deposit)
  netVsHoldQu,           // signed: currentValueQu − heldValueQu  (+ ahead / − behind; fees INCLUDED)
  netVsHoldTokenSide,    // same result, expressed in token units
  impLossPpm,            // signed ≤0, parts-per-million: 2·√r/(1+r) − 1, r = price/(entryQu/entryToken)  (−27000 = −2.70%)
  impLossQu,             // the IL drag as a QU amount (≈ heldValueQu × impLossPpm / 1e6)
  entryTracked           // 1 = entry recorded (the numbers above are meaningful); 0 = legacy pre-upgrade position (held/netVsHold/IL = 0)
}
```

Two distinct "gain/loss" numbers, both returned finished:

- **`netVsHoldQu` — the bottom line.** "Am I ahead of or behind simply holding?" Fees included. The
  number an LP acts on; also given in token units (`netVsHoldTokenSide`).
- **`impLossPpm` / `impLossQu` — the pure impermanent-loss drag** (always ≤ 0) that the fees offset.

> **Why there is no separate "QU gained" and "token gained":** as price moves, the pool *rebalances*
> your position — you hold MORE of the token when its price falls and LESS when it rises. Those
> per-side swings are the rebalancing mechanism, **not** profit or loss. The real result is a single
> VALUE figure (`netVsHoldQu`), which we also mirror in token terms. One finished number, by design.

> **Two ways to ship this — we lean toward A, but B is fully legitimate:**
>
> - **Option A — full (our lean):** the contract returns the finished fields above (`netVsHoldQu`,
>   `netVsHoldTokenSide`, `impLossPpm`, `impLossQu`). Every client shows identical numbers, no math, no
>   risk of two dashboards disagreeing. Uses the contract's existing `sqrt(a,b)` helper.
> - **Option B — minimal:** the contract stores only `entryQu` + `entryToken` and returns those plus
>   `currentValueQu` / `heldValueQu` **and the free `entryTracked` flag**; each client finishes
>   `netVsHold` / IL itself (one line). Drops the in-contract `sqrt`. **Equally reasonable if you'd rather
>   keep contract code to a minimum — and just as safe for legacy positions as A:** the F5 maintenance
>   guard (shared by both options) keeps pre-upgrade positions at `entry = 0`, and `entryTracked` tells
>   clients to show "—" for those instead of a bogus net-vs-hold.
>
> Either way the **storage** ask is the same two fields — the only part that *must* be on-chain. And the
> DoM dashboard displays the full set regardless: under A it reads them from chain; under B it computes
> them from the two entry fields (math it already does). So A-vs-B only changes whether *other* clients
> get the finished numbers for free.

---

## 4. Worked example

Deposit 1,000,000 QU + 100,000 TOK (entry price 10 QU/TOK). Later price = 16 QU/TOK (r = 1.6).

- `entryQu = 1,000,000`, `entryToken = 100,000`
- `heldValueQu = 1,000,000 + 100,000 × 16 = 2,600,000`  (if you'd just held)
- Pure IL = `2√1.6 / (1 + 1.6) − 1 = −2.70%` → `impLossPpm = −27,000`, `impLossQu ≈ 2,600,000 × −0.0270 ≈ −70,200`
- Say `earnedFeesQu = 80,000`, so `currentValueQu ≈ 2,600,000 − 70,200 + 80,000 = 2,609,800`
- `netVsHoldQu = 2,609,800 − 2,600,000 = +9,800` → **≈ 9.8k QU AHEAD of holding**: the +80k of fees more
  than offset the −70.2k impermanent-loss drag.

> *These figures are rounded for readability. The contract emits exact fixed-point integers — for this
> case `impLossPpm = −26,992` (≈ −2.70%), verified against the built contract — so a reviewer who runs it
> sees −26,992, not a "doc says −27,000" discrepancy.*

---

## 5. Edge cases / implementation notes

- **Multiple adds at different prices** → `entryQu/entryToken` accumulate, so the implied entry price is
  the deposit-weighted average. Simple and correct; no per-add array needed.
- **Partial removes** → proportional reduction (above). No realized-PnL bookkeeping required.
- **Integer math / overflow** → `uint128` throughout the IL ratio: `reservedQuAmount × entryToken × 1e6`
  reaches ~10³⁶ (fits `uint128`'s ~3.4×10³⁸, blows past `sint64`). Use the existing `sqrt(a,b)` helper
  (`= floor(√(a·b))`); `sqrt(r_ppm, 1e6) = floor(√r × 1e6)`.
- **Storage (stated honestly)** → two `sint64` per position = +16 B/record. `mLiquidities` capacity =
  `QSWAP_MAX_POOL × QSWAP_MAX_USER_PER_POOL = (8192 × X_MULTIPLIER) × 256 ≈ 2.1M × X_MULTIPLIER` records,
  statically allocated → **≈ +32 MiB × X_MULTIPLIER always-on** (record ~32 B → 48 B, +50%). This is the
  number to weigh. One-field fallback (`entryValueQu` only) ≈ +16 MiB × X_MULTIPLIER, but loses the clean
  IL decomposition. *Open question for core devs: is that budget acceptable?* This grows the record
  **size** only — `mLiquidities`' capacity (`QSWAP_MAX_POOL × QSWAP_MAX_USER_PER_POOL` = `2,097,152 × X_MULTIPLIER`; `2^21` with today's `X_MULTIPLIER = 1`) stays a power of two, as `Collection<>`
  requires (`static_assert`), so the collection's structure/indexing is unchanged.
- **Legacy positions at upgrade** → no on-chain history to backfill, so existing positions begin
  **untracked**. The getter reports `entryTracked = 0` for them and leaves `heldValueQu` / `netVsHold*` /
  `impLoss*` at 0 — so an untracked position never shows a bogus "100% ahead of holding"; `currentValueQu`
  stays valid. A legacy position **stays untracked even if it adds more liquidity** — the existing-record
  maintenance path accrues entry only for already-tracked records (the reference's **F5 guard**), so a
  pre-upgrade position is never left *partially* tracked (which would over-state net-vs-hold). It becomes
  tracked only after a full exit + fresh re-entry. Same "re-anchor from a launch point" pattern the DoM
  tracker uses for its Season 0 — acceptable, clearly labeled to users, **zero extra storage**. (This
  assumes the upgrade zero-initialises the two new fields for existing records — see §7 Q4.)

---

## 6. Backwards compatibility

Additive only. `GetLiquidityOf` and `GetPoolBasicState` unchanged; new state defaults to 0 for existing
positions; the new getters (indices 9, 10) are independent. No existing client breaks.

---

## 7. Open questions for the Qubic / QSWAP core team

1. Storage budget for two extra `sint64` per LP position (≈ +32 MiB × X_MULTIPLIER always-on)?
2. Appetite for IL/net-vs-hold *in* the contract (Option A, uses the existing `sqrt`), or expose only
   `entryQu`/`entryToken` and leave analytics to clients (Option B, smallest)?
3. Removes: proportional reduction (recommended) vs a realized-PnL model — preference?
4. **State migration:** the upgrade must zero-initialise the two new fields for the ~2.1M existing
   `LiquidityInfo` records — the legacy handling in §5 depends on that zero-extension. Does the QSWAP
   upgrade path guarantee it, or is an explicit migration/seed step needed? (And: accept
   "from-upgrade-forward" tracking for pre-existing positions, or seed them?)
5. Alternatively: would you rather make the existing add/remove **logs** indexer-friendly (add `account`
   to `AddLiquidityMessage`; add `account` + pool to `RemoveLiquidityMessage`; index contract messages by
   identity)? That avoids on-chain state but pushes the burden onto archive infrastructure + every client
   running an indexer. We think the getter is the cleaner, self-contained fix — but it's your call.

---

## 8. Scope reminder

- **Tier 1 (composition + fee split)** is derivable off-chain (the DoM dashboard shows it today), but
  KEPT: as an on-chain getter it lets *any* client show how much QU + token a position holds — and how
  its fees split — with zero extra steps.
- **Tier 2 (entry tracking)** is the part that **cannot** be done off-chain (logs aren't queryable
  per-position; see §1) and is the real reason to touch the contract. If only one storage change ships,
  it should be `entryQu` + `entryToken`.
