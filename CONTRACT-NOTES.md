# QSWAP — contract reference notes (grounded study)

> **Source of truth:** `core-main-June-23-2026/core-main/src/contracts/Qswap.h` (2,492 lines), read in
> full on 2026-06-23, plus `qpi.h`'s `Collection` / `Array` / `uint128` / `div`. Written so we never
> re-derive QSWAP from memory and never drift toward assumed APIs. **If this disagrees with the source,
> the source wins.**

## 1. What QSWAP is
- A Uniswap-V2-style constant-product AMM on Qubic. **Contract index 13** (`contract_def.h:145`).
- **Core-protocol** — not independently deployable. Changes ship only via a network upgrade at an epoch
  boundary (QSWAP: proposal epoch 169, IPO 170, construction/first-use 171, per `contract_def.h`).

## 2. State (`StateData`)
- Fee config: `swapFeeRate = 30` (0.3%, base 10000); distribution `shareholderFeeRate = 27`,
  `investRewardsFeeRate = 3`, `qxFeeRate = 5`, `burnFeeRate = 1` (base 100 → LPs keep the remaining 64%);
  `poolCreationFeeRate = 20`.
- Fee accumulators (earned vs. distributed) for shareholders, invest-rewards, QX, burn.
- `investRewardsId` (I&R destination); cached QX `cachedIssuanceFee` / `cachedTransferFee`.
- **`mPoolBasicStates`** — `Array<PoolBasicState, QSWAP_MAX_POOL = 8192>`.
- **`mLiquidities`** — `Collection<LiquidityInfo, QSWAP_MAX_POOL * QSWAP_MAX_USER_PER_POOL = 2^21>`.

## 3. The two records
- `PoolBasicState { id poolID; sint64 reservedQuAmount; sint64 reservedAssetAmount; sint64 totalLiquidity; uint128 accFeePerLPX64; }`
- `LiquidityInfo { sint64 liquidity; uint128 feeDebtX64; uint64 accumulatedFee; }` — one per (pool, account).

## 4. Fee accounting (the key mechanism)
Classic *scaled reward-per-share*:
- `accFeePerLPX64` = per-pool running "fee per unit of LP", in **X64 fixed point** (value << 64).
- Each swap routes its LP slice as `accFeePerLPX64 += (lpFee << 64) / totalLiquidity`.
- A position's earned fee = `accumulatedFee + (liquidity * (accFeePerLPX64 - feeDebtX64)).high`
  (`.high` = the `>> 64`). `feeDebtX64` is the accumulator snapshot at the position's last touch.
- **LP fees stay in the reserves — there is NO separate claim.** A full exit `remove()`s the record and
  discards `accumulatedFee`. ⇒ a position's share of reserves **already includes** its fees. *(This is
  exactly why the proposal's Tier-1 fee fields are a subset of position value, not additive.)*

## 5. Storage: the `Collection` (`qpi.h:1315`)
- A hash-map of **PoV** (point-of-view `id`) → per-PoV priority queue stored as a **BST**.
- `liquidityPov(poolID, account) = account XOR poolID` → unique per (pool, LP); `headIndex` ~O(1).
- **Capacity must be 2^N** (`static_assert`); 8192 × 256 = **2^21 = 2,097,152** ✓.
- Ops used: `headIndex(pov, maxPriority)`, `element(idx)`, `add(pov, val, priority)`, `replace(idx, val)`,
  `remove(idx)`, `population()`, `capacity()`. QSWAP always uses priority `0`.
- ⚠️ `remove()` only **marks** the PoV for removal (to preserve collision chains) and **invalidates
  indices**; real reclaim needs `cleanup()` — which **QSWAP never calls**. Pre-existing trait, not the
  proposal's concern.

## 6. Functions (read-only, indices 1–8)
1 `Fees` · 2 `GetPoolBasicState` · 3 `GetLiquidityOf` · 4–7 `Quote{ExactQuInput, ExactQuOutput,
ExactAssetInput, ExactAssetOutput}` · 8 `InvestRewardsInfo`. **→ 9 and 10 are the next free slots.**

## 7. Procedures (write, indices 1–11)
1 `IssueAsset` · 2 `TransferShareOwnershipAndPossession` · 3 `CreatePool` · 4 `AddLiquidity` ·
5 `RemoveLiquidity` · 6–9 the four swaps · 10 `SetInvestRewardsInfo` · 11 `TransferShareManagementRights`.
- **AddLiquidity**: optimal-ratio match (Uniswap-router style); first mint locks `MIN_LIQUIDITY = 1000`
  to `SELF` and `√(quIn·assetIn)` to the user; subsequent add = `min(quΔL, assetΔL)`. 3 record write-sites
  (first-mint user / new record / existing `replace`).
- **RemoveLiquidity**: proportional burn of reserves; full exit `remove()`s, partial `replace()`s.
- **Swaps**: 0.3% fee split 27/5/3/1 to shareholders/QX/I&R/burn, remainder (64%) to LPs via
  `accFeePerLPX64`. Input-quote helpers add `+1` to round in the LPs' favor.
- Every op also charges a flat **`QSWAP_ADDITIONAL_FEE = 100,000` QU**, split 75% shareholders / 25% burn.

## 8. Math / safety idioms
- `uint128` multiply-before-divide; floor `div`; overflow guard `(.high != 0 || .low > 0x7FFF…)`.
- `sqrt(a, b)` (by reference, 3 `uint128` scratch) = `⌊√(a·b)⌋` (Newton). Same helper mints initial LP.

## 9. Lifecycle hooks
- `INITIALIZE` — sets the fee rates + `investRewardsId`.
- `BEGIN_EPOCH` — caches QX issuance/transfer fees (`CALL_OTHER_CONTRACT_FUNCTION(QX, Fees)`).
- `END_TICK` — distributes accumulated fees: I&R transfer, QX donation, shareholder dividends
  (`distributeDividends`, /676 computors), `qpi.burn`.
- `PRE_ACQUIRE_SHARES` → `allowTransfer = true`. **No `END_EPOCH`.**

## 10. How the LP Position Analytics proposal fits
- Tier 1 getter (index 9): pure read, no new state.
- Tier 2: `entryQu` / `entryToken` added to `LiquidityInfo` (+16 B/record ≈ +32 MiB; record **size** only,
  capacity stays 2^21). Credited at the 3 add sites — the existing-record path **guarded (F5)** so legacy
  positions never partially track — reduced proportionally on remove; getter index 10 returns IL /
  net-vs-hold.
- **Open crux for the core team:** state **migration** must zero-extend the ~2.1M existing records (the
  legacy handling depends on it). See `PROPOSAL.md` §7 Q4.
