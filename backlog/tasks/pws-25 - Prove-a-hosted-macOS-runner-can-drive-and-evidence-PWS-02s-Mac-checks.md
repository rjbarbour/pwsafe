---
id: PWS-25
title: Prove a hosted macOS runner can drive and evidence PWS-02's Mac checks
status: Done
assignee:
  - '@dennis-ritchie'
created_date: '2027-01-01 03:38'
updated_date: '2027-01-01 04:42'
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
- [x] #7 Given any run, when its logs and artefacts are inspected, then they contain no generated passphrase or clipboard contents, the password field is masked in every screenshot, each run uses a fresh HOME or an empty preferences domain, the throwaway safe is created inside the job, and no `*.psafe3` is committed
- [x] #8 Given the spike ends, when the task notes are read, then they record a yes or no for each of ACs 1 to 6 with the run URL, and, if GUI driving failed, state that PWS-02 AC 8's macOS cases fall back to a unit test plus screenshots, with the gap as residual risk
- [x] #9 Given the spike workflow file on `codex/PWS-25-macos-evidence-spike`, when it is about to make its first run that types into the app, then Fred Brooks has reviewed the file for secrets hygiene (no passphrase or clipboard contents logged or uploaded, password field masked, a fresh HOME, a throwaway safe created in the job) and Grace Hopper has read it, and the task notes record both
- [x] #10 Given AC 8's yes or no is recorded in the task notes, when the spike ends, then the `codex/PWS-25-macos-evidence-spike` branch is deleted and nothing from it is merged; if the answer is yes, the real evidence workflow is tracked as a separate new task carrying the standard merge AC
<!-- AC:END -->

## Implementation Notes

<!-- SECTION:NOTES:BEGIN -->
AC 9 (standard merge AC) replaced by ACs 9-10 (pre-run review; branch deleted, nothing merged) per Fred Brooks, 1 Jan 2027, because the spike never merges.

2027-01-01 03:50 GMT (Fred Brooks), AC 9 secrets-hygiene review of the spike workflow at local commit f4b4f0fa0: passed. Checked that the throwaway master password is generated in-job under set +x and masked at once, reaches the script only through the SPIKE_MASTER environment variable (never argv or the log), and is typed only into fields confirmed as AXSecureTextField; that no Generate press means no passphrase exists; that the clipboard check logs hashes only; that the upload is an explicit list of two PNGs and the log, kept 7 days; that the safe lives outside the evidence folder and is deleted in an always() step; that actions are pinned by commit SHA; that permissions are contents read and actions read; and that the job is guarded to rjbarbour/pwsafe and triggers only on pushes to its own branch. Non-blocking suggestion: move the *.psafe3 check before the upload step. Grace Hopper's read is still to be recorded.

2027-01-01 03:49 GMT, Grace Hopper (platform read, AC 9): read fork-macos-evidence-spike.yml at f4b4f0fa0 and the delta to 68793393a. Pass, no blockers. Fork-only guard; push trigger on the spike branch only; permissions contents: read and actions: read (needed for the cross-run artefact download); 20-minute job cap with per-step timeouts; the three actions are SHA-pinned to the fork-quality.yml pins; no upstream workflow touched; no secret beyond github.token. The throwaway master password is masked before use, typed only into a secure field, never logged or put on a command line, and unset at cleanup; the logged field value is restricted to [0-9abc]; evidence retention is 7 days. Changes taken at 68793393a (diff checked: those two only): runs-on macos-15 (macos-latest arm64 jobs were not acquired by a hosted runner twice on 2027-01-01, while macos-15 ran, and it matches PR #2's dmg build image); and, with Fred Brooks's review, the safe is deleted and the *.psafe3 check runs before Upload evidence, which now runs only if that check passes. Known gap accepted by Dennis Ritchie: the TextEdit fallback screenshot cannot run, because it is gated on the System Events step succeeding, which cannot happen without the dmg; it does not affect the yes/no. Run before PR #2's dmg artefact expires (2027-01-06 18:26 UTC). After the push, Grace cancels the upstream push-workflow runs on the spike SHA so only the spike job takes a macOS slot.

Spike workflow pushed at 68793393a (reviewed by Fred d94323d5c, which stands for this SHA; Grace read bc0d10447); run https://github.com/rjbarbour/pwsafe/actions/runs/53084599203: failure

Launch fix 1f93573d2 (dmg EULA: UDTO convert; Grace read the delta, Fred: no re-review needed, launch-step only); run https://github.com/rjbarbour/pwsafe/actions/runs/53086625623: failure

Run 3 at c5166d389 (save panel by structure; Grace read the delta): https://github.com/rjbarbour/pwsafe/actions/runs/53087347425: failure

Input to AC 4 (the evidence workflow), from runs 2–3: the app writes ~/Library/Preferences/org.pwsafe.pwsafe.plist (domain org.pwsafe.pwsafe) regardless of HOME. The evidence run must `defaults delete org.pwsafe.pwsafe` at start and in always(), assert both UseLocalPassphrasePolicy and PassphraseWordCount in pwsafe.cfg under the fresh HOME, and assert by key name only (defaults read, no values logged) that neither key is in the plist; if they are, it goes back to Barbara as an Option A design issue.

Run 4 at 4e885bdc9 (listbook navigation; Grace read the delta; EM: last attempt on this path): https://github.com/rjbarbour/pwsafe/actions/runs/53088104445: failure

Run 4b at d99ea6cc3 (window chosen by appearance after Options...; EM terms at 04:29; Grace read; last run): https://github.com/rjbarbour/pwsafe/actions/runs/53088839761: failure

AC 2: No within the time-box. Five runs didn't reach the key-by-key probe. Runs 1, 2, 4 and 4b stopped on harness defects. In run 4b, the before/after window comparison returned nothing, and the fallback chose the main safe window although the screenshot shows Options in front. Run 3 found no 'Password Generation' label in any window's accessibility tree. Run 4b's screenshot shows the page choices as a horizontal icon strip, not a list. Whether the Options page labels are exposed to accessibility stays unestablished, and keyboard navigation of the Options dialog was never observed. This is a no for this harness within the time-box, not evidence that the Options dialog cannot be driven on a hosted runner. (wording agreed by Edsger Dijkstra, QA, and Fred Brooks, EM, 2027-01-01)

AC 8 results: AC 1 yes (https://github.com/rjbarbour/pwsafe/actions/runs/53088839761): Password Safe launched and a screencapture screenshot of it, 02-prefs-navigate-miss.png, was uploaded.

AC 8 results: AC 2 no (https://github.com/rjbarbour/pwsafe/actions/runs/53088839761): the key-by-key 12abc probe was not reached; see the AC 2 result above.

AC 8 results: AC 3 no (https://github.com/rjbarbour/pwsafe/actions/runs/53088839761): not attempted because AC 2 failed.

AC 8 results: AC 4 no (https://github.com/rjbarbour/pwsafe/actions/runs/53088839761): preferences saving and persistence were not asserted because AC 2 failed.

AC 8 results: AC 5 no (https://github.com/rjbarbour/pwsafe/actions/runs/53088839761): passphrase generation, clipboard and strength-meter checks were not attempted because AC 2 failed; the spike's clipboard round-trip check was also skipped.

AC 8 results: AC 6 yes (https://github.com/rjbarbour/pwsafe/actions/runs/53088839761): the uploaded screenshot shows the Options page icons.

Evidence summary: run 1 failed to attach the dmg and did not launch Password Safe (https://github.com/rjbarbour/pwsafe/actions/runs/53084599203). Password Safe launched with a fresh HOME and System Events was accessible in runs 2, 3, 4 and 4b (https://github.com/rjbarbour/pwsafe/actions/runs/53086625623, https://github.com/rjbarbour/pwsafe/actions/runs/53087347425, https://github.com/rjbarbour/pwsafe/actions/runs/53088104445, https://github.com/rjbarbour/pwsafe/actions/runs/53088839761). Creating, saving and unlocking the throwaway safe succeeded in runs 3, 4 and 4b. No run navigated to Password Generation, and no run reached the key-by-key probe.

Outcome: NO. Fred Brooks ruled there will be no fifth approach and no follow-on task. PWS-02 AC 8 takes its written fallback: its macOS cases fall back to a unit test plus screenshots. Residual risk: driving the Options dialog key by key on a hosted macOS runner was not demonstrated (https://github.com/rjbarbour/pwsafe/actions/runs/53088839761).

AC 10: Spike branch codex/PWS-25-macos-evidence-spike deleted at 2027-01-01 04:35 GMT; last head d99ea6cc3; nothing merged.

AC 7 hygiene, rechecked against the downloaded job logs and artefacts: run 1 https://github.com/rjbarbour/pwsafe/actions/runs/53084599203; run 2 https://github.com/rjbarbour/pwsafe/actions/runs/53086625623; run 3 https://github.com/rjbarbour/pwsafe/actions/runs/53087347425; run 4 https://github.com/rjbarbour/pwsafe/actions/runs/53088104445; run 4b https://github.com/rjbarbour/pwsafe/actions/runs/53088839761. All five runs created a fresh HOME; no generated passphrase or clipboard contents were found in any run's logs or downloaded artefacts, and none of those artefacts contains a *.psafe3 file (each job also logged that the evidence directory had no *.psafe3 file). Run 1: the app did not launch; no screenshot, no safe created. Run 2: no screenshot, and no completed safe creation (stopped at the save dialog before setting a password). Runs 3, 4 and 4b: a throwaway safe was created and unlocked inside the job. Runs 3 and 4: no screenshot. Run 4b: the only screenshot, which shows the Options dialog and no password field. The workflow source printed in each job log includes the password-masking command; no runtime masked-password marker appears in the logs, and only runs 3, 4 and 4b logged that the secure password-entry phase passed. The runner's real ~/Library/Preferences also contained org.pwsafe.pwsafe.plist in runs 2, 3, 4 and 4b, so a fresh HOME did not isolate that domain.

2027-01-01 04:42 GMT, Fred Brooks (Done check, DoD v1.1): accepted. The spike answered its question: AC 2 is a recorded NO with evidence; ACs 1 to 6 each have a yes or no with a run URL (AC 8); hygiene is recorded for all five runs (AC 7, `34a42135a`); the pre-run review and platform read are recorded (AC 9); the branch is deleted with nothing merged (AC 10). ACs 1 to 6 are answers, not deliverables, so they stay unticked where the answer was no. Residual risk is carried in R-20 and in test-strategy §8 (`73d7a5443`). No follow-on task, by ruling.
<!-- SECTION:NOTES:END -->
