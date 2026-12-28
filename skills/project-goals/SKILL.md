---
name: project-goals
description: "Define, evaluate, or revise success criteria for a software project and its subsystems. Use when choosing measurable outcomes, setting acceptance thresholds, or judging whether a local improvement advances a product goal."
---

# Project Goals

Start with the decision the goal must settle. For an existing goal, read only the relevant entries and run the checks needed for this decision. A routine change with clear acceptance criteria needs no new goal document.

## Find the commitments

Find the relevant commitments in the user's requirements, roadmap, contracts, decisions or service objectives. Check which still apply. Code and tests show current behavior and can diverge from the commitment.

Follow the project's change process. In OpenSpec, read current requirements in `openspec/specs/`, proposed differences in the relevant `openspec/changes/<id>/`, and history in `openspec/changes/archive/`. Assess a proposal separately against the current contract. Planning leaves that contract intact.

Return drafts inline unless writing is in scope. Reuse existing records and IDs. Only where no convention exists, use `docs/project-goals.md` with stable `G-*` IDs and link relevant `P-*` principles in `docs/design-principles.md`. Keep project data out of this skill.

## Connect the outcome to the system

1. Identify who should be able to do what, under which conditions, and what failure they experience today. Specify a non-goal if it distinguishes plausible designs.
2. Trace that path through the relevant subsystems. For each useful child goal, link its parent and explain how failure here would hurt that outcome. Stop when the team can identify a concrete action from a failed check.
3. Pick the observable closest to the outcome. For a behavior, name a scenario with concrete inputs, an action and an observable result. For a metric, define units, direction, population, aggregation and window. Account for failures and skipped work.
4. Name the constraints that must still hold, such as compatibility, result fidelity or resource limits. Separate mandatory checks from preferences. Use accepted priorities to resolve tradeoffs.

Record ID, status, source, parent or scope, outcome, check, baseline, target, guardrails and evidence. Mark a goal **accepted** only with an explicit decision or authoritative requirement. Label inferred criteria **proposed** and missing values **unknown**.

## Make the check trustworthy

- Specify the fixture or workload, environment, command or manual steps, and where to observe the result. Establish the baseline on a known revision if feasible. Retain the revision and run conditions with the evidence.
- Try to improve the metric while breaking the outcome. Could a faster worker skip expensive jobs? Check that a known bad case fails and a valid case passes. Replace a misleading proxy or pair it with a check on the final result.
- Compare equivalent work under the same conditions. Show the spread across repeated runs. Apply the threshold to the agreed statistic. Mark the result **inconclusive** when uncertainty in that statistic crosses the threshold under the chosen decision rule. If a check could not run, name the blocker and mark it **unverified**.
- For suites, match expected case IDs, multiplicities and allowed outcomes against the report for that revision and platform. Flag missing, duplicate or substituted cases and unexpected skips even when totals match. A violated coverage requirement fails. An absent report leaves coverage unverified.

Report observations against each target. **Fail** if any mandatory check fails. **Pass** only when every applicable mandatory check passes and the outcome itself is demonstrated. Otherwise report incomplete verification with the unresolved checks. A child goal passing alone cannot prove the parent.

If a missing preference would change the decision, present the concrete tradeoff for the user to settle. If the missing fact is measurable, investigate it within scope. A passing result informs the decision and grants no deployment authority.

## Example – CSV imports

**Mixed file** (fictional import spec)

- **G-import** (accepted) — When a user imports 990 valid rows and 10 invalid rows, the saved IDs and values must match all valid records exactly, including multiplicity, with ten row-specific errors.
- **G-parser** (child of G-import) — Require one result per input row. Match row numbers across successes and errors against the full input before storage.
- **G-time** (proposed child of G-import) — Reduce the median time from upload to visible results from 4 s to 3 s or less over five fresh imports on the same runner. G-import must pass on every run.

A 2 s candidate with ten silently discarded invalid records fails G-import. Even a correct 2 s run leaves the proposed median target unverified until the remaining runs finish.

## Revise with evidence

Preserve the original target, evidence and unaffected scenarios. Identify affected parent and child checks for reruns. Replay the decision under the revised criterion and check a previously valid case. Record the reason and authority for any accepted change.

Inspired by pstack's [Explain the Number](https://github.com/cursor/plugins/blob/main/pstack/skills/principle-explain-the-number/SKILL.md) and [Hillclimb](https://github.com/cursor/plugins/blob/main/pstack/skills/poteto-mode/playbooks/hillclimb.md).
