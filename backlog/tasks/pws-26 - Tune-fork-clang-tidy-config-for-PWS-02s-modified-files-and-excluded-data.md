---
id: PWS-26
title: Scope fork clang-tidy exceptions for PWS-02 test and data files
status: Review
assignee:
  - '@grace-hopper'
created_date: '2027-01-01 05:25'
updated_date: '2027-01-01 05:30'
labels:
  - quality
dependencies: []
references:
  - PWS-02
  - R-21
type: chore
ordinal: 26000
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
PR #2's first run of the fork's full clang-tidy gate (see R-21) reported 70 findings, all on files PR #2 adds. Under Robert's ruling that clean-code rules apply to files a PR adds, 55 are fixed in code in PR #2. This task covers the 15 that are genuine exceptions, all as fork-only config under `tools/quality/`. Every change is scoped to a path or a single rule, and nothing is turned off across the whole repo. No source code changes, no NOLINT comments, nothing under `src/`, no upstream workflow edits, and a separate branch and PR from PR #2. Intended for Grace Hopper. Rulings by Fred Brooks on 1 January 2027, with input from Barbara Liskov, Dennis Ritchie and Edsger Dijkstra. Source split: quality run https://github.com/rjbarbour/pwsafe/actions/runs/53092634536 at `868dc081a`.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [ ] #1 Given test code under `src/test/`, when the gate runs, then `readability-magic-numbers` and `readability-function-cognitive-complexity` are not reported for files under `src/test/`, and both rules are still reported for new production code outside `src/test/`. The reason, recorded in the config or the task notes: literal inputs keep tests readable against the ACs, and splitting tests into helpers risks a fatal assert that only returns from the helper, so a failing test could still pass.
- [ ] #2 Given the C++14 floor set by the upstream Visual Studio projects, when the gate runs, then `modernize-use-std-numbers` (which needs C++20) is turned off, and no other `modernize` rule is turned off by this task.
- [ ] #3 Given `src/core/EffLongWordlist.cpp` is data checked against the EFF list's hash and its 7,776 words, when the gate runs, then that file alone is excluded from clang-tidy, and the file is unchanged.
- [ ] #4 Given this config and PR #2's code-fix commit are both on their branches, when the gate runs on PR #2, then it reports no clang-tidy findings, and the run URL is recorded in this task's notes.
- [ ] #5 Given the change is merged, when the gate is re-run on every PR open at that time, including PR #2, then each run's URL and result are recorded in this task's notes, in line with R-21.
- [ ] #6 Given this task's branch, when its diff is inspected, then it changes only files under `tools/quality/`, with no changes under `src/`, no NOLINT comments, and no rule turned off for the whole repo beyond AC 2's single rule.
- [ ] #7 Given the pull request for this task, when it is merged, then Fred Brooks and Dennis Ritchie have each recorded a code review, and every automated-check finding on it (CI, CodeQL, the fork quality gate or any other check) has been addressed by disabling or tuning the rule, suppressing it in code within this task's limits, mitigating or fixing it, or recording the residual risk in `backlog/docs/raid-log.md`, and the pull request or task notes say which for each finding
<!-- AC:END -->

## Implementation Notes

<!-- SECTION:NOTES:BEGIN -->
2027-01-01 05:27 GMT, Fred Brooks: Definition of Ready confirmed (DoR v1.3): outcome, boundaries and seven testable ACs, including the standard merge AC; no open questions; no dependencies. It's on PWS-02's path to merge, so it goes straight to In Progress for Grace Hopper, who has nothing else in progress. Branch `codex/PWS-26-scope-clang-tidy-exceptions`.

2027-01-01 GMT, Grace Hopper: PR #9 (https://github.com/rjbarbour/pwsafe/pull/9) opened at 81a8535e0. It changes only tools/quality/ (clang_tidy_gate.py, clang-tidy-new-files.yaml, README.md). AC 1, 2 and 3 are implemented. Local check with clang-tidy 18.1.8 on a three-file fixture: the word-list file was not analysed, the src/test file passed and the src/core file failed on readability-magic-numbers. AC 4: PR #2's checks run master's config, so the combined result is available only after PR #9 merges and PR #2 is re-run, unless Fred wants it shown first on a throwaway branch. AC 5 follows merge.

2027-01-01 05:30 GMT (Fred Brooks, board sync): moved In Progress to Review. PR #9 is open at head 01177e1f6ad59d1e62bac3e6b74097baeb39151b. Checks on that head were still running when this status was set, so this move records only that the pull request is open. Reviews, QA and merge are still outstanding.
<!-- SECTION:NOTES:END -->
