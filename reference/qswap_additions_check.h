using namespace QPI;

// Minimal harness to run the Qubic Contract Verification Tool against ONLY the additions
// proposed for QSWAP: the two new read-only getters (function indices 9 and 10), the two
// extra LiquidityInfo fields, and the entry-accounting statements added to AddLiquidity /
// RemoveLiquidity. The bodies are verbatim from src/contracts/Qswap.h; only the surrounding
// 2500-line contract is trimmed so the parser returns quickly.

struct QSWAPVERIFY : public ContractBase
{
public:
    struct PoolBasicState
    {
        sint64 reservedQuAmount;
        sint64 reservedAssetAmount;
        sint64 totalLiquidity;
        uint128 accFeePerLPX64;
    };

    // the per-(pool,account) record, with the two ADDED fields
    struct LiquidityInfo
    {
        sint64 liquidity;
        uint128 feeDebtX64;
        uint64 accumulatedFee;
        sint64 entryQu;
        sint64 entryToken;
    };

    struct FindPoolSlotReadOnly_input { id assetIssuer; uint64 assetName; };
    struct FindPoolSlotReadOnly_output { sint64 poolSlot; };

    // ---------------- Tier 1: GetPositionComposition (index 9) ----------------
    struct GetPositionComposition_input { id assetIssuer; uint64 assetName; id account; };
    struct GetPositionComposition_output
    {
        sint64 positionQuSide;
        sint64 positionTokenSide;
        uint64 earnedFeesQu;
        sint64 feeQuSide;
        sint64 feeTokenSide;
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

        output.positionQuSide = sint64(div(uint128(locals.li.liquidity) * uint128(locals.pbs.reservedQuAmount), uint128(locals.pbs.totalLiquidity)).low);
        output.positionTokenSide = sint64(div(uint128(locals.li.liquidity) * uint128(locals.pbs.reservedAssetAmount), uint128(locals.pbs.totalLiquidity)).low);

        locals.pendingFeeX64 = uint128(locals.li.liquidity) * (locals.pbs.accFeePerLPX64 - locals.li.feeDebtX64);
        locals.earnedFeesQu = locals.li.accumulatedFee + locals.pendingFeeX64.high;
        output.earnedFeesQu = locals.earnedFeesQu;

        locals.halfFee = sint64(div(uint128(locals.earnedFeesQu), uint128(2)).low);
        output.feeQuSide = locals.halfFee;
        output.feeTokenSide = sint64(div(uint128(locals.halfFee) * uint128(locals.pbs.reservedAssetAmount), uint128(locals.pbs.reservedQuAmount)).low);
    }

    // ---------------- Tier 2: GetPositionAnalytics (index 10) ----------------
    struct GetPositionAnalytics_input { id assetIssuer; uint64 assetName; id account; };
    struct GetPositionAnalytics_output
    {
        sint64 entryQu;
        sint64 entryToken;
        sint64 currentValueQu;
        sint64 heldValueQu;
        sint64 netVsHoldQu;
        sint64 netVsHoldTokenSide;
        sint64 impLossPpm;
        sint64 impLossQu;
        uint8  entryTracked;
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

        locals.positionQuSide = sint64(div(uint128(locals.li.liquidity) * uint128(locals.pbs.reservedQuAmount), uint128(locals.pbs.totalLiquidity)).low);
        output.currentValueQu = locals.positionQuSide * 2;

        output.entryTracked = (output.entryQu > 0 && output.entryToken > 0) ? 1 : 0;
        if (!output.entryTracked)
        {
            return;
        }

        output.heldValueQu = output.entryQu + sint64(div(uint128(output.entryToken) * uint128(locals.pbs.reservedQuAmount), uint128(locals.pbs.reservedAssetAmount)).low);

        output.netVsHoldQu = output.currentValueQu - output.heldValueQu;
        locals.magnitude = (output.netVsHoldQu < 0) ? -output.netVsHoldQu : output.netVsHoldQu;
        locals.magnitude = sint64(div(uint128(locals.magnitude) * uint128(locals.pbs.reservedAssetAmount), uint128(locals.pbs.reservedQuAmount)).low);
        output.netVsHoldTokenSide = (output.netVsHoldQu < 0) ? -locals.magnitude : locals.magnitude;

        locals.rNum2 = uint128(locals.pbs.reservedQuAmount) * uint128(output.entryToken);
        locals.rNum = locals.rNum2 * uint128(1000000);
        if (div(locals.rNum, uint128(1000000)) != locals.rNum2)
        {
            return;
        }
        locals.rDen = uint128(locals.pbs.reservedAssetAmount) * uint128(output.entryQu);
        locals.rPpm = div(locals.rNum, locals.rDen);
        if (locals.rPpm.high != 0)
        {
            return;
        }

        locals.rPpmS = sint64(locals.rPpm.low);
        locals.oneM = 1000000;
        locals.sqrtR = sqrt(locals.rPpmS, locals.oneM, locals.prodTmp, locals.yTmp, locals.zTmp);

        locals.ilNum = uint128(2) * uint128(locals.sqrtR) * uint128(1000000);
        locals.ilPpm = sint64(div(locals.ilNum, uint128(1000000) + locals.rPpm).low) - 1000000;
        output.impLossPpm = locals.ilPpm;

        locals.magnitude = (locals.ilPpm < 0) ? -locals.ilPpm : locals.ilPpm;
        locals.magnitude = sint64(div(uint128(output.heldValueQu) * uint128(locals.magnitude), uint128(1000000)).low);
        output.impLossQu = (locals.ilPpm < 0) ? -locals.magnitude : locals.magnitude;
    }

    // ------ entry-accounting statements added to AddLiquidity / RemoveLiquidity ------
    struct EntryMaintenanceDemo_input { sint64 quTransferAmount; sint64 assetTransferAmount; sint64 burnLiquidity; sint64 lpBefore; };
    struct EntryMaintenanceDemo_output { sint64 dummy; };
    struct EntryMaintenanceDemo_locals { LiquidityInfo tmpLiquidity; LiquidityInfo userLiquidity; uint128 tmpEntry; };

    PUBLIC_PROCEDURE_WITH_LOCALS(EntryMaintenanceDemo)
    {
        // add-path: set entry, then the F5 legacy guard (accrue only if already tracked)
        locals.tmpLiquidity.entryQu = input.quTransferAmount;
        locals.tmpLiquidity.entryToken = input.assetTransferAmount;
        if (locals.tmpLiquidity.entryQu != 0 || locals.tmpLiquidity.entryToken != 0)
        {
            locals.tmpLiquidity.entryQu += input.quTransferAmount;
            locals.tmpLiquidity.entryToken += input.assetTransferAmount;
        }
        // remove-path: proportional reduction
        locals.tmpEntry = div(uint128(locals.userLiquidity.entryQu) * uint128(input.burnLiquidity), uint128(input.lpBefore));
        locals.userLiquidity.entryQu -= sint64(locals.tmpEntry.low);
        locals.tmpEntry = div(uint128(locals.userLiquidity.entryToken) * uint128(input.burnLiquidity), uint128(input.lpBefore));
        locals.userLiquidity.entryToken -= sint64(locals.tmpEntry.low);
    }

    REGISTER_USER_FUNCTIONS_AND_PROCEDURES()
    {
        REGISTER_USER_FUNCTION(GetPositionComposition, 9);
        REGISTER_USER_FUNCTION(GetPositionAnalytics, 10);
        REGISTER_USER_PROCEDURE(EntryMaintenanceDemo, 1);
    }
};
