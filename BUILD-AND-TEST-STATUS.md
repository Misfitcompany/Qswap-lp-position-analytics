# QSWAP LP Position Analytics — build & test status (2026-06-23)

## Bottom line
Reviewed, fixed (F5 legacy guard), documented, integrated into a real QSWAP contract, and **run green:
all 21 `ContractSwap.*` tests PASS** (our 11 + the 10 existing, no regressions), build clean (0 warnings,
0 errors). Our additions also **PASS the official Qubic Contract Verification Tool** (subset compliance).
Per-test breakdown in [`TEST-RESULTS.md`](TEST-RESULTS.md).

## Artifacts
- **Proposal (source of truth):** `C:\Users\alanl\Qubic Devving\Qswap-Proposal\`
  - `README.md` (brief index) + `PROPOSAL.md` (the full proposal), `REVIEW.md` (findings F1–F5), `reference\qswap_position_analytics.h`,
    `CONTRACT-NOTES.md` (grounded QSWAP study), `TEST-RESULTS.md`.
- **Build/test working copy:** `C:\Users\alanl\qsw\`
  - A copy of `core-main-June-23-2026` **at a short path on purpose** — the deep original path
    (242+ chars) tripped the Windows 260-char `MAX_PATH` limit and the MSVC linker (`LNK1104`)
    couldn't open the gtest lib. Short path = fixed.
  - Modified: `src\contracts\Qswap.h` (entry fields, 3 add-sites + F5 guard, proportional remove,
    getters at function indices 9/10), `test\contract_qswap.cpp` (11 new tests).
- **Subset-check artifact:** `reference\qswap_additions_check.h` (our additions extracted into a minimal
  contract). It passed the official Qubic Contract Verification Tool, which was built from a scratch clone
  of `Franziska-Mueller/qubic-contract-verify` (the tool the core CI uses; the scratch was removed in
  cleanup — re-clone per the steps below to re-run).
- **Clean reference (untouched):** `...\Smart Contract Development\core-main-June-23-2026\`.

## Result
- ✅ Contract + tests **compile with zero warnings/errors** against the real June-23 source.
- ✅ **ALL 21 `ContractSwap.*` tests PASS** (our 11 + the 10 existing) — test run ~5.5 min, build ~3.5 min.
- ✅ **Subset compliance PASS** — `contractverify.exe qswap_additions_check.h` → `Contract compliance check PASSED`.

## Rebuild + run (gtest suite)
1. **Build:**
   `cmd /c "\"C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat\" && msbuild C:\Users\alanl\qsw\test\test.vcxproj /p:Configuration=Debug /p:Platform=x64 /m"`
2. **Run:**
   `C:\Users\alanl\qsw\test\x64\Debug\test.exe --gtest_filter=ContractSwap.*`

   Our 11 (the rest are pre-existing QSWAP tests):
   - **Entry:** `PositionAnalytics_EntryTracking`, `_EntryAccumulation`, `_MultiRemove`
   - **Composition:** `PositionComposition_FeeSplit`
   - **Net-vs-hold / IL:** `PositionAnalytics_NetVsHold_and_IL` (up), `_PriceDown_IL` (down),
     `_NetVsHold_Positive` (LP ahead) — net-vs-hold proven in **both** directions
   - **Legacy / robustness:** `PositionAnalytics_F5_LegacyGuard`, `_LegacyReentry`,
     `Position_NonLpAndEmptyQueries`
   - **Property-based:** `PositionAnalytics_InvariantFuzz`

## Rebuild + run (Qubic Contract Verification Tool)
The tool is a C++/CMake program depending on `satya-das/cppparser` (which bundles a Windows `flex`).
No Docker/WSL needed; uses the VS-bundled CMake + MSVC. (The scratch clone was removed in cleanup — start by re-cloning.)
0. Clone the tool: `git clone https://github.com/Franziska-Mueller/qubic-contract-verify.git C:\Users\alanl\qcv`
1. Fetch the dependency (HTTPS, ephemeral so no persistent git config change):
   `cd C:\Users\alanl\qcv && git -c url."https://github.com/".insteadOf="git@github.com:" submodule update --init --recursive`
2. Build CppParser, pointing CMake at the bundled flex:
   `cmake -S deps\CppParser -B deps\CppParser\builds -G "Visual Studio 17 2022" -A x64 -DFLEX="C:/Users/alanl/qcv/deps/CppParser/cppparser/third_party/flex_tp/flex.exe"`
   `cmake --build deps\CppParser\builds --config Release`
3. Build the tool:
   `cmake -S . -B build -G "Visual Studio 17 2022" -A x64 -DBUILD_CONTRACTVERIFY_TESTS:BOOL=OFF -Dcppparser_DIR="C:/Users/alanl/qcv/deps/CppParser/builds"`
   `cmake --build build --config Release`
4. Run on our additions (the file is included in this proposal):
   `build\src\Release\contractverify.exe "C:\Users\alanl\Qubic Devving\Qswap-Proposal\reference\qswap_additions_check.h"`  → `Contract compliance check PASSED`
   (The full `Qswap.h` is checked by the same tool in the PR CI; the local parser can't handle the full
   2,500-line file in reasonable time.)

## Setup notes
- gtest restored with `nuget.exe` (from `core-main-june-3-2026\core-main\test\`) into `qsw\packages\`.
- VS Build Tools 2022 installed (MSVC 14.44, Windows SDK 10.0.26100) — toolchain is good to go.
- VS bundles CMake at `…\BuildTools\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe`.
