---
id: PWS-25
title: Prove a hosted macOS runner can drive and evidence PWS-02's Mac checks
status: In Progress
assignee:
  - '@dennis-ritchie'
created_date: '2027-01-01 03:38'
updated_date: '2027-01-01 03:41'
labels:
  - quality
dependencies: []
type: task
ordinal: 25000
---

## Description

<!-- SECTION:DESCRIPTION:BEGIN -->
A time-boxed spike, at most one day of work. Its output is a yes or no with a run log for each check; it builds no production workflow. It's separate from PWS-02 so the feature PR doesn't grow a workflow. It goes in a fork-only workflow guarded by `github.repository == 'rjbarbour/pwsafe'`, with no upstream workflow edits. Dennis Ritchie owns the approach and Edsger Dijkstra QAs the evidence. Requirement relayed by Fred Brooks from Robert Barbour's decision to drop the local Mac run, 1 January 2027.
<!-- SECTION:DESCRIPTION:END -->

## Acceptance Criteria
<!-- AC:BEGIN -->
- [ ] #1 Given a spike workflow run on a GitHub-hosted macOS runner in rjbarbour/pwsafe, when it launches the PWS-02 build, then the run log shows the app launched and a `screencapture` screenshot of it is attached as an artefact
- [ ] #2 (The riskiest check, done first.) Given the app's Preferences with "Use this computer's policy" selected, when the workflow types into the word-count field key by key through System Events (osascript), then the log records the field and bits-line values after each key, for "12abc" typed one key at a time. If this fails, the spike stops and reports "no" with the log before attempting ACs 3 to 6
- [ ] #3 Given the AC 8 cases from Edsger's Linux table at `5cdf25f33` (blank, "abc" and "12abc", each with and without Tab before OK; then 0, 100, -3, +5 and " 7 "), when each is entered and OK is clicked, then the log asserts that the saved count equals the bits-line count at OK
- [ ] #4 Given a run, when preferences are saved, then the log asserts the path of the real cfg file, that both keys are present, that a count of 4 survives an app restart, and that the throwaway safe's checksum is unchanged
- [ ] #5 Given a generated passphrase, when it is copied, then the log asserts that a hash of the pbpaste output equals a hash of the field, and that each word is on the EFF list; then that the clipboard is cleared on minimise and after the timeout, and that the strength meter updates
- [ ] #6 Given the Preferences page list, when a screenshot is taken, then it shows the page icon (AC 6 evidence)
- [ ] #7 Given any run, when its logs and artefacts are inspected, then they contain no generated passphrase or clipboard contents, the password field is masked in every screenshot, each run uses a fresh HOME or an empty preferences domain, the throwaway safe is created inside the job, and no `*.psafe3` is committed
- [ ] #8 Given the spike ends, when the task notes are read, then they record a yes or no for each of ACs 1 to 6 with the run URL, and, if GUI driving failed, state that PWS-02 AC 8's macOS cases fall back to a unit test plus screenshots, with the gap as residual risk
- [ ] #9 Given the pull request for this task, when it is merged, then Fred Brooks and Dennis Ritchie have each recorded a code review, and every automated-check finding on it (CI, CodeQL, the fork quality gate or any other check) has been addressed by disabling or tuning the rule, suppressing it in code within this task's limits, mitigating or fixing it, or recording the residual risk in `backlog/docs/raid-log.md`, and the pull request or task notes say which for each finding
<!-- AC:END -->
