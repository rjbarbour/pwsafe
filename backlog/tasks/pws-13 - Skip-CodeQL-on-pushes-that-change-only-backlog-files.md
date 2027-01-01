---
id: PWS-13
title: Skip CodeQL on pushes and pull requests that change only tracker files
status: Ready
assignee:
  - '@grace-hopper'
created_date: '2026-10-08 13:11'
updated_date: '2027-01-01 02:21'
labels: []
dependencies:
  - PWS-03
modified_files:
  - .github/workflows/codeql-analysis.yml
type: chore
ordinal: 13000
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
Pushes to fork `master` and pull requests to `master` that change only tracker files (`backlog/**`, `backlog.config.yml` and `AGENTS.md`) no longer start a CodeQL analysis, so tracker-only commits stop cancelling the analysis already running for the previous code change. `.github/workflows/codeql-analysis.yml` gets a `paths-ignore: ['backlog/**', 'backlog.config.yml', 'AGENTS.md']` filter on its `push` and `pull_request` triggers. A push or pull request that also changes any file outside those tracker paths still runs CodeQL. This path list is the single source that PWS-24's macOS CodeQL job reuses, so the two can't drift apart. This waits until PWS-03 has confirmed the CodeQL baseline on `master`.

Requested by Grace Hopper, relayed by Fred Brooks, 2026-10-08.

Exclusions: fork-only, never part of an upstream pull request; the `schedule` trigger, the analysis steps and the other settings of the `push` and `pull_request` triggers are unchanged; no other workflow changes; no secrets.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [ ] #1 Given the change on fork `master`, when QA reads `.github/workflows/codeql-analysis.yml`, then the `push` and `pull_request` triggers each have `paths-ignore` with `backlog/**`, `backlog.config.yml` and `AGENTS.md`, and apart from those filters the `push` and `pull_request` triggers, the `schedule` trigger and every job step are unchanged
- [ ] #2 Given a push to `master` that changes only tracker files (`backlog/**`, `backlog.config.yml` and `AGENTS.md`), when it lands, then no CodeQL run starts for it and a CodeQL run already in progress on `master` is not cancelled
- [ ] #3 Given a push to `master` or a pull request to `master` that changes at least one file outside `backlog/**`, `backlog.config.yml` and `AGENTS.md`, when the push lands or the pull request is opened or updated, then a CodeQL run starts as before and its uploaded analysis lists a non-zero rule count (an analysis with 0 rules and 0 results is not a real scan)
- [ ] #4 Given the task notes, when QA reads them, then they give the run URLs or commit SHAs for each of the checks in AC 2, AC 3, AC 6 and AC 7
- [ ] #5 Given the pull request for this task, when it is merged, then Fred Brooks and Dennis Ritchie have each recorded a code review, and every automated-check finding on it (CI, CodeQL, the fork quality gate or any other check) has been addressed by disabling or tuning the rule, suppressing it in code within this task's limits, mitigating or fixing it, or recording the residual risk in `backlog/docs/raid-log.md`, and the pull request or task notes say which for each finding
- [ ] #6 Given a pull request to `master` that changes only tracker files (`backlog/**`, `backlog.config.yml` and `AGENTS.md`), when it is opened or updated, then no CodeQL run starts for it
- [ ] #7 Given a push to `master` or a pull request to `master` that changes at least one tracker file (`backlog/**`, `backlog.config.yml` or `AGENTS.md`) and at least one file outside those paths, when the push lands or the pull request is opened or updated, then a CodeQL run starts as before
<!-- AC:END -->

## Implementation Notes

<!-- SECTION:NOTES:BEGIN -->
DoR re-check after standard merge AC: pass. AC 5 is testable (two recorded code reviews, and a stated disposition for each automated-check finding), and it doesn't conflict with AC 1-4 or the paths-ignore-only scope. Any finding is recorded by disposition, and a CodeQL alert by alert number only. Stays in Ready.

2026-10-08 (Fred Brooks): returned from Ready to To Do to keep Ready within the limit of 1 to 3 when PWS-22 was prioritised. Its DoR pass still stands.

2026-10-12 (Fred Brooks, board sync): Ready column had room. Restored to Ready; DoR pass from 2026-10-08 still stands (returned to To Do only for the Ready WIP limit when PWS-22 was prioritised).

Widened to backlog/**, backlog.config.yml and AGENTS.md on pushes and pull requests, per Fred Brooks's ruling of 1 Jan 2027 (shared with PWS-24 AC 5).
<!-- SECTION:NOTES:END -->

## Comments

<!-- COMMENTS:BEGIN -->
author: @fred-brooks
created: 2026-10-08 13:43
---
DoR check 2026-10-08 (Fred Brooks): pass. Outcome, paths-ignore scope, acceptance evidence (including a non-zero rule count on a real scan) and QA route are explicit; PWS-03 is Done; Build commitment (project default).
---
<!-- COMMENTS:END -->
