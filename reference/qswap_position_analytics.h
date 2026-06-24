// ============================================================================
// QSWAP — LP Position Analytics — REFERENCE IMPLEMENTATION
// Reconciled against the live QSWAP source (2026-06-22; full-source independent re-verify + F5 legacy guard 2026-06-23). Companion to ../PROPOSAL.md.
// ----------------------------------------------------------------------------
// Adds per-position entry tracking (entryQu/entryToken) and two read-only getters
// so any client can read fee split + impermanent loss / net-vs-hold on-chain.
//
// Verified against source:
//   * record   : struct LiquidityInfo { sint64 liquidity; uint128 feeDebtX64; uint64 accumulatedFee; }
//   * deposits : locals.quTransferAmount / locals.assetTransferAmount (post optimal-ratio + refund)
//   * sqrt     : static sint64 sqrt(sint64& a, sint64& b, uint128& prod, uint128& y, uint128& z) -> floor(sqrt(a*b))
//   * state    : state.get() (read) / state.mut() (write); locals in *_locals; brace-bodied functions
//   * funcs    : registered functions stop at 8 (InvestRewardsInfo) -> new = 9, 10
//
// WHY ON-CHAIN (not logs): the existing AddLiquidityMessage/RemoveLiquidityMessage carry the amounts,
// but contract LOG_INFO messages are NOT returned by the identity-keyed event archive (verified: a
// wallet query returns only transfer logTypes 0/2/3), and RemoveLiquidityMessage has no pool/account.
// So per-position reconstruction off-chain isn't viable without a full-archive indexer. A getter is.


// ---------------------------------------------------------------------------
// 1) STATE — extend LiquidityInfo (the per-(pool,account) record)
// ---------------------------------------------------------------------------
//   struct LiquidityInfo
//   {
//       sint64 liquidity;
//       uint128 feeDebtX64;
//       uint64 accumulatedFee;
//       sint64 entryQu;        // + cumulative QU deposited   (net of removes)
//       sint64 entryToken;     // + cumulative token deposited (net of removes)
//   };
//
// Storage: +16 B/record. mLiquidities capacity = QSWAP_MAX_POOL * QSWAP_MAX_USER_PER_POOL
//   = (8192 * X_MULTIPLIER) * 256 = 2,097,152 * X_MULTIPLIER records, statically allocated.
//   => +16 B * 2,097,152 * X_MULTIPLIER ≈ +32 MiB * X_MULTIPLIER always-on (record ~32 B -> 48 B, +50%).
//   One-field fallback (store entryValueQu only) ≈ +16 MiB * X_MULTIPLIER (loses clean IL decomposition).


// ---------------------------------------------------------------------------
// 2) MAINTENANCE — AddLiquidity: THREE write-sites (a,b SET entry; c ACCRUES only if already tracked — F5)
// ---------------------------------------------------------------------------
// (a) initial mint (totalLiquidity == 0): the SELF MIN_LIQUIDITY lock record keeps entry = 0;
//     the user's first record gets the full deposit.
//
//     locals.tmpLiquidity.liquidity = QSWAP_MIN_LIQUIDITY;
//     locals.tmpLiquidity.entryQu = 0;                              // + (lock record, not a deposit)
//     locals.tmpLiquidity.entryToken = 0;                          // +
//     state.mut().mLiquidities.add(liquidityPov(locals.poolID, SELF, locals.r), locals.tmpLiquidity, 0);
//
//     locals.tmpLiquidity.liquidity = locals.increaseLiquidity - QSWAP_MIN_LIQUIDITY;
//     locals.tmpLiquidity.entryQu = locals.quTransferAmount;        // +
//     locals.tmpLiquidity.entryToken = locals.assetTransferAmount;  // +
//     state.mut().mLiquidities.add(liquidityPov(locals.poolID, qpi.invocator(), locals.r), locals.tmpLiquidity, 0);
//
// (b) subsequent add, NEW record (userLiquidityElementIndex == NULL_INDEX):
//     locals.tmpLiquidity.liquidity = locals.increaseLiquidity;
//     locals.tmpLiquidity.feeDebtX64 = locals.poolBasicState.accFeePerLPX64;
//     locals.tmpLiquidity.entryQu = locals.quTransferAmount;        // +
//     locals.tmpLiquidity.entryToken = locals.assetTransferAmount;  // +
//     state.mut().mLiquidities.add(...);
//
// (c) subsequent add, EXISTING record (replace):
//     locals.tmpLiquidity = state.get().mLiquidities.element(locals.userLiquidityElementIndex);
//     locals.tmpLiquidity.accumulatedFee += locals.pendingFeeX64.high;
//     locals.tmpLiquidity.liquidity += locals.increaseLiquidity;
//     locals.tmpLiquidity.feeDebtX64 = locals.poolBasicState.accFeePerLPX64;
//     // F5 (legacy guard, ZERO extra storage): this path is reached only for a PRE-EXISTING record.
//     // Every record created AFTER the upgrade got entry = deposit > 0 at its add() site, and a partial
//     // remove can never floor entry to 0 while liquidity > 0 -> so (entryQu == 0 && entryToken == 0)
//     // here means a LEGACY pre-upgrade record. Accrue entry only for already-tracked records; a legacy
//     // record stays entry = 0 (untracked) across top-ups, so it never becomes "partially tracked" (which
//     // would report a bogus net-vs-hold). It becomes tracked only after a full exit + fresh re-entry.
//     if (locals.tmpLiquidity.entryQu != 0 || locals.tmpLiquidity.entryToken != 0)
//     {
//         locals.tmpLiquidity.entryQu += locals.quTransferAmount;       // +
//         locals.tmpLiquidity.entryToken += locals.assetTransferAmount; // +
//     }
//     state.mut().mLiquidities.replace(...);

// ---------------------------------------------------------------------------
//    MAINTENANCE — RemoveLiquidity: proportional reduction (capture lpBefore!)
// ---------------------------------------------------------------------------
// Add to RemoveLiquidity_locals: sint64 lpBefore;  uint128 tmpEntry;
//
//     locals.lpBefore = locals.userLiquidity.liquidity;     // + BEFORE the -= below
//     ...
//     locals.userLiquidity.liquidity -= input.burnLiquidity;
//     if (locals.userLiquidity.liquidity == 0)
//     {
//         state.mut().mLiquidities.remove(locals.userLiquidityElementIndex);   // full exit -> entry vanishes (correct)
//     }
//     else
//     {
//         locals.userLiquidity.accumulatedFee += locals.pendingFeeX64.high;
//         locals.userLiquidity.feeDebtX64 = locals.poolBasicState.accFeePerLPX64;
//         // + proportional entry reduction (preserves entry-per-LP = entry price):
//         locals.tmpEntry = div(uint128(locals.userLiquidity.entryQu) * uint128(input.burnLiquidity), uint128(locals.lpBefore));
//         locals.userLiquidity.entryQu -= sint64(locals.tmpEntry.low);
//         locals.tmpEntry = div(uint128(locals.userLiquidity.entryToken) * uint128(input.burnLiquidity), uint128(locals.lpBefore));
//         locals.userLiquidity.entryToken -= sint64(locals.tmpEntry.low);
//         state.mut().mLiquidities.replace(locals.userLiquidityElementIndex, locals.userLiquidity);
//     }
//
// Fees auto-compound into reserves; they are NOT deposits, so entry is untouched by fee accrual.


// ---------------------------------------------------------------------------
// 3) TIER 1 — GetPositionComposition (read-only, NO new state) — function index 9
// ---------------------------------------------------------------------------
// NOTE: positionQuSide/positionTokenSide are the LP's share of the reserves and ALREADY INCLUDE
// earned fees (the LP fee share stays in reserves; there is no separate claim). feeQuSide/feeTokenSide
// are therefore "of which, fees" — a breakdown, NOT additive on top of the position.
	struct GetPositionComposition_input
	{
		id assetIssuer;
		uint64 assetName;
		id account;
	};
	struct GetPositionComposition_output
	{
		sint64 positionQuSide;     // share of reservedQu     (QU; includes fees)
		sint64 positionTokenSide;  // share of reservedAsset  (token units; includes fees)
		uint64 earnedFeesQu;       // total earned fees        (QU)
		sint64 feeQuSide;          // of which, fees, QU side  = earnedFeesQu / 2
		sint64 feeTokenSide;       // of which, fees, token side at current price
	};
	struct GetPositionComposition_locals
	{
		id poolID, liqPov, r;
		sint64 poolSlot, liqElementIndex, halfFee;
		PoolBasicState pbs;
		LiquidityInfo li;
		uint128 pendingFeeX64;
		uint64 earnedFeesQu;
		FindPoolSlotReadOnly_input fsRoIn;
		FindPoolSlotReadOnly_output fsRoOut;
	};

	PUBLIC_FUNCTION_WITH_LOCALS(GetPositionComposition)
	{
		output.positionQuSide = 0;
		output.positionTokenSide = 0;
		output.earnedFeesQu = 0;
		output.feeQuSide = 0;
		output.feeTokenSide = 0;

		locals.poolID = input.assetIssuer;
		locals.poolID.u64._3 = input.assetName;

		locals.fsRoIn.assetIssuer = input.assetIssuer;
		locals.fsRoIn.assetName = input.assetName;
		CALL(FindPoolSlotReadOnly, locals.fsRoIn, locals.fsRoOut);
		locals.poolSlot = locals.fsRoOut.poolSlot;
		if (locals.poolSlot == NULL_INDEX)
		{
			return;
		}
		locals.pbs = state.get().mPoolBasicStates.get(locals.poolSlot);
		if (locals.pbs.totalLiquidity == 0 || locals.pbs.reservedQuAmount == 0)
		{
			return;
		}

		locals.liqPov = liquidityPov(locals.poolID, input.account, locals.r);
		locals.liqElementIndex = state.get().mLiquidities.headIndex(locals.liqPov, 0);
		if (locals.liqElementIndex == NULL_INDEX)
		{
			return;
		}
		locals.li = state.get().mLiquidities.element(locals.liqElementIndex);

		// position = share of each reserve (multiply-before-divide via uint128)
		output.positionQuSide = sint64(div(uint128(locals.li.liquidity) * uint128(locals.pbs.reservedQuAmount), uint128(locals.pbs.totalLiquidity)).low);
		output.positionTokenSide = sint64(div(uint128(locals.li.liquidity) * uint128(locals.pbs.reservedAssetAmount), uint128(locals.pbs.totalLiquidity)).low);

		// earned fees (identical formula to GetLiquidityOf)
		locals.pendingFeeX64 = uint128(locals.li.liquidity) * (locals.pbs.accFeePerLPX64 - locals.li.feeDebtX64);
		locals.earnedFeesQu = locals.li.accumulatedFee + locals.pendingFeeX64.high;
		output.earnedFeesQu = locals.earnedFeesQu;

		locals.halfFee = sint64(div(uint128(locals.earnedFeesQu), uint128(2)).low);
		output.feeQuSide = locals.halfFee;
		output.feeTokenSide = sint64(div(uint128(locals.halfFee) * uint128(locals.pbs.reservedAssetAmount), uint128(locals.pbs.reservedQuAmount)).low);
	}


// ---------------------------------------------------------------------------
// 4) TIER 2 — GetPositionAnalytics (read-only, uses new entry state) — function index 10
// ---------------------------------------------------------------------------
	struct GetPositionAnalytics_input
	{
		id assetIssuer;
		uint64 assetName;
		id account;
	};
	struct GetPositionAnalytics_output
	{
		sint64 entryQu;             // cumulative QU deposited    (cost basis)
		sint64 entryToken;          // cumulative token deposited (cost basis)
		sint64 currentValueQu;      // position value now, both sides, in QU
		sint64 heldValueQu;         // value if the deposit had simply been HELD, at current price
		sint64 netVsHoldQu;         // currentValueQu - heldValueQu  (signed; + ahead / - behind; fees INCLUDED)
		sint64 netVsHoldTokenSide;  // same result, in token units
		sint64 impLossPpm;          // pure IL, parts-per-million (signed, <= 0; e.g. -27000 = -2.70%)
		sint64 impLossQu;           // pure IL as a QU amount (signed, <= 0)
		uint8  entryTracked;        // 1 = entry recorded (held/netVsHold/IL meaningful); 0 = legacy pre-upgrade position (those fields left 0)
	};
	struct GetPositionAnalytics_locals
	{
		id poolID, liqPov, r;
		sint64 poolSlot, liqElementIndex, positionQuSide, magnitude;
		PoolBasicState pbs;
		LiquidityInfo li;
		sint64 rPpmS, oneM, sqrtR;
		uint128 rNum2, rNum, rDen, rPpm, ilNum, prodTmp, yTmp, zTmp;
		sint64 ilPpm;
		FindPoolSlotReadOnly_input fsRoIn;
		FindPoolSlotReadOnly_output fsRoOut;
	};

	PUBLIC_FUNCTION_WITH_LOCALS(GetPositionAnalytics)
	{
		output.entryQu = 0;
		output.entryToken = 0;
		output.currentValueQu = 0;
		output.heldValueQu = 0;
		output.netVsHoldQu = 0;
		output.netVsHoldTokenSide = 0;
		output.impLossPpm = 0;
		output.impLossQu = 0;
		output.entryTracked = 0;

		locals.poolID = input.assetIssuer;
		locals.poolID.u64._3 = input.assetName;

		locals.fsRoIn.assetIssuer = input.assetIssuer;
		locals.fsRoIn.assetName = input.assetName;
		CALL(FindPoolSlotReadOnly, locals.fsRoIn, locals.fsRoOut);
		locals.poolSlot = locals.fsRoOut.poolSlot;
		if (locals.poolSlot == NULL_INDEX)
		{
			return;
		}
		locals.pbs = state.get().mPoolBasicStates.get(locals.poolSlot);
		if (locals.pbs.totalLiquidity == 0 || locals.pbs.reservedAssetAmount == 0 || locals.pbs.reservedQuAmount == 0)
		{
			return;
		}

		locals.liqPov = liquidityPov(locals.poolID, input.account, locals.r);
		locals.liqElementIndex = state.get().mLiquidities.headIndex(locals.liqPov, 0);
		if (locals.liqElementIndex == NULL_INDEX)
		{
			return;
		}
		locals.li = state.get().mLiquidities.element(locals.liqElementIndex);

		output.entryQu = locals.li.entryQu;
		output.entryToken = locals.li.entryToken;

		// current value (both sides) = 2 * QU side  [always meaningful]
		locals.positionQuSide = sint64(div(uint128(locals.li.liquidity) * uint128(locals.pbs.reservedQuAmount), uint128(locals.pbs.totalLiquidity)).low);
		output.currentValueQu = locals.positionQuSide * 2;

		// F4: net-vs-hold + IL are only meaningful once entry is tracked. A legacy position (added before the
		// upgrade) has entryQu/entryToken == 0 -> heldValueQu would be 0 and netVsHoldQu would equal the whole
		// position value, i.e. a bogus "100% ahead of holding". Flag it untracked and leave held/netVsHold/IL
		// at 0. The F5 maintenance guard keeps a legacy record at entry == 0 even across top-ups, so this
		// check stays reliable: a legacy position reads untracked until a full exit + fresh re-entry.
		output.entryTracked = (output.entryQu > 0 && output.entryToken > 0) ? 1 : 0;
		if (!output.entryTracked)
		{
			return;
		}

		// held value = entryQu + entryToken * price ; price = reservedQu / reservedAsset
		output.heldValueQu = output.entryQu + sint64(div(uint128(output.entryToken) * uint128(locals.pbs.reservedQuAmount), uint128(locals.pbs.reservedAssetAmount)).low);

		// net vs holding (fees included), in QU and mirrored in token units (sign-safe)
		output.netVsHoldQu = output.currentValueQu - output.heldValueQu;
		locals.magnitude = (output.netVsHoldQu < 0) ? -output.netVsHoldQu : output.netVsHoldQu;
		locals.magnitude = sint64(div(uint128(locals.magnitude) * uint128(locals.pbs.reservedAssetAmount), uint128(locals.pbs.reservedQuAmount)).low);
		output.netVsHoldTokenSide = (output.netVsHoldQu < 0) ? -locals.magnitude : locals.magnitude;

		// ---- pure impermanent loss (ppm), fixed-point ----
		// r = priceNow / priceEntry ; priceEntry = entryQu / entryToken
		//   r_ppm = reservedQu * entryToken * 1e6 / (reservedAsset * entryQu)
		//   IL(r) = 2*sqrt(r)/(1+r) - 1   (<= 0)
		// sqrt(r)*1e6 = floor(sqrt(r_ppm * 1e6)) = sqrt(r_ppm, 1e6) via the contract's sqrt(a,b)=floor(sqrt(a*b)).
		// F3: scale-first (x1e6 BEFORE the divide) preserves precision. reservedQu*entryToken alone is <= ~1e33
		// (always fits uint128); the extra x1e6 can wrap uint128 (max 3.4e38) only for a max-supply token in a
		// multi-trillion-QU pool. Detect the wrap (div back != original) and skip IL (leave 0) instead of
		// emitting a garbage number. NOTE: do NOT "fix" this by dividing before scaling — that underflows to 0
		// for a cheap-token / QU-heavy position (more reachable than the overflow).
		locals.rNum2 = uint128(locals.pbs.reservedQuAmount) * uint128(output.entryToken);
		locals.rNum = locals.rNum2 * uint128(1000000);
		if (div(locals.rNum, uint128(1000000)) != locals.rNum2)      // x1e6 overflowed uint128 -> skip IL
		{
			return;
		}
		locals.rDen = uint128(locals.pbs.reservedAssetAmount) * uint128(output.entryQu);
		locals.rPpm = div(locals.rNum, locals.rDen);                 // r * 1e6
		if (locals.rPpm.high != 0)                                   // r beyond ~1.8e13x -> low-word truncation; skip IL
		{
			return;
		}

		locals.rPpmS = sint64(locals.rPpm.low);
		locals.oneM = 1000000;
		locals.sqrtR = sqrt(locals.rPpmS, locals.oneM, locals.prodTmp, locals.yTmp, locals.zTmp);   // = floor(sqrt(r) * 1e6)

		// IL_ppm = 2*sqrtR*1e6 / (1e6 + r_ppm) - 1e6
		locals.ilNum = uint128(2) * uint128(locals.sqrtR) * uint128(1000000);
		locals.ilPpm = sint64(div(locals.ilNum, uint128(1000000) + locals.rPpm).low) - 1000000;   // <= 0
		output.impLossPpm = locals.ilPpm;

		// impLossQu = heldValueQu * ilPpm / 1e6   (heldValueQu >= 0, ilPpm <= 0 -> result <= 0)
		locals.magnitude = (locals.ilPpm < 0) ? -locals.ilPpm : locals.ilPpm;
		locals.magnitude = sint64(div(uint128(output.heldValueQu) * uint128(locals.magnitude), uint128(1000000)).low);
		output.impLossQu = (locals.ilPpm < 0) ? -locals.magnitude : locals.magnitude;
	}


// ---------------------------------------------------------------------------
// 5) REGISTER — add to REGISTER_USER_FUNCTIONS_AND_PROCEDURES() (functions end at 8)
// ---------------------------------------------------------------------------
//     REGISTER_USER_FUNCTION(GetPositionComposition, 9);
//     REGISTER_USER_FUNCTION(GetPositionAnalytics,  10);
//
// Both are read-only PUBLIC_FUNCTIONs (no fee, no state change). The ONLY state writes in this whole
// proposal are the entry set/+=/-= lines in the existing AddLiquidity (3 sites) and RemoveLiquidity.
//
// Minimal-change summary for reviewers:
//   * +2 sint64 per LiquidityInfo record (entryQu, entryToken)  ->  ≈ +32 MiB * X_MULTIPLIER state
//     (grows the record SIZE only; mLiquidities capacity = 2^21 stays a power of two, as Collection<> requires)
//   * AddLiquidity: set/credit entry at 3 write-sites; RemoveLiquidity: capture lpBefore + proportional reduce
//   * F5 legacy guard: existing-record (replace) path accrues entry only when entry != 0, so legacy
//     pre-upgrade positions never become partially tracked — zero extra storage
//   * 2 new read-only getters (indices 9, 10); Tier 1 needs no new state
//   * Tier 2 IL is uint128 overflow-guarded (detects the wrap and skips, never emits a wrapped number) and
//     sets entryTracked = 0 for legacy pre-upgrade positions (held/netVsHold/IL left 0, currentValue still valid)
//   * Option A (in-contract IL) uses the existing sqrt(a,b) helper; Option B = expose only entryQu/entryToken
//     (drop the IL block) and let clients finish IL — storage ask is identical either way.
