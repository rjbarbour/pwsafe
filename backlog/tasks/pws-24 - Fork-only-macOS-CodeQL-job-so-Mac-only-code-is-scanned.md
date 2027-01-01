---
id: PWS-24
title: Fork-only macOS CodeQL job so Mac-only code is scanned
status: To Do
assignee: []
created_date: '2027-01-01 02:20'
labels:
  - quality
dependencies:
  - PWS-06
  - PWS-13
type: chore
ordinal: 24000
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
Robert Barbour wants CodeQL to cover the macOS code. Today `.github/workflows/codeql-analysis.yml` builds and analyses only on Linux, so `src/os/mac` and the Cocoa/wx Mac code are never scanned. Add a fork-only macOS CodeQL job for `cpp` with a manual build, using the `security-and-quality` suite to match PWS-06. It runs on pull requests to `master` and on the weekly schedule only, not on every push. It is guarded so that it runs only in rjbarbour/pwsafe, and it leaves upstream's workflow files untouched: it lives in a new fork-only workflow file, like `fork-quality.yml`. Depends on PWS-06 merging.

Requirement relayed by Fred Brooks from Robert Barbour, 1 January 2027. Exclusions: fork-only, never part of an upstream pull request; no alert file, line or rule details in the task, the pull request or the board; no secrets.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [ ] #1 Given a pull request to `master` or the weekly schedule in rjbarbour/pwsafe, when the workflow triggers, then a macOS CodeQL job builds the C++ code with a manual build step and analyses it with the `security-and-quality` query suite, the same suite PWS-06 sets for Linux
- [ ] #2 Given the same workflow in any other repository, such as upstream pwsafe/pwsafe or another fork, when any trigger fires, then the macOS job does not run, because the job is guarded by `github.repository == 'rjbarbour/pwsafe'`
- [ ] #3 Given a push to `master` that is not a pull request or the weekly schedule, when it lands, then the macOS CodeQL job does not run
- [ ] #4 Given the job has run on `master`, when code scanning is viewed for rjbarbour/pwsafe, then the analysis includes files that are built only on macOS (for example under `src/os/mac`), shown by at least one such file appearing among the scanned files or alerts under a macOS category separate from the Linux analysis; the task, pull request and board record no alert file, line or rule details
- [ ] #5 Given a pull request or push that changes only tracker files (`backlog/**`, `backlog.config.yml`, `AGENTS.md`), when it is opened or lands, then the macOS CodeQL job does not run, using the same path filter as PWS-13
- [ ] #6 Given the change is merged, when the diff is reviewed, then no upstream workflow file under `.github/workflows` (including `codeql-analysis.yml`, `macos-latest.yml` and `macos-cmake-latest.yml`) is modified; the job lives in a new fork-only workflow file
- [ ] #7 Given the job has run at least once on a pull request, when `backlog/docs/raid-log.md` is read, then R-19 (the macOS runner job cancelled on PR #8 while waiting for capacity) records the extra macOS runner minutes per run from that run, and the estimated weekly total from pull-request and schedule runs, without changing what R-19 already records
- [ ] #8 Given the pull request for this task, when it is merged, then Fred Brooks and Dennis Ritchie have each recorded a code review, and every automated-check finding on it (CI, CodeQL, the fork quality gate or any other check) has been addressed by disabling or tuning the rule, suppressing it in code within this task's limits, mitigating or fixing it, or recording the residual risk in `backlog/docs/raid-log.md`, and the pull request or task notes say which for each finding
<!-- AC:END -->

## Implementation Notes

<!-- SECTION:NOTES:BEGIN -->
The tracker-only skip and PWS-13 should share one path list, not keep two copies that can drift apart. The technical approach is Barbara Liskov's and Dennis Ritchie's call.
<!-- SECTION:NOTES:END -->
