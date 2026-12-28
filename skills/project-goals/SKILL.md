---
name: project-goals
description: "Define, evaluate, or revise success criteria for a software project and its subsystems. Use when choosing measurable outcomes, setting acceptance thresholds, or judging whether a local improvement advances a product goal."
---

# Project Goals

Start with the decision the goal must settle. For an existing goal, read only the relevant entries and run the checks needed for this decision. A routine change with clear acceptance criteria needs no new goal document.

## Find the commitments

Read the user's requirements and the project's existing roadmap, contracts, decisions, tests, or service objectives as relevant. Preserve their locations and IDs. Distinguish what people committed to from what the code happens to do today.

Use `docs/project-goals.md` and `docs/design-principles.md` as fallback locations for goals and principles. When authoring goals is in scope, update the canonical project record in place, using stable `G-*` IDs for new goals if no convention exists. Link relevant principles by their IDs (such as `P-*`). Otherwise return the assessment or draft inline. Keep project data out of this skill.

## Connect the outcome to the system

1. Identify who should be able to do what, under which conditions, and what failure they experience today. Specify a non-goal if it distinguishes plausible designs.
2. Trace that path through the relevant subsystems. For each useful child goal, link its parent and explain how failure here would hurt that outcome. Stop when the team can identify a concrete action from a failed check.
3. Pick the observable closest to the outcome. Use a pass condition for discrete behaviors. For a metric, define units, direction, population, aggregation and window. Include failures and skipped work in the accounting.
4. Name the constraints that must still hold, such as compatibility, result fidelity or resource limits. Separate mandatory checks from preferences. Use accepted priorities to resolve tradeoffs.

A compact goal entry can fit in a few lines. Include its ID, status, source, parent or scope, intended outcome, check, baseline, target, guardrails and evidence. Mark a goal **accepted** only with an explicit decision or authoritative requirement. Label inferred criteria **proposed** and missing values **unknown**. A target can be settled while the baseline is still unknown.

## Make the check trustworthy

- Specify the fixture or workload, environment, command or manual steps, and where to observe the result. Establish the baseline on a known revision if feasible. Retain the revision and run conditions with the evidence.
- Try to improve the metric while breaking the outcome. Could a faster worker skip expensive jobs? Check that a known bad case fails and a valid case passes. Replace a misleading proxy or pair it with a check on the final result.
- Compare equivalent work under the same conditions. Repeat noisy measurements and show the spread. If uncertainty straddles the threshold, report **inconclusive**. If a required check could not run, name the blocker and leave it **unverified**.
- Report each relevant goal's observed result against its target. A failed mandatory check blocks a passing verdict. A passing child goal alone cannot establish its parent's result.

If a missing preference would change the decision, present the concrete tradeoff for the user to settle. If the missing fact is measurable, investigate it within scope. A passing result informs the decision and grants no deployment authority.

## Example – CSV imports

These numbers and IDs illustrate a fictional requirement.

- **G-import** (accepted in the example import spec) — A user can retrieve every valid record and identify each rejection. Import a fixture with 990 valid rows and 10 invalid rows. Compare saved IDs and values with the expected records, including multiplicity, and match ten row-specific errors. Require exact agreement.
- **G-parser** (child of G-import) — The parser must emit one result per input record. Compare the record numbers across successes and errors with the full input. This catches dropped records before storage.
- **G-time** (proposed child of G-import) — Reduce the median time from upload to visible results from 4 s to 3 s or less over five fresh imports on the same runner. G-import must pass on every run.

A 2 s candidate with ten silently discarded invalid records fails G-import. Even a correct 2 s run leaves the proposed median target unverified until the remaining runs finish.

## Revise with evidence

When a new workload, incident or user correction exposes a gap, replay the decision under the revised criterion and check a previously valid case. Preserve the original run and target. Record why an accepted goal changed, who authorized it and which child checks need revalidation. Keep unconfirmed revisions separate from the active goal.

Inspired by pstack's [Explain the Number](https://github.com/cursor/plugins/blob/main/pstack/skills/principle-explain-the-number/SKILL.md) and [Hillclimb](https://github.com/cursor/plugins/blob/main/pstack/skills/poteto-mode/playbooks/hillclimb.md).
