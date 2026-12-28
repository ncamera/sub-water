---
name: empirical-research
description: Compare software proposals against project goals and principles using reproducible experiments. Use when a feature, architecture choice, or performance claim hinges on an uncertain fact that could change the decision.
---

# Empirical Research

Start with the decision someone will make. If a contract or a reliable existing test settles it, show the evidence and stop. A preference needs human judgment. A routine edit needs its ordinary checks.

## Find the decision boundary

- Identify the affected user, the behavior they need, and the proposed mechanism. Trace one concrete case through the real system.
- Read the relevant project decisions, goals, and applicable local skills for constraints and verification methods. Keep existing sources and IDs. Where the project uses the fallback files, look for `P-*` in `docs/design-principles.md` and `G-*` in `docs/project-goals.md`.
- Cite the controlling entries and distinguish accepted constraints from proposals. If records are missing, use the request and known contracts directly, labeling assumptions. Ask only when an unresolved choice materially changes what counts as success.
- Compare the current behavior with the strongest feasible alternative. Check relevant prior attempts, versioned upstream documentation, source, or issue reproductions. Distinguish what those establish from what still needs a local test.

## Choose a test that can change the answer

Before running it, state the expected mechanism, a result that would disprove it, the acceptance condition, guardrails, and when to stop. Without an agreed threshold, report the measured tradeoff and leave the value judgment open.

Pick the cheapest test that separates the options.

| Decision | Useful observation |
| --- | --- |
| Replace a dependency | Replay real caller inputs against both versions, including a known failure and a boundary case. Compare outputs and errors. |
| Change a workflow | Try the same task in two prototypes. Check completion, recovery, and lost work. A scripted walkthrough cannot establish user preference. |
| Optimize a hot path | Reproduce the symptom with representative data. Measure the user-visible outcome alongside a trace or counter that tests the proposed explanation. |

## Run and challenge the evidence

1. Work in an isolated, reversible setup within authorized scope. Use safe fixtures. Capture the revision, environment, inputs and command or manual steps needed to repeat the check.
2. Run the baseline and verify the check can detect a known bad case. If the symptom disappears or the check misses the defect, fix the test before ranking options.
3. Change one factor where feasible. Hold the workload and checks fixed. Verify equivalent completed work, errors, and required behavior on both paths. For noisy measures, alternate comparable runs, report sample size and spread, and treat effects buried in variation as unresolved.
4. Stop once the decision is supported or the budget is spent. If successive attempts fail alike, test the assumption they share. If blocked, name the missing evidence and the smallest next check. Keep planned work separate from observations.

## Recommend a decision

Lead with **adopt** when the candidate meets the decision rule and all required checks, **reject** when reliable evidence rules it out, or **inconclusive** when evidence or criteria are insufficient. A failed hard constraint rules out that candidate even if another metric improves.

Give the decisive comparison, applicable rules, reproduction steps, limits, and next action. Limit the verdict to the tested scope. A recommendation grants no rollout authority.

If capturing lessons is in scope, update the project's existing evidence or regression test. Link any proposed principle or goal revision to the observation and its limits. Preserve accepted policy until the project authorizes a change. Keep project evidence out of shared skills.

### Illustrative CSV import

Suppose every input row must be imported or reported as rejected. A baseline handles 990 rows and reports 10 rejects in 4 seconds. A candidate takes 2 seconds and imports 990 rows but reports no rejects. **Reject** the candidate. Comparing input row IDs with imported and rejected IDs exposes ten silent losses. Repeat with reporting enabled before crediting the parser for the speedup.

Inspired by pstack's [Explain the Number](https://github.com/cursor/plugins/blob/main/pstack/skills/principle-explain-the-number/SKILL.md) and [Hillclimb](https://github.com/cursor/plugins/blob/main/pstack/skills/poteto-mode/playbooks/hillclimb.md).
