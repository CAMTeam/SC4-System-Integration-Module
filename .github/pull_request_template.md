## What this PR does

<!-- One change per PR. One or two sentences: the feature, fix or behaviour, and why. -->

## AI disclosure

<!-- Check exactly one box. An AI agent always checks the first one; only a human may change it. -->

- [ ] Created autonomously by AI, not reviewed by a human
- [ ] Created by AI, tested and reviewed by a human
- [ ] Created by a human, tested and validated by AI
- [ ] Created by a human with no AI input

### Where AI was used and why

<!-- Required unless you checked "no AI input". Which tool or model, for which part, and why.
     Example: "Claude read the disassembly of 0x006E92A0 and wrote PortUpgradeFix.cpp; the human chose the fix
     and tested it in game." -->

## Game code touched

<!-- Addresses, classes and vtable slots, each with its source (gzcom-dll, Decomp, disasm, Ghidra) and confidence
     (verified, probable, hypothesis). Write "None" if the PR does not touch game code. -->

## Data touched

<!-- IDs (Type, Group, Instance) and values added or changed, with their source; for a replaced game entry, which
     original and from which file; languages updated; linked PRs in other repositories. Write "None" if none. -->

## Tests

<!-- Tests added and their result; differential test result (calls compared, differences) for any replaced
     game function. -->

## In-game test

<!-- Exact steps (city, tool, what to look at in SC4SIM.log) and expected result.
     Say whether a human ran them, or "Not yet tested in game". -->

## Adversarial review

<!-- Mandatory. Who or what reviewed the diff (a second agent, a fresh session, a person), what it found, and what
     was done about each finding. -->

## What blocked or misled you

<!-- Missing interfaces, wrong headers, misleading sources, rules in AGENTS.md that turned out wrong. "Nothing" is
     fine. -->

## Checklist

- [ ] The PR builds (`Build` check green)
- [ ] Tests added or updated, and green (`Tests` check)
- [ ] `src/version.h`, the changelog in `src/SimDllDirector.cpp`, `README.md`, `docs/README.it.md` and the feature's
      `docs/` page updated, if a feature changed
- [ ] No `.dat` committed; data changes made in the `tools/` scripts or their inputs
