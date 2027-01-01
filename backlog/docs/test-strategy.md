---
id: doc-02
title: Test strategy
type: other
created_date: '2026-10-08'
---

# Test strategy: rjbarbour/pwsafe fork

**Status: draft.** Awaiting Robert Barbour's approval (PWS-22 AC 14). Open points: Grace Hopper owns the coverage runner and compiler (AC 3; the move lands in PWS-23 once she confirms); Robert Barbour owns the open questions in §11.

This revision follows Robert Barbour's review of 8 October 2026 and supersedes the version last reviewed at `81644c9dd`. Everything in it is proposed for his approval; nothing here is approved until he approves the document.

This is the fork's test policy for implementers, reviewers and QA. New code under the measured tree must meet 100% line, branch and condition coverage, with parameter and boundary tests, unit tests, automated UAT, and light integration tests only around key interfaces. There is no obligation to raise coverage of existing code. Gates that enforce the bar are implemented elsewhere (PWS-07, PWS-18, PWS-23); this document defines the policy only.

## 1. Test pyramid

```mermaid
flowchart TB
  mac["Mac acceptance run<br/>hosted macOS runner"]
  gui["GUI checks<br/>Linux/GTK AT-SPI harness (secondary)"]
  integ["Light integration tests<br/>inside coretest"]
  unit["coretest unit tests<br/>GoogleTest in src/test"]
  mac --> gui --> integ --> unit
```

| Level | What belongs here | Who / what runs it | Platforms |
|---|---|---|---|
| Unit (coretest) | Pure logic, policies, prefs behaviour, fail-closed paths, parameter and boundary cases | `coretest` (GoogleTest under `src/test`), via `ctest -R Coretests` or the `coretest` binary | Linux (CMake in `cmake-build.yml`; coverage in fork-only `fork-quality.yml`); Windows (MSVC CMake in `cmake-build.yml`); macOS (`macos-latest.yml`, `macos-cmake-latest.yml`) |
| Light integration | Wiring across a small number of already-tested units (see §7) | Same `coretest` run as unit tests | Same as unit |
| GUI checks | Dialog behaviour and dialog→core wiring, traced to a task's acceptance criteria | Secondary Linux QA harness, currently at `/workspace/qa-dialog-check` (**off-repo**, RAID R-12), to move to fork-only `tools/qa/` (AT-SPI / pyatspi under Xvfb; fresh scratch home per run so `pwsafe.cfg` starts at first run). Proposed Mac UI tests depend on the spike in §8 | Linux/GTK; macOS if the spike succeeds |
| Mac acceptance run | User-visible UI and platform-native behaviour before merge | Fork-only workflow on a GitHub-hosted macOS runner, evidence attached to the pull request (§8) | macOS only |

### Tests and CI today

Fork `master` has 126 coretest tests; PR #2 (`19a7302f4`) has 147. There are 20 CLI tests. Upstream has no UI or integration test suite; light integration tests run inside coretest (§7). The Linux baseline for core line coverage is 39.4% (Grace Hopper's baseline at `f24fd88`). No existing code has to raise that figure (§10).

Workflow files were checked at fork master `7003b676e`.

| Workflow | Triggers | Runner and work |
|---|---|---|
| `cmake-build.yml` | Every push and pull request; concurrency group cancels superseded runs | `windows-latest`: MSVC, builds the MFC GUI, compiles `src/os/windows` and runs coretest. `ubuntu-latest`: wxWidgets 3.2.4. `ubuntu-22.04`: wxWidgets 3.0.5. Both Linux jobs build and test. The macOS entry is commented out |
| `macos-latest.yml` (`mac-pwsafe`) | Every push, pull requests to master, and manual runs; no concurrency group | `macos-15`, wxWidgets 3.2.10: builds the GUI and tests with xcodebuild, runs coretest and `pwsafe-cli-test`, and produces a universal dmg (arm64 and x86_64) |
| `macos-cmake-latest.yml` | Pushes to master, pull requests to master, and manual runs; no concurrency group | `macos-latest` (the `macos-26-arm64` image in October 2026), wxWidgets 3.2.10: configures with CMake, builds with xcodebuild, runs `ctest` and produces a dmg |
| `fork-quality.yml` (fork-only; PWS-05 and PWS-07 merged) | Pushes to master, pull requests to master, and manual runs; concurrency group | Linux gcovr 8.6 coverage of coretest only. The quality job runs on pull requests: clang-tidy, cppcheck, lizard, CRAP, changed-line coverage and layering |

PR #2 edits Visual Studio, CodeBlocks and Makefile build files that no CI job builds (§11). Neither macOS workflow measures coverage today.

Most new behaviour is proved at the bottom. GUI checks confirm the dialogs wire to that behaviour. The Mac acceptance run covers what Linux cannot see.

## 2. New-code coverage bar

**Bar:** 100% line, branch and condition coverage of new code.

**New code:** the lines a pull request adds or changes against its merge base (whole new files, plus changed lines in existing files).

**Measured tree:** code that coretest instruments — `src/core`, `src/os/unix`, and the shared files directly under `src/os` (for example `file.h`, `typedefs.h`). `tools/quality/coverage.sh` already filters on all of `src/os/` (and `src/core/`); vendored `src/core/pugixml` and `src/core/crypto/external` are excluded. See §5 for files that are not measured. The planned Mac coverage merge adds line and branch data for the Mac build of the core and for `src/os/mac` (§9).

### How each metric is measured

| Metric | Tool and command | Report field / note |
|---|---|---|
| Line | gcovr 8.6 via `tools/quality/coverage.sh` (`--json`, Cobertura, text summary); changed-line line hits may also be checked with diff-cover | gcovr JSON per-line `count` |
| Branch | same gcovr run, with `--exclude-throw-branches` and `--exclude-unreachable-branches` (see §4) | gcovr JSON per-line `branches` |
| Condition | same gcovr run after a GCC 14+ build with `-fcondition-coverage` | gcovr JSON per-line `conditions` (`conditionno`, `count`, `covered`, `not_covered_false`, `not_covered_true`); gcovr passes `gcov --conditions` when the gcov tool supports it ([gcovr 8.6 JSON output](https://gcovr.com/en/8.6/output/json.html); [gcovr FAQ — gcov options](https://gcovr.com/en/stable/faq.html)) |

diff-cover can enforce changed-line **line** coverage only. **PWS-07** owns the line-coverage gate on changed lines (`gate_changed.py`, and may use diff-cover). **PWS-23** owns branch coverage on changed lines, condition coverage once the PWS-23 runner puts condition data in the report, and the reviewed exemption file under `tools/quality/` (it extends `gate_changed.py` from PWS-07 for those checks).

### Runner and compiler (open point — Grace Hopper)

Condition coverage needs **GCC 14 or later** (`-fcondition-coverage`). The current coverage job in `.github/workflows/fork-quality.yml` runs on `ubuntu-latest` (today ubuntu-24.04) with **GCC 13** (configure log of run 37787860322 shows GNU 13.3.0).

Grace Hopper's recommendation (2026-10-08): move the coverage job to the **`ubuntu-26.04`** runner (GCC 15.2), add `-fcondition-coverage`, use a gcovr that reports conditions, and re-take the coverage baseline once after the move. That move is part of **PWS-23** once she confirms. Until she confirms the runner and compiler, this remains an **open point owned by Grace Hopper**.

## 3. Boundary and parameter policy

Every new function with a numeric or enumerated input is tested at each boundary and just outside it, and with a parameterised test over each equivalence class.

**Worked example — PWS-02 word-count clamp.** Limits `kMinPassphraseWords` and `kMaxPassphraseWords` are defined once in `Passphrase.h`. Both the `PWSprefs` preference table and the core clamp `ClampPassphraseWords` use those constants. Tests derive the boundary cases (min−1, min, max, max+1) from the constants; `PWSprefsTest` asserts that the preference table's min and max equal them. For the current 1..99 range that is 0, 1, 99 and 100, plus a parameterised sweep of below / in / above range.

For an enumerated input: every defined value, plus one invalid value.

## 4. Branch exclusions in the coverage report

The branch measure uses gcovr's:

- `--exclude-throw-branches`
- `--exclude-unreachable-branches`

**Why:** those are compiler-generated exception and unreachable branches that cannot be exercised meaningfully from tests. Without them the 100% branch figure is noise.

Condition coverage is not affected by these options. gcovr does not report how many branches it excluded, and throw and unreachable branches excluded by flags leave no trace in its report. The coverage job therefore computes and prints the count of each (§11, "Throw / unreachable branch exclusions"), so every report means the same thing.

**Coverage exemptions.** Beyond the vendored-directory filters in §2, these two flags and the exemptions below, no other coverage exclusions are used. At the architect's request, the default mechanism remains a fork-only, reviewed exemption file under `tools/quality/` (**PWS-23**). Files under `src/` go into the upstream pull request, so in-code coverage markers there would be changes for upstream maintainers to accept. The exemption file does not require edits to `src/`.

- Each entry names the file, the line range or function, and the reason. Entries change only in a reviewed pull request.
- Exemptions are only for judgement calls in modified measured files — never a standing list of UI files.
- The fork's coverage runs pass the entries to gcovr through fork-only options, such as `--exclude-lines-by-pattern` or line filters. Each exclusion applies only to the named file and location: gcovr's pattern options match text independently of file names, so they are not used where they would exclude code elsewhere.
- The gate fails an entry with no reason, an entry outside the measured tree, or an entry pointing to lines that no longer exist.
- Each coverage report has a generated appendix listing every exemption (file, location and reason), plus the counts of throw branches and unreachable branches excluded by flags. The headline for new measured code still reads 100%, and every exception is visible.

Today, gcovr 8.6 flags lines excluded by in-code markers in its JSON (`gcovr/excluded`) but does not record the reason, and its text report silently shows 100%. `tools/quality/coverage.sh` does not pass `--no-markers`. There are no coverage-exclusion markers in `src` today. Until Robert decides otherwise, the planned Linux and Mac coverage runs will use `--no-markers`, so only entries in the exemption file exempt code from the coverage bar. Whether any in-code marker should ever be allowed is an open question (§11).

## 5. What the coverage bar does and does not measure

The 100% bar applies only to the measured tree in §2.

**Not measured.** As Grace Hopper and Barbara Liskov agreed, the coverage report labels `src/ui` and every other unmeasured area as not measured, and lists such changed files rather than leaving them out silently:

| Path | Label in the report |
|---|---|
| `src/ui` | not measured (GUI or platform wiring, reviewed by hand) |
| `src/os/mac` | not measured (GUI or platform wiring, reviewed by hand). After the Mac coverage merge, the report also shows its line and branch coverage as supplementary data (§9) |
| `src/os/windows` | not measured (platform wiring, reviewed by hand; built and tested by the Windows job in `cmake-build.yml`, but that job measures no coverage) |
| Vendored `src/core/pugixml` and `src/core/crypto/external`, and other areas outside the measured tree | not measured, with the reason |

The strategy must not be read as if GUI or platform code meets the 100% bar. Merging Mac data must preserve the Linux condition data; no file is counted as meeting the 100% bar on Mac line and branch data alone.

**Missing-file rule.** A changed measured `.c` or `.cpp` file (under `src/core`, `src/os/unix` or directly under `src/os`) that is missing from the coverage report fails the gate. A changed measured `.h` that is missing is listed as "not in coverage report: no executable code, confirm in review", and both code reviewers (Fred Brooks and Dennis Ritchie) confirm that its new or changed lines add only declarations, constants and trivial accessors. A header whose **new or changed lines** add a real branch or condition (inline function, template, class body) is a review failure that blocks the merge, and goes back to move that logic into a measured `.cpp`. Logic already in an upstream header is existing code and carries no obligation (§10).

## 6. Layering policy (testability)

New decision logic lives in `src/core`, or in `src/os` code that the Linux coretest build compiles (`src/os/unix` and the shared files directly under `src/os`). `src/ui` and `src/os/mac` hold thin wiring only. That is what makes the 100% bar reachable without driving the GUI.

New decision logic is defined in a measured `.c` or `.cpp` file; new headers carry only declarations, constants (`constexpr` is fine) and trivial accessors. Example: `Passphrase.h` declares `GenerateMakesPassphrase` and `ClampPassphraseWords`, with bodies in `Passphrase.cpp`, and `kMinPassphraseWords`/`kMaxPassphraseWords` as `constexpr int`.

**Allowed:**

- The dialog makes the existing Default Policy comparison and passes the result to `GenerateMakesPassphrase(useLocalPolicy, entryOnSafeDefault)` in `Passphrase.h`, then acts on the answer.
- The word-count clamp lives in core as `ClampPassphraseWords`, with limits `kMinPassphraseWords` / `kMaxPassphraseWords` defined once in `Passphrase.h` and used by both the `PWSprefs` table and the clamp (see §3).

**Disallowed:** the dialog itself branching on the switch and the policy to decide whether to make a passphrase, or clamping the word count in the dialog. The same rule applies in `src/os/mac`: no decision logic that belongs in core.

GUI checks and the Mac acceptance run exercise the wiring; they do not substitute for coretest coverage of the decision.

## 7. Light integration tests

Integration tests are warranted **only around key interfaces, to confirm wiring**. They are not used to reach coverage of logic that belongs in unit tests.

Interfaces that qualify in this codebase (all inside coretest):

- V3 save/reload carriers (for example `FileV3Test`)
- `PWSprefs` ↔ `pwsafe.cfg`
- Passphrase generation ↔ the injected `PWSrand` draw (and injected word list where used)

coretest does not build the dialogs, so dialog→core wiring is checked at the **GUI-checks** level (§1, §8), not here.

## 8. Automated UAT and the Mac acceptance run

**Mac UI automation spike.** Run a time-boxed spike of about one day, after the macOS CI queue fix (§9). Compare XCUITest with accessibility scripting through osascript or Python. GitHub macOS runner images pre-grant accessibility (TCC) access to bash and osascript, and XCUITest's `XCUIApplication(bundleIdentifier:)` can drive any `.app`. The spike covers the platform-native behaviours listed below and records stability, because wxWidgets' own Mac CI skips its SpinCtrl and TextCtrl tests, which suggests those tests can be flaky.

If the spike succeeds, Mac UI tests run **nightly when master has changed** and **before any upstream submission**, never on every pull request. Until then, the per-task Mac acceptance run below is the acceptance check.

**Automated UAT** for this fork means the Linux/GTK GUI checks, which are now **secondary**. They currently live **off-repo** under `/workspace/qa-dialog-check` (RAID R-12) and will move into fork-only `tools/qa/`, so the harness can be reviewed. It will not be part of an upstream pull request. The checks are driven with AT-SPI (pyatspi) under Xvfb on their own display and D-Bus session, and use a **fresh scratch home per run** (`mktemp -d`, with matching XDG paths). `pwsafe.cfg` is absent at the start of the run. The task notes record the scratch path used. QA runs them per task; each check is traced to that task's acceptance criteria (including dialog→core wiring). Screenshots may be taken for layout. The harness does not modify the git tree.

**Mac acceptance run.** On 1 January 2027 Fred Brooks ruled that Robert Barbour's local Mac run is dropped. Checks that need macOS are evidenced on a **GitHub-hosted macOS runner**, in a fork-only workflow guarded by `github.repository == 'rjbarbour/pwsafe'`, with the evidence attached to the pull request. PWS-25 is the spike that proves this works; Robert's own Mac is the last resort, not the plan. The run is required for any user-visible UI change before the merge decision, and specifically for platform-native behaviour:

- native spin-control events (typed value without arrows, key by key, with the bits line asserted at OK)
- macOS location of `pwsafe.cfg` (the run asserts the file it checked)
- clipboard contents and clearing on minimise and timeout (compared by hash; contents never logged)
- a screenshot for layout and icons

Evidence is an asserted result in the run log for each check, plus screenshots; a screenshot alone is not evidence. Each run uses a fresh HOME or an empty preferences domain and a throwaway safe made inside the job. No generated passphrase or clipboard contents appear in logs or artefacts, and the password field stays masked in screenshots, because artefacts on this repository are public. No `*.psafe3` file is committed.

If GUI driving does not work on the hosted runner, the fallback (PWS-02 AC 8) is a unit test of the parse and commit path run on the Mac runner plus screenshots, with the gap between real keystrokes and that test recorded as residual risk. Subjective look and feel is recorded as residual risk at the Done check. QA records the run URL, commit, checks and result in the task notes.

> **PWS-25 result (1 January 2027).** The spike answered "no" within its time-box. Five runs launched the app, created and unlocked a throwaway safe and opened the Options dialog, but none drove a control inside that dialog, so the key-by-key probe was never reached. This is a no for that harness, not evidence that a hosted runner cannot drive the dialog. Until another approach is tracked and proved, the Mac acceptance run above can evidence only what needs no interaction inside Options: build, bundle inspection, launch, safe creation and unlock, files on disk and screenshots. Mac unit tests also run there. Checks that need a setting changed or Generate pressed use the fallback or go to residual risk, per task. See the PWS-25 notes.

## 9. macOS-only code coverage

The macOS workflows run coretest but measure no coverage today. They compile the GUI and create a dmg, but do not drive the GUI. The deployment test in `macos-cmake-latest.yml`, which mounts the dmg, is disabled.

### Risk assessment

The following covers behaviour with no automated macOS coverage today. Likelihood and impact are QA estimates.

| Risk | Likelihood | Impact | Mitigation |
|---|---|---|---|
| Behaviour differences in GUI wiring: the Mac GUI differs from the Linux build used by the AT-SPI harness | Medium | High | Keep decision logic in measured code (§6); the Mac acceptance run; Mac UI automation spike, then Mac UI tests nightly when master changes and before any upstream submission (§8) |
| macOS-only code in `src/os/mac`: compiled and executed on Mac CI, but its coverage is unknown | Medium | Medium | Merge line and branch coverage from a fork-only Mac coverage workflow into the Linux report; keep decision logic out of `src/os/mac`; hand review by both code reviewers |
| Toolkit event differences, such as the wx 3.2 generic SpinCtrl seen in PWS-02 | High | Medium | The Mac acceptance run checks native spin-control events, including a typed value without arrows; include these events in the Mac UI spike and check for flaky results |
| Config location: `pwsafe.cfg` may be written somewhere other than expected on macOS | Medium | Medium | The Mac acceptance run names the file it checked; include the config location in the Mac UI spike |
| Clipboard: clipboard clearing on minimise is platform-native and not checked automatically on macOS | Medium | High | The Mac acceptance run checks clipboard clearing on minimise; include it in the Mac UI spike |
| Packaging: CI creates the dmg but does not automatically check that the distributed app installs and starts | Low | High | Robert runs the dmg from `macos-latest.yml`; keep the distributed dmg separate from instrumented coverage builds; consider packaging checks in the Mac UI spike |

### Dependency: fix the macOS CI queue first

The macOS queue allows five concurrent jobs. Pushes that change only the board trigger macOS builds, and in October 2026 108 runs queued up. Before adding Mac coverage or Mac UI automation, fix the queue by adding `paths-ignore: backlog/**` and concurrency groups to both macOS workflows. This overlaps **PWS-13** (skip CodeQL on board-only pushes) and **PWS-17** (fork-quality concurrency and tracker-only pushes), but the current scope of each covers only its own workflow. Neither extends that change to the macOS workflows yet (§11, open questions).

### Mac coverage decision

The earlier version offered (a) a separate fork-only macOS coverage job, using Apple clang / llvm-cov and running only when a pull request changed `src/os/mac`, or (b) leaving the code not measured, with hand review by both code reviewers (Fred Brooks and Dennis Ritchie) and the Mac acceptance run. Edsger Dijkstra recommended (b), because the layering rule keeps decision logic out of `src/os/mac` and a separate job would add a second toolchain for rare use.

Edsger Dijkstra proposed a cheaper form of **(a)** on 1 January 2027, pending Robert Barbour's approval of this document. If approved, it supersedes that choice and the earlier recommendation. Add a fork-only Mac coverage workflow, guarded by `github.repository == 'rjbarbour/pwsafe'` like `fork-quality.yml`, that builds a Debug coretest with coverage on a Mac runner. Merge its gcovr JSON with the Linux report using `gcovr -a`, so `src/os/mac` and the Mac build of the core are measured. gcovr can read clang/llvm gcov output on macOS. Upstream's macOS workflows stay untouched, which fits PWS-05, and the distributed dmg stays uninstrumented. This takes one extra Mac job per run, more than adding steps to an existing job would, but within the five concurrent Mac jobs once the queue fix is in.

This gives **line and branch coverage but no condition coverage**, because gcovr ignores MC/DC. The condition bar still relies on Barbara Liskov's layering rule (§6, unchanged): new decision logic goes in `src/core` or `src/os` where Linux coretest reaches it, and `src/ui` and `src/os/mac` hold only wiring. `src/os/mac` and `src/ui` remain labelled not measured for the 100% bar, and both code reviewers still review that wiring by hand. If a pull request ever needs real decision logic in `src/os/mac`, that remains a design exception.

## 10. Existing code

Existing code carries **no obligation** to raise coverage. When a pull request changes existing lines, its notes state which changed lines are covered and why any are not, and both code reviewers (Fred Brooks and Dennis Ritchie) accept that.

## 11. Gate map

### Windows

Changes to shared code are covered by the MSVC CMake build that already runs in `cmake-build.yml` on every push and pull request. The remaining gap is the Visual Studio solution and project files: PR #2 changes `.vcxproj` and `.filters` files that this build does not use. Add an **msbuild** build of the Visual Studio solution that runs **only when a pull request changes** `.vcxproj`, `.sln` or `.filters` files. CodeBlocks projects and the old Makefiles remain unbuilt by CI; this is an accepted risk.

### Gates

Policy → check → blocks or advises → workflow → implementing task.

| Policy | Check | Blocks / advises | Workflow | Implementing task |
|---|---|---|---|---|
| 100% line coverage on changed lines | `gate_changed.py` (and may use diff-cover) fails when any changed measured line is uncovered. Raising PWS-07 AC 2 from 80% of changed lines to 100% is a separate tracker change by Margaret Hamilton after Robert approves this document | Blocks | `.github/workflows/fork-quality.yml` | **PWS-07** |
| 100% branch coverage on changed lines; condition once condition data is in the report | `gate_changed.py` reads gcovr JSON for uncovered branches (and conditions once the "Condition coverage enabled in the report" gate puts them in the report) on changed measured lines | Blocks | `fork-quality.yml` | **PWS-23** |
| Condition coverage enabled in the report | Build with `-fcondition-coverage`; gcovr JSON `conditions` populated; runner/compiler move once Grace confirms | Blocks once the bar is live (report must carry the data the gate reads) | `fork-quality.yml` + `tools/quality/coverage.sh` | **PWS-23** |
| Coverage accuracy (suspicious hits counted) | `--gcov-suspicious-hits-threshold` in `coverage.sh` | Advises accuracy of the report the gate reads | `fork-quality.yml` + `coverage.sh` | **PWS-18** |
| Throw / unreachable branch exclusions | `--exclude-throw-branches`, `--exclude-unreachable-branches`; job computes and prints the excluded-branch counts in the appendix | Blocks (defines what 100% branch means) | `coverage.sh` | **PWS-23** |
| Not-measured labelling | Report lists changed `src/ui` / `src/os/mac` / `src/os/windows` files as not measured with the reason in §5 | Blocks if omitted silently | `fork-quality.yml` / gate script | **PWS-23** |
| Missing measured file fails | Missing changed measured `.c`/`.cpp` → fail; missing changed measured `.h` → list for review confirmation, or a review failure that blocks the merge if its new or changed lines add a real branch or condition (§5) | Blocks | `fork-quality.yml` / gate script | **PWS-23** |
| Judgement exemptions | Reviewed fork-only exemption file under `tools/quality/`, modified measured files only; fails on a missing reason, a location outside the measured tree or lines that no longer exist; generates the exemption appendix (§4) | Blocks misuse (no standing UI exclude list) | `tools/quality/` | **PWS-23** |
| Mac coverage if Robert picks (a) | Proposed: a fork-only Mac coverage workflow, merged into the Linux report; line and branch only (§9). Whether this blocks is an open question | Advises pending Robert's answer | New fork-only Mac coverage workflow + `fork-quality.yml` | **New task: Mac coverage merge** |
| Mac coverage if Robert picks (b) | Superseded as a choice. Hand review and the Mac acceptance run remain, and the 100% bar still labels `src/os/mac` not measured | Advises (review and Mac run recorded in notes) | none (process) | No gate task; recorded under AC 9 / task notes |
| macOS CI queue | `paths-ignore: backlog/**` and concurrency groups on both macOS workflows; prerequisite for Mac coverage and Mac UI automation | Prerequisite (process) | `macos-latest.yml`, `macos-cmake-latest.yml` | Owner to be decided; related to **PWS-13** and **PWS-17**, neither of which covers macOS today |
| Conditional Visual Studio build | msbuild of the solution, only on pull requests changing `.vcxproj`, `.sln` or `.filters` | Advises pending Robert's answer on blocking | Conditional pull-request build | **New task: conditional VS solution build** |
| Mac UI automation | One-day spike; if successful, nightly when master has changed and before any upstream submission; never on every pull request | Advises (spike reports its findings) | Scheduled and pre-submission Mac run | **New task: Mac UI spike** |
| Automated UAT (GUI checks) | Secondary Linux QA harness run traced to ACs | Advises (evidence in task notes); does not replace coretest | Off-repo harness, to move to fork-only `tools/qa/` | Per feature task (no separate gate workflow) |
| Mac acceptance run | Run log assertions and screenshots attached to the pull request; QA records run URL, commit, checks, result | Advises merge decision | Fork-only hosted macOS workflow (PWS-25) | Per feature task |

This document does not implement any of those gates.

### Follow-up tasks

Once Robert Barbour approves this revision, Margaret Hamilton writes these tasks. Mac coverage and the Mac UI spike depend on the macOS CI queue fix (§9).

| Follow-up | Scope |
|---|---|
| Mac coverage merge | Add a fork-only Mac coverage workflow and merge its gcovr JSON into the Linux report |
| Coverage-exemption gate and appendix | Validate the fork-only exemption file and generate the appendix; coordinate with PWS-23, which owns the existing exemption gates |
| Conditional VS solution build | Add the msbuild build for pull requests that change Visual Studio build files |
| Mac UI spike | Compare XCUITest and accessibility scripting in about one day |

### Open questions for Robert Barbour

| Question | Current position in this draft |
|---|---|
| Robert originally suggested in-code comments as coverage exceptions. Should any in-code marker ever be allowed, for example in fork-only files? | Default is the fork-only exemption file, at the architect's request |
| Which task should fix the macOS CI queue? PWS-13 and PWS-17 overlap with the fix but exclude the macOS workflows | The queue fix remains a prerequisite; ownership is undecided |
| Earlier fork CI decisions left upstream workflows untouched. Mac coverage is fork-only and needs no upstream change. Can the macOS queue be fixed without editing `macos-latest.yml` and `macos-cmake-latest.yml`? If not, a decision record superseding PWS-05 goes to Robert | Undecided; this document changes no workflow |
| Should the board-only filter apply only to pushes, or also to pull requests? A skipped required check can remain pending (noted in PWS-17) | Undecided |
| Which Mac runner and build path should the fork-only coverage workflow use (CMake Debug or Xcode)? | Undecided; the packaged dmg stays uninstrumented because coverage runs in its own workflow |
| Does Mac coverage become part of the blocking 100% bar, including for `src/os/mac`? What happens if the Mac coverage report is missing? | Mac data for `src/os/mac` is supplementary; existing §5 rules remain for the measured tree |
| An exemption that names a line range can point at different code after earlier lines change. Should the gate also check that the exempted code itself is unchanged? | The gate checks that the lines still exist |
| Which Visual Studio solutions should the conditional build use? The repository has several. Should a failed Visual Studio build block merging? | Undecided |
| What criteria determine that the Mac UI spike succeeded? If it succeeds, which changes would still need Robert's own Mac? | PWS-25 sets the pass bar; Robert's own Mac is the last resort only |
| Who moves the Linux AT-SPI harness into fork-only `tools/qa/`? This move is not one of the four follow-up tasks above | The harness stays off-repo until moved |
| Should PWS-22 AC 6, AC 9 and AC 13 be updated to match this revision? | Reworded in `42465bb8e` to match this revision; re-checked by Fred Brooks before push |
