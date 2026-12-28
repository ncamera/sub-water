---
name: empirical-research
description: Compare software proposals against project goals and principles using reproducible experiments. Use when a feature, architecture choice, or performance claim hinges on an uncertain fact that could change the decision.
---

# Empirical Research

## Find the decision boundary

- Name the decision, affected user, required behavior and scope. Follow project instructions and local skills for verification and change control. For a proposal-only request, assess existing evidence and describe outstanding tests without implementing the change.
- Cite the governing requirements, principles and goals by their existing IDs. Fallbacks are `docs/design-principles.md` (`P-*`) and `docs/project-goals.md` (`G-*`). If absent, use the request and known contracts. Label assumptions.
- In OpenSpec projects, compare current scenarios in `openspec/specs/` with proposed changes in `openspec/changes/<id>/`. Treat `openspec/changes/archive/` as history. Schema checks and completed tasks alone cannot establish runtime behavior.
- Compare the status quo with the strongest feasible alternative. Check relevant prior attempts, versioned upstream sources and local tests. Reuse evidence without further experiments only if it settles the full decision for the relevant revision and workload. Ask only about unresolved preferences that could change the verdict.

## Choose a test that can change the answer

Before running it, state the expected mechanism, a result that would disprove it, the acceptance condition, guardrails, and when to stop. Without an agreed threshold, report the measured tradeoff and leave the value judgment open.

Pick the cheapest test that separates the options.

| Decision | Useful observation |
| --- | --- |
| Replace a dependency | Replay real caller inputs and boundary cases against both versions. Compare outputs and errors. |
| Change a workflow | Try the same task in two prototypes. Check completion, recovery, and lost work. A scripted walkthrough cannot establish user preference. |
| Optimize a hot path | Measure the user-visible outcome on representative data alongside a trace or counter that tests the proposed explanation. |

## Run and challenge the evidence

1. Work in an isolated, reversible setup within authorized scope. Use safe fixtures. Capture the revision, environment, inputs and command or manual steps needed to repeat the check.
2. Establish a baseline. For a reported defect, reproduce it before claiming a fix. For an exploratory comparison, test sensitivity with a positive control or contrasting workload. Repair a check that misses a known difference before ranking options.
3. Change one factor where feasible. Hold workload and checks fixed. Compare completed work, errors and required behavior on both paths. For noisy measures, alternate runs, report sample size and spread, and treat effects buried in variation as unresolved.
4. Record departures from the plan. If factors changed together, limit attribution to what the experiment isolates. Recheck affected results after changes to inputs, criteria or implementation.
5. Stop when the decision is supported or the budget is spent. If attempts fail alike, test their shared assumption. If blocked, name the missing evidence and the smallest next check.

## Recommend a decision

Lead with **adopt** when the candidate meets the decision rule and all required checks, **reject** when reliable evidence rules it out, or **inconclusive** when evidence or criteria are insufficient. A failed hard constraint rules out that candidate even if another metric improves.

Link each decisive claim to its requirement, check and observed result. Separate planned checks from observations and subsystem wins from the overall outcome. Give reproduction steps, limits and the next action. A recommendation grants no rollout authority.

If capturing lessons is in scope, update the project's existing evidence or regression test. Link any proposed principle or goal revision to the observation and its limits. Preserve accepted policy until the project authorizes a change. Keep project evidence out of shared skills.

### Illustrative CSV import

Suppose every input row must be imported or reported as rejected. A baseline handles 990 rows and reports 10 rejects in 4 seconds. A candidate takes 2 seconds and imports 990 rows but reports no rejects. **Reject** the candidate. Comparing input row IDs with imported and rejected IDs exposes ten silent losses. Repeat with reporting enabled before crediting the parser for the speedup.

Inspired by pstack's [Explain the Number](https://github.com/cursor/plugins/blob/main/pstack/skills/principle-explain-the-number/SKILL.md) and [Hillclimb](https://github.com/cursor/plugins/blob/main/pstack/skills/poteto-mode/playbooks/hillclimb.md).
