# QSWAP — LP Position Analytics

A proposal for the Qubic core team to add **per‑position fee split, impermanent loss, and net‑vs‑hold**
to the QSWAP contract (index 13) — so any client can read an LP's true cost basis and IL straight from
chain, instead of reconstructing it off‑chain (which isn't reliably possible today). Motivated by the
[Den of Misfits LP & NFT tracker](https://denofmisfits.com/impermanence).

**Status:** DRAFT · not submitted · purely additive (**+224 lines, 0 removed**) · **21/21 tests pass** ·
**passes the official Qubic Contract Verification Tool**.

## Contents

| Document | What's in it |
|---|---|
| 📋 [**The proposal →**](PROPOSAL.md) | The full write‑up: the two additions, the design, Options A/B, edge cases, and open questions for the core team |
| 📄 [Reference implementation](reference/qswap_position_analytics.h) | Annotated `.h`, reconciled line‑by‑line against the live QSWAP source |
| 🔎 [Review findings](REVIEW.md) | F1–F5, including the F5 legacy‑position fix |
| 🧪 [Test results](TEST-RESULTS.md) | 21/21 ContractSwap tests + subset‑compliance PASS, with the full breakdown |
| 🏗️ [Build & repro](BUILD-AND-TEST-STATUS.md) | How to rebuild the test suite and the verification tool |
| 📝 [Contract notes](CONTRACT-NOTES.md) | Grounded study of the QSWAP internals |
| 📦 [Submission package](submission/SUBMISSION.md) | The two changed files + diff, and how to open the PR |

## The ask, in one line

Add `entryQu` / `entryToken` (2× `sint64`) per LP position, plus two read‑only getters at function
indices **9** and **10** — `GetPositionComposition` (fee split) and `GetPositionAnalytics` (IL +
net‑vs‑hold) — returning finished numbers any client can read. Full case in **[PROPOSAL.md](PROPOSAL.md)**.
