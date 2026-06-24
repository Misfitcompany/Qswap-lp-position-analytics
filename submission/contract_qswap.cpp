#define NO_UEFI

#include "contract_testing.h"

//#define PRINT_DETAILS 0

static constexpr uint64 QSWAP_ISSUE_ASSET_FEE = 1000000000ull;
static constexpr uint64 QSWAP_TRANSFER_ASSET_FEE = 10000000ull;
static constexpr uint64 QSWAP_CREATE_POOL_FEE = 1000000000ull;

static const id QSWAP_CONTRACT_ID(QSWAP_CONTRACT_INDEX, 0, 0, 0);

//constexpr uint32 SWAP_FEE_IDX = 1;
constexpr uint32 GET_POOL_BASIC_STATE_IDX = 2;
constexpr uint32 GET_LIQUIDITY_OF_IDX = 3;
constexpr uint32 QUOTE_EXACT_QU_INPUT_IDX = 4;
constexpr uint32 QUOTE_EXACT_QU_OUTPUT_IDX = 5;
constexpr uint32 QUOTE_EXACT_ASSET_INPUT_IDX = 6;
constexpr uint32 QUOTE_EXACT_ASSET_OUTPUT_IDX = 7;
constexpr uint32 INVEST_REWARDS_INFO_IDX = 8;
constexpr uint32 GET_POSITION_COMPOSITION_IDX = 9;
constexpr uint32 GET_POSITION_ANALYTICS_IDX = 10;
//
constexpr uint32 ISSUE_ASSET_IDX = 1;
constexpr uint32 TRANSFER_SHARE_OWNERSHIP_AND_POSSESSION_IDX = 2;
constexpr uint32 CREATE_POOL_IDX = 3;
constexpr uint32 ADD_LIQUIDITY_IDX = 4;
constexpr uint32 REMOVE_LIQUIDITY_IDX = 5;
constexpr uint32 SWAP_EXACT_QU_FOR_ASSET_IDX = 6;
constexpr uint32 SWAP_QU_FOR_EXACT_ASSET_IDX = 7;
constexpr uint32 SWAP_EXACT_ASSET_FOR_QU_IDX = 8;
constexpr uint32 SWAP_ASSET_FOR_EXACT_QU_IDX = 9;
constexpr uint32 SET_INVEST_REWARDS_INFO_IDX = 10;
constexpr uint32 TRANSFER_SHARE_MANAGEMENT_RIGHTS_IDX = 11;


class QswapChecker : public QSWAP, public QSWAP::StateData
{
// public:
// 	void checkCollectionConsistency() {
// 	}
};


class ContractTestingQswap : protected ContractTesting
{
public:
    ContractTestingQswap()
    {
        initEmptySpectrum();
        initEmptyUniverse();
        INIT_CONTRACT(QSWAP);
        callSystemProcedure(QSWAP_CONTRACT_INDEX, INITIALIZE);
        INIT_CONTRACT(QX);
        callSystemProcedure(QX_CONTRACT_INDEX, INITIALIZE);
    }

	QswapChecker* getState()
	{
		return (QswapChecker*)contractStates[QSWAP_CONTRACT_INDEX];
	}

    void beginEpoch(bool expectSuccess = true)
    {
        callSystemProcedure(QSWAP_CONTRACT_INDEX, BEGIN_EPOCH, expectSuccess);
    }

	bool loadState(const CHAR16* filename)
	{
		return load(filename, sizeof(QSWAP), contractStates[QSWAP_CONTRACT_INDEX]) == sizeof(QSWAP);
	}

	QSWAP::InvestRewardsInfo_output investRewardsInfo()
	{
		QSWAP::InvestRewardsInfo_input input{};
		QSWAP::InvestRewardsInfo_output output;
		callFunction(QSWAP_CONTRACT_INDEX, INVEST_REWARDS_INFO_IDX, input, output);
		return output;
	}

	bool setInvestRewardsInfo(const id& issuer, QSWAP::SetInvestRewardsInfo_input input)
	{
		QSWAP::SetInvestRewardsInfo_output output;
		invokeUserProcedure(QSWAP_CONTRACT_INDEX, SET_INVEST_REWARDS_INFO_IDX, input, output, issuer, 0);
		return output.success;
	}

	sint64 issueAsset(const id& issuer, QSWAP::IssueAsset_input input)
    {
		QSWAP::IssueAsset_output output;
		invokeUserProcedure(QSWAP_CONTRACT_INDEX, ISSUE_ASSET_IDX, input, output, issuer, QSWAP_ISSUE_ASSET_FEE);
		return output.issuedNumberOfShares;
	}

    sint64 transferAsset(const id& issuer, QSWAP::TransferShareOwnershipAndPossession_input input)
    {
        QSWAP::TransferShareOwnershipAndPossession_output output;
		invokeUserProcedure(QSWAP_CONTRACT_INDEX, TRANSFER_SHARE_OWNERSHIP_AND_POSSESSION_IDX, input, output, issuer, QSWAP_TRANSFER_ASSET_FEE);
        return output.transferredAmount;
    }

	bool createPool(const id& issuer, uint64 assetName)
    {
		QSWAP::CreatePool_input input{issuer, assetName};
		QSWAP::CreatePool_output output;
		invokeUserProcedure(QSWAP_CONTRACT_INDEX, CREATE_POOL_IDX, input, output, issuer, QSWAP_CREATE_POOL_FEE);
		return output.success;
	}

	QSWAP::GetPoolBasicState_output getPoolBasicState(const id& issuer, uint64 assetName)
    {
		QSWAP::GetPoolBasicState_input input{issuer, assetName};
		QSWAP::GetPoolBasicState_output output;

		callFunction(QSWAP_CONTRACT_INDEX, GET_POOL_BASIC_STATE_IDX, input, output);
		return output;
	}

	QSWAP::AddLiquidity_output addLiquidity(const id& issuer, QSWAP::AddLiquidity_input input, uint64 inputValue)
    {
		QSWAP::AddLiquidity_output output;
		invokeUserProcedure(
			QSWAP_CONTRACT_INDEX,
			ADD_LIQUIDITY_IDX,
			input,
			output,
			issuer,
			inputValue
		);
		return output;
	}

	QSWAP::RemoveLiquidity_output removeLiquidity(const id& issuer, QSWAP::RemoveLiquidity_input input, uint64 inputValue)
    {
		QSWAP::RemoveLiquidity_output output;
		invokeUserProcedure(
			QSWAP_CONTRACT_INDEX,
			REMOVE_LIQUIDITY_IDX,
			input,
			output,
			issuer,
			inputValue
		);
		return output;
	}

	QSWAP::GetLiquidityOf_output getLiquidityOf(QSWAP::GetLiquidityOf_input input)
    {
		QSWAP::GetLiquidityOf_output output;
		callFunction(QSWAP_CONTRACT_INDEX, GET_LIQUIDITY_OF_IDX, input, output);
		return output;
	}

	QSWAP::SwapExactQuForAsset_output swapExactQuForAsset( const id& issuer, QSWAP::SwapExactQuForAsset_input input, uint64 inputValue)
    {
		QSWAP::SwapExactQuForAsset_output output;
		invokeUserProcedure(
			QSWAP_CONTRACT_INDEX,
			SWAP_EXACT_QU_FOR_ASSET_IDX,
			input,
			output,
			issuer,
			inputValue
		);

		return output;
	}

	QSWAP::SwapQuForExactAsset_output swapQuForExactAsset( const id& issuer, QSWAP::SwapQuForExactAsset_input input, uint64 inputValue)
    {
		QSWAP::SwapQuForExactAsset_output output;
		invokeUserProcedure(
			QSWAP_CONTRACT_INDEX,
			SWAP_QU_FOR_EXACT_ASSET_IDX,
			input,
			output,
			issuer,
			inputValue
		);

		return output;
	}

	QSWAP::SwapExactAssetForQu_output swapExactAssetForQu(const id& issuer, QSWAP::SwapExactAssetForQu_input input, uint64 inputValue) 
    {
		QSWAP::SwapExactAssetForQu_output output;
		invokeUserProcedure(
			QSWAP_CONTRACT_INDEX,
			SWAP_EXACT_ASSET_FOR_QU_IDX,
			input,
			output,
			issuer,
			inputValue
		);

		return output;
	}

	QSWAP::SwapAssetForExactQu_output swapAssetForExactQu(const id& issuer, QSWAP::SwapAssetForExactQu_input input, uint64 inputValue) 
    {
		QSWAP::SwapAssetForExactQu_output output;
		invokeUserProcedure(
			QSWAP_CONTRACT_INDEX,
			SWAP_ASSET_FOR_EXACT_QU_IDX,
			input,
			output,
			issuer,
			inputValue
		);

		return output;
	}

    QSWAP::TransferShareManagementRights_output transferShareManagementRights(const id& invocator, QSWAP::TransferShareManagementRights_input input, uint64 inputValue)
    {
        QSWAP::TransferShareManagementRights_output output;
        invokeUserProcedure(QSWAP_CONTRACT_INDEX, TRANSFER_SHARE_MANAGEMENT_RIGHTS_IDX, input, output, invocator, inputValue);
        return output;
    }

    QSWAP::QuoteExactQuInput_output quoteExactQuInput(QSWAP::QuoteExactQuInput_input input) 
    {
		QSWAP::QuoteExactQuInput_output output;
		callFunction(QSWAP_CONTRACT_INDEX, QUOTE_EXACT_QU_INPUT_IDX, input, output);
		return output;
    }

    QSWAP::QuoteExactQuOutput_output quoteExactQuOutput(QSWAP::QuoteExactQuOutput_input input) 
    {
		QSWAP::QuoteExactQuOutput_output output;
		callFunction(QSWAP_CONTRACT_INDEX, QUOTE_EXACT_QU_OUTPUT_IDX, input, output);
		return output;
    }

    QSWAP::QuoteExactAssetInput_output quoteExactAssetInput(QSWAP::QuoteExactAssetInput_input input)
    {
		QSWAP::QuoteExactAssetInput_output output;
		callFunction(QSWAP_CONTRACT_INDEX, QUOTE_EXACT_ASSET_INPUT_IDX, input, output);
		return output;
    }

    QSWAP::QuoteExactAssetOutput_output quoteExactAssetOutput(QSWAP::QuoteExactAssetOutput_input input)
    {
		QSWAP::QuoteExactAssetOutput_output output;
		callFunction(QSWAP_CONTRACT_INDEX, QUOTE_EXACT_ASSET_OUTPUT_IDX, input, output);
		return output;
    }

    QSWAP::GetPositionComposition_output getPositionComposition(const id& issuer, uint64 assetName, const id& account)
    {
		QSWAP::GetPositionComposition_input input{issuer, assetName, account};
		QSWAP::GetPositionComposition_output output;
		callFunction(QSWAP_CONTRACT_INDEX, GET_POSITION_COMPOSITION_IDX, input, output);
		return output;
    }

    QSWAP::GetPositionAnalytics_output getPositionAnalytics(const id& issuer, uint64 assetName, const id& account)
    {
		QSWAP::GetPositionAnalytics_input input{issuer, assetName, account};
		QSWAP::GetPositionAnalytics_output output;
		callFunction(QSWAP_CONTRACT_INDEX, GET_POSITION_ANALYTICS_IDX, input, output);
		return output;
    }
};

TEST(ContractSwap, InvestRewardsInfoTest)
{
	ContractTestingQswap qswap;

	{
		QSWAP::InvestRewardsInfo_output info = qswap.investRewardsInfo();

		auto expectIdentity = (const unsigned char*)"VJGRUFWJCUSNHCQJRWRRYXAUEJFCVHYPXWKTDLYKUACPVVYBGOLVCJSF";
		m256i expectPubkey;
		getPublicKeyFromIdentity(expectIdentity, expectPubkey.m256i_u8);
		EXPECT_EQ(info.investRewardsId, expectPubkey);
		EXPECT_EQ(info.investRewardsFee, 3);
	}

	{
		id newInvestRewardsId(6,6,6,6);
		QSWAP::SetInvestRewardsInfo_input input = {newInvestRewardsId};

		id invalidIssuer(1,2,3,4);

		increaseEnergy(invalidIssuer, 100);
		bool res1 = qswap.setInvestRewardsInfo(invalidIssuer, input);
		// printf("res1: %d\n", res1);
		EXPECT_FALSE(res1);

		auto investRewardsIdentity = (const unsigned char*)"VJGRUFWJCUSNHCQJRWRRYXAUEJFCVHYPXWKTDLYKUACPVVYBGOLVCJSF";
		m256i investRewardsPubkey;
		getPublicKeyFromIdentity(investRewardsIdentity, investRewardsPubkey.m256i_u8);

		increaseEnergy(investRewardsPubkey, 100);
		bool res2 = qswap.setInvestRewardsInfo(investRewardsPubkey, input);
		// printf("res2: %d\n", res2);
		EXPECT_TRUE(res2);

		QSWAP::InvestRewardsInfo_output info = qswap.investRewardsInfo();
		EXPECT_EQ(info.investRewardsId, newInvestRewardsId);
		// printf("%d\n", info.investRewardsId == newInvestRewardsId);
	}
}

TEST(ContractSwap, QuoteTest)
{
    ContractTestingQswap qswap;

    id issuer(1, 2, 3, 4);
    uint64 assetName = assetNameFromString("QSWAP0");
    sint64 numberOfShares = 10000 * 1000;

    // issue an asset and create a pool, and init liquidity
    {
        increaseEnergy(issuer, QSWAP_ISSUE_ASSET_FEE);
        QSWAP::IssueAsset_input input = { assetName, numberOfShares, 0, 0 };
        EXPECT_EQ(qswap.issueAsset(issuer, input), numberOfShares);
        EXPECT_EQ(numberOfPossessedShares(assetName, issuer, issuer, issuer, QSWAP_CONTRACT_INDEX, QSWAP_CONTRACT_INDEX), numberOfShares);

        increaseEnergy(issuer, QSWAP_CREATE_POOL_FEE);
        EXPECT_TRUE(qswap.createPool(issuer, assetName));

        sint64 inputValue = 30*1000 + QSWAP_ADDITIONAL_FEE;
        increaseEnergy(issuer, inputValue);
        QSWAP::AddLiquidity_input alInput = { issuer, assetName, 30*1000, 0, 0 };
        QSWAP::AddLiquidity_output output = qswap.addLiquidity(issuer, alInput, inputValue);

        QSWAP::QuoteExactQuInput_input qi_input = {issuer, assetName, 1000};
        QSWAP::QuoteExactQuInput_output qi_output = qswap.quoteExactQuInput(qi_input);
        // printf("quote exact qu input: %lld\n", qi_output.assetAmountOut);
        EXPECT_EQ(qi_output.assetAmountOut, 964);

        QSWAP::QuoteExactQuOutput_input qo_input = {issuer, assetName, 1000};
        QSWAP::QuoteExactQuOutput_output qo_output = qswap.quoteExactQuOutput(qo_input);
        // printf("quote exact qu output: %lld\n", qo_output.assetAmountIn);
        EXPECT_EQ(qo_output.assetAmountIn, 1038);

        QSWAP::QuoteExactAssetInput_input ai_input = {issuer, assetName, 1000};
        QSWAP::QuoteExactAssetInput_output ai_output = qswap.quoteExactAssetInput(ai_input);
        // printf("quote exact asset input: %lld\n", ai_output.quAmountOut);
        EXPECT_EQ(ai_output.quAmountOut, 964);

        QSWAP::QuoteExactAssetOutput_input ao_input = {issuer, assetName, 1000};
        QSWAP::QuoteExactAssetOutput_output ao_output = qswap.quoteExactAssetOutput(ao_input);
        // printf("quote exact asset output: %lld\n", ao_output.quAmountIn);
        EXPECT_EQ(ao_output.quAmountIn, 1038);
    }
}

/*
0. normally issue asset
1. not enough qu for asset issue fee
2. issue duplicate asset
3. issue asset with invalid input params, such as numberOfShares: 0
*/
TEST(ContractSwap, IssueAssetAndTransferShareManagementRights)
{
    ContractTestingQswap qswap;
    qswap.beginEpoch();
    system.epoch = 200;

    id issuer(1, 2, 3, 4);

    // 0. normally issue asset and transfer
    {
        increaseEnergy(issuer, QSWAP_ISSUE_ASSET_FEE);
        uint64 assetName = assetNameFromString("QSWAP0");
        sint64 numberOfShares = 1000000;
        QSWAP::IssueAsset_input input = { assetName, numberOfShares, 0, 0 };
        EXPECT_EQ(getBalance(QSWAP_CONTRACT_ID), 0);
        EXPECT_EQ(qswap.issueAsset(issuer, input), numberOfShares);
        EXPECT_EQ(numberOfPossessedShares(assetName, issuer, issuer, issuer, QSWAP_CONTRACT_INDEX, QSWAP_CONTRACT_INDEX), numberOfShares);
        EXPECT_EQ(getBalance(QSWAP_CONTRACT_ID), QSWAP_ISSUE_ASSET_FEE);

        increaseEnergy(issuer, QSWAP_ISSUE_ASSET_FEE);
        sint64 transferAmount = 1000;
        id newId(2,3,4,5);
        EXPECT_EQ(numberOfPossessedShares(assetName, issuer, newId, newId, QSWAP_CONTRACT_INDEX, QSWAP_CONTRACT_INDEX), 0);
        QSWAP::TransferShareOwnershipAndPossession_input ts_input = {issuer, assetName, newId, transferAmount};
		// printf("ts amount: %lld\n", transferAmount);
        EXPECT_EQ(qswap.transferAsset(issuer, ts_input), transferAmount);
        EXPECT_EQ(numberOfPossessedShares(assetName, issuer, newId, newId, QSWAP_CONTRACT_INDEX, QSWAP_CONTRACT_INDEX), transferAmount);
        // printf("%lld\n", getBalance(QSWAP_CONTRACT_ID));
        increaseEnergy(issuer, 100);
        uint64 qswapIdBalance = getBalance(QSWAP_CONTRACT_ID);
        uint64 issuerBalance = getBalance(issuer);
        QSWAP::TransferShareManagementRights_input tsr_input = {Asset{issuer, assetName}, transferAmount, QX_CONTRACT_INDEX};
        EXPECT_EQ(qswap.transferShareManagementRights(issuer, tsr_input, 100).transferredNumberOfShares, transferAmount);
        EXPECT_EQ(getBalance(id(QX_CONTRACT_INDEX, 0, 0, 0)), 100);
        EXPECT_EQ(getBalance(QSWAP_CONTRACT_ID), qswapIdBalance);
        EXPECT_EQ(getBalance(issuer), issuerBalance - 100);
        EXPECT_EQ(numberOfPossessedShares(assetName, issuer, issuer, issuer, QX_CONTRACT_INDEX, QX_CONTRACT_INDEX), transferAmount);
    }

    // 1. not enough energy for asset issue fee
    {
        decreaseEnergy(spectrumIndex(issuer), getBalance(issuer));
        uint64 assetName = assetNameFromString("QSWAP1");
        sint64 numberOfShares = 1000000;
        QSWAP::IssueAsset_input input = { assetName, numberOfShares, 0, 0 };
        EXPECT_EQ(qswap.issueAsset(issuer, input), 0);
    }

    // 2. issue duplicate asset, related to test.0
    {
        increaseEnergy(issuer, QSWAP_ISSUE_ASSET_FEE);
        uint64 assetName = assetNameFromString("QSWAP0");
        sint64 numberOfShares = 1000000;
        QSWAP::IssueAsset_input input = { assetName, numberOfShares, 0, 0 };
        EXPECT_EQ(qswap.issueAsset(issuer, input), 0);
    }

    // 3. issue asset with invalid input params, such as numberOfShares: 0
    {
        increaseEnergy(issuer, QSWAP_ISSUE_ASSET_FEE);
        uint64 assetName = assetNameFromString("QSWAP1");
        sint64 numberOfShares = 0;
        QSWAP::IssueAsset_input input = {assetName, numberOfShares, 0, 0 };
        EXPECT_EQ(qswap.issueAsset(issuer, input), 0);
    }
}

TEST(ContractSwap, SwapExactQuForAsset)
{
	ContractTestingQswap qswap;

    id issuer(1, 2, 3, 4);
    uint64 assetName = assetNameFromString("QSWAP0");
    sint64 numberOfShares = 10000 * 1000;

	// issue an asset and create a pool, and init liquidity
	{
		increaseEnergy(issuer, QSWAP_ISSUE_ASSET_FEE);
		QSWAP::IssueAsset_input input = { assetName, numberOfShares, 0, 0 };
		EXPECT_EQ(qswap.issueAsset(issuer, input), numberOfShares);
		EXPECT_EQ(numberOfPossessedShares(assetName, issuer, issuer, issuer, QSWAP_CONTRACT_INDEX, QSWAP_CONTRACT_INDEX), numberOfShares);

		increaseEnergy(issuer, QSWAP_CREATE_POOL_FEE);
		EXPECT_TRUE(qswap.createPool(issuer, assetName));

        sint64 inputValue = 200*1000 + QSWAP_ADDITIONAL_FEE;
        increaseEnergy(issuer, inputValue);
        QSWAP::AddLiquidity_input alInput = { issuer, assetName, 100*1000, 0, 0 };
        QSWAP::AddLiquidity_output output = qswap.addLiquidity(issuer, alInput, inputValue);
        // printf("increase liquidity: %lld, %lld, %lld\n", output.userIncreaseLiquidity, output.assetAmount, output.quAmount);
    }

    {
        // swap in 100*1000 qu, get about 1000*50 asset
        id user(2,3,4,5);
        sint64 inputValue = 200*1000 + QSWAP_ADDITIONAL_FEE;
        increaseEnergy(user, inputValue);

        QSWAP::QuoteExactQuInput_input qi_input = {issuer, assetName, inputValue - QSWAP_ADDITIONAL_FEE};
        QSWAP::QuoteExactQuInput_output qi_output = qswap.quoteExactQuInput(qi_input);
        // printf("quote_exact_qu_input, asset out: %lld\n", qi_output.assetAmountOut);

        QSWAP::SwapExactQuForAsset_input input = {issuer, assetName, 0};
        QSWAP::SwapExactQuForAsset_output output = qswap.swapExactQuForAsset(user, input, inputValue);
        // printf("swap_exact_qu_for_asset, asset out: %lld\n", output.assetAmountOut);

        EXPECT_EQ(qi_output.assetAmountOut, output.assetAmountOut); // 49924

        EXPECT_TRUE(output.assetAmountOut <= 50000); // 49924 if swapFee 0.3%

        QSWAP::GetPoolBasicState_output psOutput = qswap.getPoolBasicState(issuer, assetName);
        // printf("%lld, %lld, %lld\n", psOutput.reservedAssetAmount, psOutput.reservedQuAmount, psOutput.totalLiquidity);
		// swapFee is 200_000 * 0.3% = 600, shareholders 27%: 162, QX 5%: 30, invest&rewards 3%: 18, burn 1%: 6 = 216
		EXPECT_TRUE(psOutput.reservedQuAmount >= 399784); // 399784 = (400_000 - 216)
        EXPECT_TRUE(psOutput.reservedAssetAmount >= 50000 ); // 50076
        EXPECT_EQ(psOutput.totalLiquidity, 141421); // liquidity stay the same
    }
}

TEST(ContractSwap, SwapQuForExactAsset)
{
    ContractTestingQswap qswap;

    id issuer(1, 2, 3, 4);
    uint64 assetName = assetNameFromString("QSWAP0");
    sint64 numberOfShares = 10000 * 1000;

    // issue an asset and create a pool, and init liquidity
    {
        increaseEnergy(issuer, QSWAP_ISSUE_ASSET_FEE);
        QSWAP::IssueAsset_input input = { assetName, numberOfShares, 0, 0 };
        EXPECT_EQ(qswap.issueAsset(issuer, input), numberOfShares);
        EXPECT_EQ(numberOfPossessedShares(assetName, issuer, issuer, issuer, QSWAP_CONTRACT_INDEX, QSWAP_CONTRACT_INDEX), numberOfShares);

        increaseEnergy(issuer, QSWAP_CREATE_POOL_FEE);
        EXPECT_TRUE(qswap.createPool(issuer, assetName));

        sint64 inputValue = 200*1000 + QSWAP_ADDITIONAL_FEE;
        increaseEnergy(issuer, inputValue);
        QSWAP::AddLiquidity_input alInput = { issuer, assetName, 100*1000, 0, 0 };
        QSWAP::AddLiquidity_output output = qswap.addLiquidity(issuer, alInput, inputValue);
        // printf("increase liquidity: %lld, %lld, %lld\n", output.userIncreaseLiquidity, output.assetAmount, output.quAmount);
    }

    {
        id user(2,3,4,5);
        sint64 inputValue = 1000 * 200 + QSWAP_ADDITIONAL_FEE;
        sint64 expectQuAmountIn = 22289;
        sint64 assetAmountOut = 10 * 1000;
        increaseEnergy(user, inputValue);

        QSWAP::QuoteExactAssetOutput_input ao_input = {issuer, assetName, assetAmountOut};
        QSWAP::QuoteExactAssetOutput_output ao_output = qswap.quoteExactAssetOutput(ao_input);
        // printf("quote_exact_asset_output, qu in %lld\n", ao_output.quAmountIn);

        QSWAP::SwapQuForExactAsset_input input = {issuer, assetName, assetAmountOut};
        QSWAP::SwapQuForExactAsset_output output = qswap.swapQuForExactAsset(user, input, inputValue);

        EXPECT_EQ(ao_output.quAmountIn, output.quAmountIn); // 22289

        // EXPECT_EQ(output.quAmountIn, 22289);
        // printf("swap_qu_for_exact_asset, asset in: %lld\n", output.quAmountIn);
    }
}

TEST(ContractSwap, SwapExactAssetForQu)
{
    ContractTestingQswap qswap;
    system.epoch = 200;

    id issuer(1, 2, 3, 4);
    uint64 assetName = assetNameFromString("QSWAP0");
    sint64 numberOfShares = 10000 * 1000;

    // issue an asset and create a pool, and init liquidity
    {
        increaseEnergy(issuer, QSWAP_ISSUE_ASSET_FEE);
        QSWAP::IssueAsset_input input = { assetName, numberOfShares, 0, 0 };
        EXPECT_EQ(qswap.issueAsset(issuer, input), numberOfShares);
        EXPECT_EQ(numberOfPossessedShares(assetName, issuer, issuer, issuer, QSWAP_CONTRACT_INDEX, QSWAP_CONTRACT_INDEX), numberOfShares);

        increaseEnergy(issuer, QSWAP_CREATE_POOL_FEE);
        EXPECT_TRUE(qswap.createPool(issuer, assetName));

        sint64 inputValue = 200*1000 + QSWAP_ADDITIONAL_FEE;
        increaseEnergy(issuer, inputValue);
        QSWAP::AddLiquidity_input alInput = { issuer, assetName, 100*1000, 0, 0 };
        QSWAP::AddLiquidity_output output = qswap.addLiquidity(issuer, alInput, inputValue);
        // printf("increase liquidity: %lld, %lld, %lld\n", output.userIncreaseLiquidity, output.assetAmount, output.quAmount);
    }

    {
        id user(1, 2,3,4);
        sint64 inputValue = QSWAP_ADDITIONAL_FEE;
        sint64 assetAmountIn = 100*1000;
        sint64 expectQuAmountOut = 99700;
        increaseEnergy(user, inputValue);

        QSWAP::QuoteExactAssetInput_input ai_input = {issuer, assetName, assetAmountIn};
        QSWAP::QuoteExactAssetInput_output ai_output = qswap.quoteExactAssetInput(ai_input);
        // printf("quote exact asset input: %lld\n", ai_output.quAmountOut);

        QSWAP::SwapExactAssetForQu_input input = {issuer, assetName, assetAmountIn, 0};
        QSWAP::SwapExactAssetForQu_output output = qswap.swapExactAssetForQu(user, input, inputValue);
        // printf("swap qu out: %lld\n", output.quAmountOut);
        EXPECT_EQ(ai_output.quAmountOut, output.quAmountOut); // 99700
    }
}

TEST(ContractSwap, SwapAssetForExactQu)
{
    ContractTestingQswap qswap;

    id issuer(1, 2, 3, 4);
    uint64 assetName = assetNameFromString("QSWAP0");
    sint64 numberOfShares = 10000 * 1000;

    // issue an asset and create a pool, and init liquidity
    {
        increaseEnergy(issuer, QSWAP_ISSUE_ASSET_FEE);
        QSWAP::IssueAsset_input input = { assetName, numberOfShares, 0, 0 };
        EXPECT_EQ(qswap.issueAsset(issuer, input), numberOfShares);
        EXPECT_EQ(numberOfPossessedShares(assetName, issuer, issuer, issuer, QSWAP_CONTRACT_INDEX, QSWAP_CONTRACT_INDEX), numberOfShares);

        increaseEnergy(issuer, QSWAP_CREATE_POOL_FEE);
        EXPECT_TRUE(qswap.createPool(issuer, assetName));

        sint64 inputValue = 200*1000 + QSWAP_ADDITIONAL_FEE;
        increaseEnergy(issuer, inputValue);
        QSWAP::AddLiquidity_input alInput = { issuer, assetName, 100*1000, 0, 0 };
        QSWAP::AddLiquidity_output output = qswap.addLiquidity(issuer, alInput, inputValue);
        // printf("increase liquidity: %lld, %lld, %lld\n", output.userIncreaseLiquidity, output.assetAmount, output.quAmount);

        // QSWAP::GetPoolBasicState_output gp_output = qswap.getPoolBasicState(issuer, assetName);
        // printf("%lld, %lld, %lld\n", gp_output.reservedQuAmount, gp_output.reservedAssetAmount, gp_output.totalLiquidity);
    }

    {
       id user(1,2,3,4);
       sint64 inputValue = 0;
       sint64 quAmountOut = 200*1000 - 1;

       QSWAP::QuoteExactQuOutput_input qo_input = {issuer, assetName, quAmountOut};
       QSWAP::QuoteExactQuOutput_output qo_output = qswap.quoteExactQuOutput(qo_input);
       // printf("quote exact qu output: %lld\n", qo_output.assetAmountIn);
       EXPECT_EQ(qo_output.assetAmountIn, -1);
    }

    {
       id user(1,2,3,4);
       sint64 inputValue = QSWAP_ADDITIONAL_FEE;
       sint64 quAmountOut = 100*1000;
       sint64 expectAssetAmountIn = 100604;

       QSWAP::QuoteExactQuOutput_input qo_input = {issuer, assetName, quAmountOut};
       QSWAP::QuoteExactQuOutput_output qo_output = qswap.quoteExactQuOutput(qo_input);
       // printf("quote exact qu output: %lld\n", qo_output.assetAmountIn);
       EXPECT_EQ(qo_output.assetAmountIn, expectAssetAmountIn);

       increaseEnergy(user, inputValue);
       sint64 assetAmountInMax = 200*1000;
       QSWAP::SwapAssetForExactQu_input input = {issuer, assetName, assetAmountInMax, quAmountOut};
       QSWAP::SwapAssetForExactQu_output output = qswap.swapAssetForExactQu(user, input, inputValue);
       // printf("swap asset in: %lld\n", output.assetAmountIn);
       EXPECT_EQ(qo_output.assetAmountIn, output.assetAmountIn);
    }
}

/*
0. check pool state before create
1. normal create pool, check pool existance, pool states
2. create duplicate pool
3. create pool with invalid asset
*/
TEST(ContractSwap, CreatePool)
{
    ContractTestingQswap qswap;

    id issuer(1, 2, 3, 4);
    uint64 assetName = assetNameFromString("QSWAP0");
    sint64 numberOfShares = 1000000;

    // issue asset first
    {
        increaseEnergy(issuer, QSWAP_ISSUE_ASSET_FEE);
        QSWAP::IssueAsset_input input = {assetName, numberOfShares, 0, 0 };
        EXPECT_EQ(qswap.issueAsset(issuer, input), numberOfShares);
        EXPECT_EQ(numberOfPossessedShares(assetName, issuer, issuer, issuer, QSWAP_CONTRACT_INDEX, QSWAP_CONTRACT_INDEX), numberOfShares);
    }

    // 0. check not exsit pool state before create
    {
        QSWAP::GetPoolBasicState_output output = qswap.getPoolBasicState(issuer, assetName);
        EXPECT_FALSE(output.poolExists);
    }

    // 1. normal create pool, check pool existance, pool states
    {
        increaseEnergy(issuer, QSWAP_CREATE_POOL_FEE);
        EXPECT_TRUE(qswap.createPool(issuer, assetName));

        // initial pool state
        QSWAP::GetPoolBasicState_output output = qswap.getPoolBasicState(issuer, assetName);
        EXPECT_EQ(output.poolExists, true);
        EXPECT_EQ(output.reservedQuAmount, 0);
        EXPECT_EQ(output.reservedAssetAmount, 0);
        EXPECT_EQ(output.totalLiquidity, 0);
    }

    // 2. create duplicate pool
    {
        EXPECT_FALSE(qswap.createPool(issuer, assetName));
    }

    // 3. ceate pool with not issued asset
    {
        uint64 assetName2 = assetNameFromString("QswapX");
        EXPECT_FALSE(qswap.createPool(issuer, assetName2));
    }
}

/*
add liquidity 2 times, and then remove 
*/
TEST(ContractSwap, LiqTest1)
{
	ContractTestingQswap qswap;

    id issuer(1, 2, 3, 4);
    uint64 assetName = assetNameFromString("QSWAP0");
    uint64 invalidAssetName = assetNameFromString("QSWAP1");
    sint64 numberOfShares = 1000*1000;

	// 0. issue an asset and create a pool
	{
		increaseEnergy(issuer, QSWAP_ISSUE_ASSET_FEE);
		QSWAP::IssueAsset_input input = { assetName, numberOfShares, 0, 0 };
		EXPECT_EQ(qswap.issueAsset(issuer, input), numberOfShares);
		EXPECT_EQ(numberOfPossessedShares(assetName, issuer, issuer, issuer, QSWAP_CONTRACT_INDEX, QSWAP_CONTRACT_INDEX), numberOfShares);

		increaseEnergy(issuer, QSWAP_CREATE_POOL_FEE);
		EXPECT_TRUE(qswap.createPool(issuer, assetName));
	}

    // 1. add liquidity to a initial pool, first time
    {
        sint64 quStakeAmount = 200*1000;
        sint64 inputValue = quStakeAmount + QSWAP_ADDITIONAL_FEE;
        sint64 assetStakeAmount = 100*1000;
        increaseEnergy(issuer, quStakeAmount);
        QSWAP::AddLiquidity_input addLiqInput = {
            issuer,
            assetName,
            assetStakeAmount,
            0,
            0
        };

        QSWAP::AddLiquidity_output output = qswap.addLiquidity(issuer, addLiqInput, inputValue);
        // actually, 141421 liquidity add to the pool, but the first 1000 liquidity is retainedd by the pool rather than the staker
        EXPECT_EQ(output.userIncreaseLiquidity, 140421); 
        EXPECT_EQ(output.quAmount, 200*1000);
        EXPECT_EQ(output.assetAmount, 100*1000);

        QSWAP::GetPoolBasicState_output output2 = qswap.getPoolBasicState(issuer, assetName);
        EXPECT_EQ(output2.poolExists, true);
        EXPECT_EQ(output2.reservedQuAmount, 200*1000);
        EXPECT_EQ(output2.reservedAssetAmount, 100*1000);
        EXPECT_EQ(output2.totalLiquidity, 141421);
        // printf("pool state: %lld, %lld, %lld\n", output2.reservedQuAmount, output2.reservedAssetAmount, output2.totalLiquidity);

        QSWAP::GetLiquidityOf_input getLiqInput = {
           issuer,
           assetName,
           issuer
        };
        QSWAP::GetLiquidityOf_output getLiqOutput = qswap.getLiquidityOf(getLiqInput);
        EXPECT_EQ(getLiqOutput.liquidity, 140421);

        // 2. add liquidity second time
        increaseEnergy(issuer, quStakeAmount);
        addLiqInput = {
            issuer,
            assetName,
            assetStakeAmount,
            0,
            0
        };

        QSWAP::AddLiquidity_output output3 = qswap.addLiquidity(issuer, addLiqInput, inputValue);
        EXPECT_EQ(output3.userIncreaseLiquidity, 141421);
        EXPECT_EQ(output3.quAmount, 200*1000);
        EXPECT_EQ(output3.assetAmount, 100*1000);

        getLiqOutput = qswap.getLiquidityOf(getLiqInput);
        EXPECT_EQ(getLiqOutput.liquidity,  281842); // 140421 + 141421

        QSWAP::RemoveLiquidity_input rmLiqInput = {
            issuer,
            assetName,
            141421,
            200*1000, // should lte 1000*200
            100*1000, // should lte 1000*100
        };

        // 3. remove liquidity
        increaseEnergy(issuer, QSWAP_ADDITIONAL_FEE);
        QSWAP::RemoveLiquidity_output rmLiqOutput = qswap.removeLiquidity(issuer, rmLiqInput, QSWAP_ADDITIONAL_FEE);
        // printf("qu: %lld, asset: %lld\n", rmLiqOutput.quAmount, rmLiqOutput.assetAmount);
        EXPECT_EQ(rmLiqOutput.quAmount, 1000 * 200);
        EXPECT_EQ(rmLiqOutput.assetAmount, 1000 * 100);

        getLiqOutput = qswap.getLiquidityOf(getLiqInput);
        // printf("liq: %lld\n", getLiqOutput.liquidity);
        EXPECT_EQ(getLiqOutput.liquidity,  140421); // 281842 - 141421
    }
}

// failed case
TEST(ContractSwap, LiqTest2)
{
    ContractTestingQswap qswap;

    id issuer(1, 2, 3, 4);
    uint64 assetName = assetNameFromString("QSWAP0");
    uint64 invalidAssetName = assetNameFromString("QSWAP1");
    sint64 numberOfShares = 1000*1000;

    // 0. issue an asset and create a pool
    {
        increaseEnergy(issuer, QSWAP_ISSUE_ASSET_FEE);
        QSWAP::IssueAsset_input input = { assetName, numberOfShares, 0, 0 };
        EXPECT_EQ(qswap.issueAsset(issuer, input), numberOfShares);
        EXPECT_EQ(numberOfPossessedShares(assetName, issuer, issuer, issuer, QSWAP_CONTRACT_INDEX, QSWAP_CONTRACT_INDEX), numberOfShares);

        increaseEnergy(issuer, QSWAP_CREATE_POOL_FEE);
        EXPECT_TRUE(qswap.createPool(issuer, assetName));
    }

    // add liquidity to invalid pool,
    {
        // decreaseEnergy(getBalance(issuer));
        uint64 quAmount = 1000 + QSWAP_ADDITIONAL_FEE;
        increaseEnergy(issuer, quAmount);
        QSWAP::AddLiquidity_input addLiqInput = {
            issuer,
            invalidAssetName,
            1000,
            0,
            0 
        };
        
        QSWAP::AddLiquidity_output output = qswap.addLiquidity(issuer, addLiqInput, 1000 + QSWAP_ADDITIONAL_FEE);
        EXPECT_EQ(output.userIncreaseLiquidity, 0);
        EXPECT_EQ(output.quAmount, 0);
        EXPECT_EQ(output.assetAmount, 0);
    }

    // add liquidity with asset more than holdings
    {
        increaseEnergy(issuer, 1000 + QSWAP_ADDITIONAL_FEE);
        QSWAP::AddLiquidity_input addLiqInput = {
            issuer,
            assetName,
            1000*1000 + 100, // excced 1000*1000
            0,
            0 
        };

        QSWAP::AddLiquidity_output output = qswap.addLiquidity(issuer, addLiqInput, 1000 + QSWAP_ADDITIONAL_FEE);
        EXPECT_EQ(output.userIncreaseLiquidity, 0);
        EXPECT_EQ(output.quAmount, 0);
        EXPECT_EQ(output.assetAmount, 0);
    }
}


/* =====================================================================================
 * LP Position Analytics (proposal) — entry tracking + getters (function indices 9 / 10)
 * ===================================================================================== */

// Tier 2 storage: entry == deposit on add; reduces proportionally on partial remove; gone on full exit.
TEST(ContractSwap, PositionAnalytics_EntryTracking)
{
    ContractTestingQswap qswap;
    id issuer(1, 2, 3, 4);
    uint64 assetName = assetNameFromString("QSWAP0");
    sint64 numberOfShares = 10000 * 1000;

    increaseEnergy(issuer, QSWAP_ISSUE_ASSET_FEE);
    EXPECT_EQ(qswap.issueAsset(issuer, { assetName, numberOfShares, 0, 0 }), numberOfShares);
    increaseEnergy(issuer, QSWAP_CREATE_POOL_FEE);
    EXPECT_TRUE(qswap.createPool(issuer, assetName));

    // initial mint: 200k QU + 100k asset
    sint64 inputValue = 200 * 1000 + QSWAP_ADDITIONAL_FEE;
    increaseEnergy(issuer, inputValue);
    qswap.addLiquidity(issuer, { issuer, assetName, 100 * 1000, 0, 0 }, inputValue);

    // entry == the deposit; position is tracked
    QSWAP::GetPositionAnalytics_output a = qswap.getPositionAnalytics(issuer, assetName, issuer);
    EXPECT_EQ(a.entryQu, 200 * 1000);
    EXPECT_EQ(a.entryToken, 100 * 1000);
    EXPECT_EQ(a.entryTracked, 1);
    EXPECT_GT(a.currentValueQu, 0);

    // partial remove of ~half the liquidity -> entry reduces ~proportionally, still tracked
    QSWAP::GetLiquidityOf_output liq = qswap.getLiquidityOf({ issuer, assetName, issuer });
    increaseEnergy(issuer, QSWAP_ADDITIONAL_FEE);
    qswap.removeLiquidity(issuer, { issuer, assetName, liq.liquidity / 2, 0, 0 }, QSWAP_ADDITIONAL_FEE);

    QSWAP::GetPositionAnalytics_output a2 = qswap.getPositionAnalytics(issuer, assetName, issuer);
    EXPECT_EQ(a2.entryTracked, 1);
    EXPECT_GE(a2.entryQu, 99 * 1000);     // ~half of 200k
    EXPECT_LE(a2.entryQu, 101 * 1000);
    EXPECT_GE(a2.entryToken, 49 * 1000);  // ~half of 100k
    EXPECT_LE(a2.entryToken, 51 * 1000);

    // full exit -> record removed -> getter reports untracked / zero
    QSWAP::GetLiquidityOf_output liq2 = qswap.getLiquidityOf({ issuer, assetName, issuer });
    increaseEnergy(issuer, QSWAP_ADDITIONAL_FEE);
    qswap.removeLiquidity(issuer, { issuer, assetName, liq2.liquidity, 0, 0 }, QSWAP_ADDITIONAL_FEE);

    QSWAP::GetPositionAnalytics_output a3 = qswap.getPositionAnalytics(issuer, assetName, issuer);
    EXPECT_EQ(a3.entryTracked, 0);
    EXPECT_EQ(a3.entryQu, 0);
}

// Tier 2 storage: a SECOND add ACCUMULATES entry (covers the existing-record += path / F5 guard taken-branch).
TEST(ContractSwap, PositionAnalytics_EntryAccumulation)
{
    ContractTestingQswap qswap;
    id issuer(1, 2, 3, 4);
    uint64 assetName = assetNameFromString("QSWAP0");
    sint64 numberOfShares = 10000 * 1000;

    increaseEnergy(issuer, QSWAP_ISSUE_ASSET_FEE);
    EXPECT_EQ(qswap.issueAsset(issuer, { assetName, numberOfShares, 0, 0 }), numberOfShares);
    increaseEnergy(issuer, QSWAP_CREATE_POOL_FEE);
    EXPECT_TRUE(qswap.createPool(issuer, assetName));

    // first add (initial mint): 200k QU + 100k asset -> entry = the deposit
    sint64 add1 = 200 * 1000 + QSWAP_ADDITIONAL_FEE;
    increaseEnergy(issuer, add1);
    qswap.addLiquidity(issuer, { issuer, assetName, 100 * 1000, 0, 0 }, add1);
    EXPECT_EQ(qswap.getPositionAnalytics(issuer, assetName, issuer).entryQu, 200 * 1000);

    // second add at the SAME ratio -> existing-record replace path -> entry ACCUMULATES (+= deposit)
    sint64 add2 = 200 * 1000 + QSWAP_ADDITIONAL_FEE;
    increaseEnergy(issuer, add2);
    qswap.addLiquidity(issuer, { issuer, assetName, 100 * 1000, 0, 0 }, add2);

    QSWAP::GetPositionAnalytics_output a = qswap.getPositionAnalytics(issuer, assetName, issuer);
    EXPECT_EQ(a.entryTracked, 1);
    EXPECT_EQ(a.entryQu, 400 * 1000);     // 200k + 200k  (additive, not a reset)
    EXPECT_EQ(a.entryToken, 200 * 1000);  // 100k + 100k
}

// Tier 1: composition = share of reserves (INCLUDES fees); the fee split is a subset, not additive.
TEST(ContractSwap, PositionComposition_FeeSplit)
{
    ContractTestingQswap qswap;
    id issuer(1, 2, 3, 4);
    uint64 assetName = assetNameFromString("QSWAP0");
    sint64 numberOfShares = 10000 * 1000;

    increaseEnergy(issuer, QSWAP_ISSUE_ASSET_FEE);
    EXPECT_EQ(qswap.issueAsset(issuer, { assetName, numberOfShares, 0, 0 }), numberOfShares);
    increaseEnergy(issuer, QSWAP_CREATE_POOL_FEE);
    EXPECT_TRUE(qswap.createPool(issuer, assetName));
    sint64 seed = 200 * 1000 + QSWAP_ADDITIONAL_FEE;
    increaseEnergy(issuer, seed);
    qswap.addLiquidity(issuer, { issuer, assetName, 100 * 1000, 0, 0 }, seed);

    // a swap accrues LP fees into accFeePerLPX64
    id trader(9, 9, 9, 9);
    sint64 swapIn = 200 * 1000 + QSWAP_ADDITIONAL_FEE;
    increaseEnergy(trader, swapIn);
    qswap.swapExactQuForAsset(trader, { issuer, assetName, 0 }, swapIn);

    QSWAP::GetPositionComposition_output c = qswap.getPositionComposition(issuer, assetName, issuer);
    QSWAP::GetLiquidityOf_output liq = qswap.getLiquidityOf({ issuer, assetName, issuer });
    QSWAP::GetPoolBasicState_output ps = qswap.getPoolBasicState(issuer, assetName);

    // earned fees match the existing getter; QU/token fee split is earnedFeesQu / 2
    EXPECT_GT(c.earnedFeesQu, 0u);
    EXPECT_EQ(c.earnedFeesQu, liq.earnedFees);
    EXPECT_EQ(c.feeQuSide, (sint64)(c.earnedFeesQu / 2));

    // positionQuSide == the LP's share of reservedQu (this share ALREADY includes the fees)
    sint64 expectedQuSide = sint64(div(uint128(liq.liquidity) * uint128(ps.reservedQuAmount), uint128(ps.totalLiquidity)).low);
    EXPECT_EQ(c.positionQuSide, expectedQuSide);

    // token side: positionTokenSide == the LP's share of reservedAsset
    sint64 expectedTokenSide = sint64(div(uint128(liq.liquidity) * uint128(ps.reservedAssetAmount), uint128(ps.totalLiquidity)).low);
    EXPECT_EQ(c.positionTokenSide, expectedTokenSide);
    // feeTokenSide == the QU-side fee repriced into token units at the current price
    EXPECT_EQ(c.feeTokenSide, sint64(div(uint128(c.feeQuSide) * uint128(ps.reservedAssetAmount), uint128(ps.reservedQuAmount)).low));

    // fees are a SUBSET of the position value, never an additive bucket
    EXPECT_LT((sint64)c.earnedFeesQu, c.positionQuSide);
}

// Tier 2: after a price move, held value + net-vs-hold + impermanent loss compute sanely.
TEST(ContractSwap, PositionAnalytics_NetVsHold_and_IL)
{
    ContractTestingQswap qswap;
    id issuer(1, 2, 3, 4);
    uint64 assetName = assetNameFromString("QSWAP0");
    sint64 numberOfShares = 10000 * 1000;

    increaseEnergy(issuer, QSWAP_ISSUE_ASSET_FEE);
    EXPECT_EQ(qswap.issueAsset(issuer, { assetName, numberOfShares, 0, 0 }), numberOfShares);
    increaseEnergy(issuer, QSWAP_CREATE_POOL_FEE);
    EXPECT_TRUE(qswap.createPool(issuer, assetName));
    // seed at price 10 : 1,000,000 QU + 100,000 asset
    sint64 seed = 1000 * 1000 + QSWAP_ADDITIONAL_FEE;
    increaseEnergy(issuer, seed);
    qswap.addLiquidity(issuer, { issuer, assetName, 100 * 1000, 0, 0 }, seed);

    // move the price up : swap a big chunk of QU in
    id trader(9, 9, 9, 9);
    sint64 swapIn = 500 * 1000 + QSWAP_ADDITIONAL_FEE;
    increaseEnergy(trader, swapIn);
    qswap.swapExactQuForAsset(trader, { issuer, assetName, 0 }, swapIn);

    QSWAP::GetPositionAnalytics_output a = qswap.getPositionAnalytics(issuer, assetName, issuer);
    QSWAP::GetPoolBasicState_output ps = qswap.getPoolBasicState(issuer, assetName);

    EXPECT_EQ(a.entryTracked, 1);
    EXPECT_EQ(a.entryQu, 1000 * 1000);
    EXPECT_EQ(a.entryToken, 100 * 1000);
    EXPECT_GT(a.currentValueQu, 0);

    // held value cross-check : entryQu + entryToken * (reservedQu / reservedAsset)
    sint64 expectedHeld = a.entryQu + sint64(div(uint128(a.entryToken) * uint128(ps.reservedQuAmount), uint128(ps.reservedAssetAmount)).low);
    EXPECT_EQ(a.heldValueQu, expectedHeld);

    // net-vs-hold internally consistent
    EXPECT_EQ(a.netVsHoldQu, a.currentValueQu - a.heldValueQu);

    // impermanent loss is negative and within a sane band (0 .. -20%)
    EXPECT_LT(a.impLossPpm, 0);
    EXPECT_GT(a.impLossPpm, -200000);
    EXPECT_LT(a.impLossQu, 0);

    // economically load-bearing, and INDEPENDENT of the contract's own netVsHold/held formulas:
    // a big one-sided price move leaves the LP behind simple holding (IL dwarfs the tiny swap fee)
    EXPECT_GT(a.heldValueQu, a.currentValueQu);   // holding beat LPing here
    EXPECT_LT(a.netVsHoldQu, 0);                   // ...so net-vs-hold is negative
    EXPECT_LT(a.netVsHoldTokenSide, 0);            // and the same expressed in token units
}

// F5 : a legacy (pre-upgrade) position that TOPS UP must stay honestly untracked (no inflated net-vs-hold).
TEST(ContractSwap, PositionAnalytics_F5_LegacyGuard)
{
    ContractTestingQswap qswap;
    id issuer(1, 2, 3, 4);
    uint64 assetName = assetNameFromString("QSWAP0");
    sint64 numberOfShares = 10000 * 1000;

    increaseEnergy(issuer, QSWAP_ISSUE_ASSET_FEE);
    EXPECT_EQ(qswap.issueAsset(issuer, { assetName, numberOfShares, 0, 0 }), numberOfShares);
    increaseEnergy(issuer, QSWAP_CREATE_POOL_FEE);
    EXPECT_TRUE(qswap.createPool(issuer, assetName));
    sint64 seed = 200 * 1000 + QSWAP_ADDITIONAL_FEE;
    increaseEnergy(issuer, seed);
    qswap.addLiquidity(issuer, { issuer, assetName, 100 * 1000, 0, 0 }, seed);

    // sanity : starts tracked
    EXPECT_EQ(qswap.getPositionAnalytics(issuer, assetName, issuer).entryTracked, 1);

    // simulate a LEGACY (pre-upgrade) record : zero its entry fields directly in state
    QswapChecker* s = qswap.getState();
    id poolID = issuer;
    poolID.u64._3 = assetName;
    id pov = issuer;
    pov.u64._0 ^= poolID.u64._0;
    pov.u64._1 ^= poolID.u64._1;
    pov.u64._2 ^= poolID.u64._2;
    pov.u64._3 ^= poolID.u64._3;
    sint64 idx = s->mLiquidities.headIndex(pov, 0);
    EXPECT_NE(idx, NULL_INDEX);
    QSWAP::LiquidityInfo li = s->mLiquidities.element(idx);
    li.entryQu = 0;
    li.entryToken = 0;
    s->mLiquidities.replace(idx, li);

    // now it reads as legacy / untracked
    EXPECT_EQ(qswap.getPositionAnalytics(issuer, assetName, issuer).entryTracked, 0);

    // TOP UP the legacy position. Without the F5 guard this would partially-track it and
    // report a bogus "ahead of holding". With the guard it MUST stay untracked.
    QSWAP::GetLiquidityOf_output preTopUp = qswap.getLiquidityOf({ issuer, assetName, issuer });
    sint64 topUp = 200 * 1000 + QSWAP_ADDITIONAL_FEE;
    increaseEnergy(issuer, topUp);
    qswap.addLiquidity(issuer, { issuer, assetName, 100 * 1000, 0, 0 }, topUp);
    // prove the top-up actually ran the existing-record (guarded) path, not a silent no-op
    EXPECT_GT(qswap.getLiquidityOf({ issuer, assetName, issuer }).liquidity, preTopUp.liquidity);

    QSWAP::GetPositionAnalytics_output a = qswap.getPositionAnalytics(issuer, assetName, issuer);
    EXPECT_EQ(a.entryTracked, 0);     // F5 : stayed untracked
    EXPECT_EQ(a.entryQu, 0);          // guard prevented accrual
    EXPECT_EQ(a.entryToken, 0);
    EXPECT_EQ(a.heldValueQu, 0);
    EXPECT_EQ(a.netVsHoldQu, 0);      // NOT inflated
    EXPECT_GT(a.currentValueQu, 0);   // currentValue still valid
}

// Tier 2, the OTHER direction (the headline GREEN state): a normal LP who JOINS an existing pool
// (so it never absorbs the one-time MIN_LIQUIDITY creation lock) ends AHEAD of simply holding after
// fee-generating round-trips that leave price ~entry. net-vs-hold must be POSITIVE in both QU and
// token units -- the only place the suite asserts the positive branch.
//   NB: measuring the *creator* here would (correctly) read slightly negative until fees clear the
//   ~2000*sqrt(price) QU it forfeits to the SELF lock; a joiner isolates pure fees-vs-IL.
TEST(ContractSwap, PositionAnalytics_NetVsHold_Positive)
{
    ContractTestingQswap qswap;
    id issuer(1, 2, 3, 4);
    id lp2(5, 6, 7, 8);
    uint64 assetName = assetNameFromString("QSWAP0");
    sint64 numberOfShares = 10000 * 1000;

    increaseEnergy(issuer, QSWAP_ISSUE_ASSET_FEE);
    EXPECT_EQ(qswap.issueAsset(issuer, { assetName, numberOfShares, 0, 0 }), numberOfShares);
    increaseEnergy(issuer, QSWAP_CREATE_POOL_FEE);
    EXPECT_TRUE(qswap.createPool(issuer, assetName));

    // LP1 (issuer) creates + seeds the pool at price 10 and absorbs the MIN_LIQUIDITY lock
    sint64 seed = 1000 * 1000 + QSWAP_ADDITIONAL_FEE;
    increaseEnergy(issuer, seed);
    qswap.addLiquidity(issuer, { issuer, assetName, 100 * 1000, 0, 0 }, seed);

    // fund LP2 with asset, then LP2 JOINS the existing pool -> no lock dilution, clean fees-vs-IL
    increaseEnergy(issuer, QSWAP_ISSUE_ASSET_FEE);
    qswap.transferAsset(issuer, { issuer, assetName, lp2, 100 * 1000 });
    sint64 seed2 = 1000 * 1000 + QSWAP_ADDITIONAL_FEE;
    increaseEnergy(lp2, seed2);
    qswap.addLiquidity(lp2, { issuer, assetName, 100 * 1000, 0, 0 }, seed2);
    EXPECT_GT(qswap.getLiquidityOf({ issuer, assetName, lp2 }).liquidity, 0);  // lp2 really joined

    // BALANCED round-trips: swap QU in -> get asset -> swap that exact asset straight back.
    // price returns to ~entry each cycle while LP fees pile up in reserves.
    id trader(9, 9, 9, 9);
    for (int i = 0; i < 6; ++i)
    {
        sint64 quIn = 200 * 1000 + QSWAP_ADDITIONAL_FEE;
        increaseEnergy(trader, quIn);
        QSWAP::SwapExactQuForAsset_output s1 = qswap.swapExactQuForAsset(trader, { issuer, assetName, 0 }, quIn);
        increaseEnergy(trader, QSWAP_ADDITIONAL_FEE);
        qswap.swapExactAssetForQu(trader, { issuer, assetName, s1.assetAmountOut, 0 }, QSWAP_ADDITIONAL_FEE);
    }

    // measure LP2 (a normal joiner) -> ahead of holding, driven by fees not price
    QSWAP::GetPositionAnalytics_output a = qswap.getPositionAnalytics(issuer, assetName, lp2);
    EXPECT_EQ(a.entryTracked, 1);
    EXPECT_GT(qswap.getPositionComposition(issuer, assetName, lp2).earnedFeesQu, 0u);  // fees really accrued
    EXPECT_GT(a.impLossPpm, -5000);          // IL ~0 (|IL| < 0.5%): the gain is FEES, not a price bet
    EXPECT_GT(a.currentValueQu, a.heldValueQu);  // ...so the position beat holding
    EXPECT_GT(a.netVsHoldQu, 0);                 // POSITIVE branch (never asserted elsewhere)
    EXPECT_GT(a.netVsHoldTokenSide, 0);          // ...and its sign-safe token mirror
}

// Tier 2, the DOWN move: token price FALLS vs QU. IL is symmetric (a down move costs vs holding
// just like an up move), and with little fee offset the LP is BEHIND -> net-vs-hold NEGATIVE.
// Proves the math + signs handle r < 1 (only r > 1 is exercised in NetVsHold_and_IL).
TEST(ContractSwap, PositionAnalytics_PriceDown_IL)
{
    ContractTestingQswap qswap;
    id issuer(1, 2, 3, 4);
    uint64 assetName = assetNameFromString("QSWAP0");
    sint64 numberOfShares = 10000 * 1000;

    increaseEnergy(issuer, QSWAP_ISSUE_ASSET_FEE);
    EXPECT_EQ(qswap.issueAsset(issuer, { assetName, numberOfShares, 0, 0 }), numberOfShares);
    increaseEnergy(issuer, QSWAP_CREATE_POOL_FEE);
    EXPECT_TRUE(qswap.createPool(issuer, assetName));
    // seed at price 10 : 1,000,000 QU + 100,000 asset
    sint64 seed = 1000 * 1000 + QSWAP_ADDITIONAL_FEE;
    increaseEnergy(issuer, seed);
    qswap.addLiquidity(issuer, { issuer, assetName, 100 * 1000, 0, 0 }, seed);

    // push price DOWN : swap a big chunk of ASSET in (issuer holds ~9.9M spare shares)
    increaseEnergy(issuer, QSWAP_ADDITIONAL_FEE);
    qswap.swapExactAssetForQu(issuer, { issuer, assetName, 60 * 1000, 0 }, QSWAP_ADDITIONAL_FEE);

    QSWAP::GetPositionAnalytics_output a = qswap.getPositionAnalytics(issuer, assetName, issuer);
    QSWAP::GetPoolBasicState_output ps = qswap.getPoolBasicState(issuer, assetName);

    EXPECT_EQ(a.entryTracked, 1);
    EXPECT_EQ(a.entryQu, 1000 * 1000);
    EXPECT_EQ(a.entryToken, 100 * 1000);

    // price really fell : reservedQu/reservedAsset is now below the entry price of 10
    EXPECT_LT(ps.reservedQuAmount / ps.reservedAssetAmount, 10);

    // held-value cross-check holds in the down direction too
    sint64 expectedHeld = a.entryQu + sint64(div(uint128(a.entryToken) * uint128(ps.reservedQuAmount), uint128(ps.reservedAssetAmount)).low);
    EXPECT_EQ(a.heldValueQu, expectedHeld);

    // IL <= 0 on the DOWN side as well, within a sane band
    EXPECT_LT(a.impLossPpm, 0);
    EXPECT_GT(a.impLossPpm, -200000);
    EXPECT_LT(a.impLossQu, 0);

    // LP behind holding (IL dwarfs the single swap fee) : net-vs-hold negative in both units
    EXPECT_LT(a.netVsHoldQu, 0);
    EXPECT_LT(a.netVsHoldTokenSide, 0);
}

// F5 follow-through: a legacy (zeroed-entry) position that FULLY exits and then re-enters becomes
// a fresh TRACKED position (the promised path). Also proves composition stays valid on a legacy
// record (Tier 1 never depends on entry).
TEST(ContractSwap, PositionAnalytics_LegacyReentry)
{
    ContractTestingQswap qswap;
    id issuer(1, 2, 3, 4);
    uint64 assetName = assetNameFromString("QSWAP0");
    sint64 numberOfShares = 10000 * 1000;

    increaseEnergy(issuer, QSWAP_ISSUE_ASSET_FEE);
    EXPECT_EQ(qswap.issueAsset(issuer, { assetName, numberOfShares, 0, 0 }), numberOfShares);
    increaseEnergy(issuer, QSWAP_CREATE_POOL_FEE);
    EXPECT_TRUE(qswap.createPool(issuer, assetName));
    sint64 seed = 200 * 1000 + QSWAP_ADDITIONAL_FEE;
    increaseEnergy(issuer, seed);
    qswap.addLiquidity(issuer, { issuer, assetName, 100 * 1000, 0, 0 }, seed);

    // make it legacy : zero the entry fields directly in state
    QswapChecker* s = qswap.getState();
    id poolID = issuer; poolID.u64._3 = assetName;
    id pov = issuer;
    pov.u64._0 ^= poolID.u64._0; pov.u64._1 ^= poolID.u64._1;
    pov.u64._2 ^= poolID.u64._2; pov.u64._3 ^= poolID.u64._3;
    sint64 idx = s->mLiquidities.headIndex(pov, 0);
    EXPECT_NE(idx, NULL_INDEX);
    QSWAP::LiquidityInfo li = s->mLiquidities.element(idx);
    li.entryQu = 0; li.entryToken = 0;
    s->mLiquidities.replace(idx, li);
    EXPECT_EQ(qswap.getPositionAnalytics(issuer, assetName, issuer).entryTracked, 0);

    // composition is STILL valid on a legacy record (it doesn't use entry)
    QSWAP::GetPositionComposition_output cLegacy = qswap.getPositionComposition(issuer, assetName, issuer);
    EXPECT_GT(cLegacy.positionQuSide, 0);
    EXPECT_GT(cLegacy.positionTokenSide, 0);

    // FULL exit : burn the entire user liquidity -> record (and its zeroed entry) is removed
    QSWAP::GetLiquidityOf_output liq = qswap.getLiquidityOf({ issuer, assetName, issuer });
    increaseEnergy(issuer, QSWAP_ADDITIONAL_FEE);
    qswap.removeLiquidity(issuer, { issuer, assetName, liq.liquidity, 0, 0 }, QSWAP_ADDITIONAL_FEE);
    QSWAP::GetPositionAnalytics_output gone = qswap.getPositionAnalytics(issuer, assetName, issuer);
    EXPECT_EQ(gone.entryTracked, 0);
    EXPECT_EQ(gone.currentValueQu, 0);

    // FRESH re-entry : a brand-new record gets entry = deposit -> tracked again
    sint64 reseed = 200 * 1000 + QSWAP_ADDITIONAL_FEE;
    increaseEnergy(issuer, reseed);
    qswap.addLiquidity(issuer, { issuer, assetName, 100 * 1000, 0, 0 }, reseed);
    QSWAP::GetPositionAnalytics_output back = qswap.getPositionAnalytics(issuer, assetName, issuer);
    EXPECT_EQ(back.entryTracked, 1);          // legacy -> tracked after a clean exit + re-entry
    EXPECT_GT(back.entryQu, 0);
    EXPECT_GE(back.entryQu, 198 * 1000);      // ~200k (tiny ratio rounding off the min-liquidity lock)
    EXPECT_LE(back.entryQu, 202 * 1000);
    EXPECT_GT(back.entryToken, 0);
}

// Read-only getters must return CLEAN ZEROS (never garbage, never crash) for callers/pools that
// don't exist : a non-existent pool, and a non-LP account inside a real pool. Covers both
// NULL_INDEX early-returns (poolSlot and liqElementIndex) in idx 9 and idx 10.
TEST(ContractSwap, Position_NonLpAndEmptyQueries)
{
    ContractTestingQswap qswap;
    id issuer(1, 2, 3, 4);
    uint64 assetName = assetNameFromString("QSWAP0");
    uint64 noPoolName = assetNameFromString("NOPOOL");
    sint64 numberOfShares = 10000 * 1000;

    // (a) nothing exists yet : analytics + composition on a non-existent pool -> all zeros
    QSWAP::GetPositionAnalytics_output a0 = qswap.getPositionAnalytics(issuer, noPoolName, issuer);
    EXPECT_EQ(a0.entryTracked, 0);
    EXPECT_EQ(a0.entryQu, 0);
    EXPECT_EQ(a0.currentValueQu, 0);
    EXPECT_EQ(a0.netVsHoldQu, 0);
    EXPECT_EQ(a0.impLossPpm, 0);
    QSWAP::GetPositionComposition_output c0 = qswap.getPositionComposition(issuer, noPoolName, issuer);
    EXPECT_EQ(c0.positionQuSide, 0);
    EXPECT_EQ(c0.positionTokenSide, 0);
    EXPECT_EQ(c0.earnedFeesQu, 0u);

    // build a real pool with exactly one LP (issuer)
    increaseEnergy(issuer, QSWAP_ISSUE_ASSET_FEE);
    EXPECT_EQ(qswap.issueAsset(issuer, { assetName, numberOfShares, 0, 0 }), numberOfShares);
    increaseEnergy(issuer, QSWAP_CREATE_POOL_FEE);
    EXPECT_TRUE(qswap.createPool(issuer, assetName));
    sint64 seed = 200 * 1000 + QSWAP_ADDITIONAL_FEE;
    increaseEnergy(issuer, seed);
    qswap.addLiquidity(issuer, { issuer, assetName, 100 * 1000, 0, 0 }, seed);

    // (b) a stranger who never LP'd in this REAL pool -> all zeros, untracked, no crash
    id stranger(7, 7, 7, 7);
    QSWAP::GetPositionAnalytics_output a1 = qswap.getPositionAnalytics(issuer, assetName, stranger);
    EXPECT_EQ(a1.entryTracked, 0);
    EXPECT_EQ(a1.entryQu, 0);
    EXPECT_EQ(a1.currentValueQu, 0);
    EXPECT_EQ(a1.netVsHoldQu, 0);
    QSWAP::GetPositionComposition_output c1 = qswap.getPositionComposition(issuer, assetName, stranger);
    EXPECT_EQ(c1.positionQuSide, 0);
    EXPECT_EQ(c1.positionTokenSide, 0);
    EXPECT_EQ(c1.earnedFeesQu, 0u);

    // positive control : the real LP in the same pool DOES read non-zero (we didn't just zero everything)
    EXPECT_GT(qswap.getPositionComposition(issuer, assetName, issuer).positionQuSide, 0);
}

// Entry reduces proportionally across MULTIPLE sequential partial removes (not just one), stays
// strictly positive, and preserves the 2:1 deposit ratio throughout (both sides scale together).
TEST(ContractSwap, PositionAnalytics_MultiRemove)
{
    ContractTestingQswap qswap;
    id issuer(1, 2, 3, 4);
    uint64 assetName = assetNameFromString("QSWAP0");
    sint64 numberOfShares = 10000 * 1000;

    increaseEnergy(issuer, QSWAP_ISSUE_ASSET_FEE);
    EXPECT_EQ(qswap.issueAsset(issuer, { assetName, numberOfShares, 0, 0 }), numberOfShares);
    increaseEnergy(issuer, QSWAP_CREATE_POOL_FEE);
    EXPECT_TRUE(qswap.createPool(issuer, assetName));
    // deposit 200,000 QU : 100,000 token  (entry ratio 2 : 1)
    sint64 seed = 200 * 1000 + QSWAP_ADDITIONAL_FEE;
    increaseEnergy(issuer, seed);
    qswap.addLiquidity(issuer, { issuer, assetName, 100 * 1000, 0, 0 }, seed);

    QSWAP::GetPositionAnalytics_output a0 = qswap.getPositionAnalytics(issuer, assetName, issuer);
    EXPECT_EQ(a0.entryQu, 200 * 1000);
    EXPECT_EQ(a0.entryToken, 100 * 1000);
    sint64 liq0 = qswap.getLiquidityOf({ issuer, assetName, issuer }).liquidity;

    // remove #1 : burn ~30% of liquidity
    increaseEnergy(issuer, QSWAP_ADDITIONAL_FEE);
    qswap.removeLiquidity(issuer, { issuer, assetName, liq0 * 3 / 10, 0, 0 }, QSWAP_ADDITIONAL_FEE);
    QSWAP::GetPositionAnalytics_output a1 = qswap.getPositionAnalytics(issuer, assetName, issuer);
    EXPECT_EQ(a1.entryTracked, 1);
    EXPECT_LT(a1.entryQu, a0.entryQu);                 // strictly reduced
    sint64 diff1 = a1.entryQu - 2 * a1.entryToken;     // 2:1 ratio preserved (within integer rounding)
    EXPECT_GE(diff1, -2);
    EXPECT_LE(diff1, 2);

    // remove #2 : burn ~half of what remains
    sint64 liq1 = qswap.getLiquidityOf({ issuer, assetName, issuer }).liquidity;
    increaseEnergy(issuer, QSWAP_ADDITIONAL_FEE);
    qswap.removeLiquidity(issuer, { issuer, assetName, liq1 / 2, 0, 0 }, QSWAP_ADDITIONAL_FEE);
    QSWAP::GetPositionAnalytics_output a2 = qswap.getPositionAnalytics(issuer, assetName, issuer);
    EXPECT_EQ(a2.entryTracked, 1);
    EXPECT_LT(a2.entryQu, a1.entryQu);                 // reduced again
    EXPECT_GT(a2.entryQu, 0);                          // still tracked, not floored to 0
    sint64 diff2 = a2.entryQu - 2 * a2.entryToken;     // ratio still 2:1
    EXPECT_GE(diff2, -2);
    EXPECT_LE(diff2, 2);
}

// Property / invariant fuzz: a deterministic pseudo-random walk of add/remove/swap ops across many
// price regimes (price driven up AND down, a position shrunk), asserting the analytics invariants that
// must hold for EVERY reachable state. Not coverage-guided libFuzzer (the core rig doesn't wire that
// up) -- a reproducible randomized harness inside gtest (fixed-seed LCG, no <random>, no clock).
TEST(ContractSwap, PositionAnalytics_InvariantFuzz)
{
    ContractTestingQswap qswap;
    id issuer(1, 2, 3, 4);
    id lp2(5, 6, 7, 8);
    id trader(9, 9, 9, 9);
    uint64 assetName = assetNameFromString("QSWAP0");
    sint64 numberOfShares = 100000 * 1000;   // ample asset to fund many asset-in swaps

    increaseEnergy(issuer, QSWAP_ISSUE_ASSET_FEE);
    EXPECT_EQ(qswap.issueAsset(issuer, { assetName, numberOfShares, 0, 0 }), numberOfShares);
    increaseEnergy(issuer, QSWAP_CREATE_POOL_FEE);
    EXPECT_TRUE(qswap.createPool(issuer, assetName));

    // creator seeds the pool at price 5 (500k QU : 100k token)
    increaseEnergy(issuer, 500 * 1000 + QSWAP_ADDITIONAL_FEE);
    qswap.addLiquidity(issuer, { issuer, assetName, 100 * 1000, 0, 0 }, 500 * 1000 + QSWAP_ADDITIONAL_FEE);

    // a second, non-creator LP so both a creator and a clean joiner are measured every step
    increaseEnergy(issuer, QSWAP_ISSUE_ASSET_FEE);
    qswap.transferAsset(issuer, { issuer, assetName, lp2, 50 * 1000 });
    increaseEnergy(lp2, 250 * 1000 + QSWAP_ADDITIONAL_FEE);
    qswap.addLiquidity(lp2, { issuer, assetName, 50 * 1000, 0, 0 }, 250 * 1000 + QSWAP_ADDITIONAL_FEE);

    uint64 rng = 0x9E3779B97F4A7C15ULL;   // fixed seed -> fully reproducible
    for (int step = 0; step < 30; ++step)
    {
        rng = rng * 6364136223846793005ULL + 1442695040888963407ULL;
        sint64 amt = 1000 + (sint64)((rng >> 33) % (200 * 1000));   // 1k .. ~201k
        rng = rng * 6364136223846793005ULL + 1442695040888963407ULL;
        uint64 opSel = (rng >> 33) % 3;

        if (opSel == 0)                 // swap QU in -> price UP
        {
            increaseEnergy(trader, amt + QSWAP_ADDITIONAL_FEE);
            qswap.swapExactQuForAsset(trader, { issuer, assetName, 0 }, amt + QSWAP_ADDITIONAL_FEE);
        }
        else if (opSel == 1)            // swap asset in -> price DOWN (issuer holds spare shares)
        {
            increaseEnergy(issuer, QSWAP_ADDITIONAL_FEE);
            qswap.swapExactAssetForQu(issuer, { issuer, assetName, amt, 0 }, QSWAP_ADDITIONAL_FEE);
        }
        else                            // shrink lp2's position (kept alive, > 4 units)
        {
            sint64 lq = qswap.getLiquidityOf({ issuer, assetName, lp2 }).liquidity;
            if (lq > 4)
            {
                increaseEnergy(lp2, QSWAP_ADDITIONAL_FEE);
                qswap.removeLiquidity(lp2, { issuer, assetName, lq / 4, 0, 0 }, QSWAP_ADDITIONAL_FEE);
            }
        }

        // invariants that must hold for BOTH positions after every operation
        for (int who = 0; who < 2; ++who)
        {
            id acct = (who == 0) ? issuer : lp2;
            SCOPED_TRACE(testing::Message() << "step=" << step << " who=" << who << " op=" << opSel);
            QSWAP::GetPositionAnalytics_output a = qswap.getPositionAnalytics(issuer, assetName, acct);
            QSWAP::GetPositionComposition_output c = qswap.getPositionComposition(issuer, assetName, acct);

            EXPECT_GE(a.entryQu, 0);                 // entry never negative
            EXPECT_GE(a.entryToken, 0);
            EXPECT_TRUE(a.entryTracked == 0 || a.entryTracked == 1);
            EXPECT_GE(a.currentValueQu, 0);          // values never negative
            EXPECT_GE(a.heldValueQu, 0);
            EXPECT_GE(c.positionQuSide, 0);
            EXPECT_GE(c.positionTokenSide, 0);
            EXPECT_EQ(a.netVsHoldQu, a.currentValueQu - a.heldValueQu);   // exact self-consistency
            EXPECT_LE(a.impLossPpm, 0);              // IL in [-100%,0] OR 0 (overflow-skip): never wrapped garbage
            EXPECT_GE(a.impLossPpm, -1000000);
            EXPECT_LE(a.impLossQu, 0);
            if (a.netVsHoldQu > 0) EXPECT_GE(a.netVsHoldTokenSide, 0);   // token mirror tracks QU-side sign
            if (a.netVsHoldQu < 0) EXPECT_LE(a.netVsHoldTokenSide, 0);
        }
    }
}