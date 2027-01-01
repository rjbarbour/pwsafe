---
id: PWS-26
title: Tune fork clang-tidy config for PWS-02's modified files and excluded data
status: To Do
assignee: []
created_date: '2027-01-01 05:25'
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
PR #2's first run of the fork's full clang-tidy gate (see R-21 in `backlog/docs/raid-log.md`) reported 70 findings on code already in PR #2. Findings on files PR #2 adds are fixed in PR #2 itself. This task tunes the fork-only config for the rest (`tools/quality/clang-tidy-gate.yaml` and `tools/quality/clang-tidy-new-files.yaml`, run by `tools/quality/clang_tidy_gate.py`), with all changes under `tools/quality/` only. It is related to PWS-02 (PR #2). Intended for Grace Hopper.

Requested by Fred Brooks on 1 January 2027, with Barbara Liskov's C++14 limit.

Exclusions: no source code changes; no NOLINT comments; nothing under `src/`; no upstream workflow edits; a separate branch and pull request from PR #2; tracker files never go into an upstream pull request; fork-only; no secrets.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [ ] #1 Given the list of clang-tidy findings on PR #2 that fall on files PR #2 modifies but doesn't add, as sorted by Dennis Ritchie and recorded in this task's notes or on the PR, when the gate runs on PR #2 with this task's config, then none of those findings is reported, and each is suppressed by a rule change in `tools/quality/` that is listed in this task's notes with its reason
- [ ] #2 Given the upstream Visual Studio projects build as C++14, when a clang-tidy `modernize` rule's fix would need C++17 (for example `std::string_view`, nested namespace definitions, `if` with an initialiser, `[[nodiscard]]`, structured bindings), then that rule is turned off in the fork-only config under `tools/quality/`, and the notes list each rule turned off
- [ ] #3 Given `src/core/EffLongWordlist.cpp` is data checked against the EFF list's hash and its 7,776 words, when the gate runs, then that file is excluded from clang-tidy in `tools/quality/`, and the file itself is unchanged
- [ ] #4 Given the change is merged, when the gate is re-run on every PR open at that time, including PR #2, then each run's URL and result are recorded in this task's notes, in line with R-21
- [ ] #5 Given the branch for this task, when its diff is inspected, then it changes only files under `tools/quality/` (plus its own tracker file), with no changes under `src/` and no NOLINT comments added anywhere
- [ ] #6 Given rules are added or turned off, when the gate runs on a PR that adds a new file, then clang-tidy still runs on that new file with the remaining rules (the tuning doesn't switch the gate off for new code)
- [ ] #7 Given the pull request for this task, when it is merged, then Fred Brooks and Dennis Ritchie have each recorded a code review, and every automated-check finding on it (CI, CodeQL, the fork quality gate or any other check) has been addressed by disabling or tuning the rule, suppressing it in code within this task's limits, mitigating or fixing it, or recording the residual risk in `backlog/docs/raid-log.md`, and the pull request or task notes say which for each finding
<!-- AC:END -->
