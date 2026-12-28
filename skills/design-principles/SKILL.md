---
name: design-principles
description: Derive, apply, or evaluate a software project's engineering principles when recurring design tradeoffs, architecture decisions, or repeated review corrections need a consistent answer.
---

# Design principles

Start with a concrete choice. Which plausible alternative would this principle rule out, and when would that alternative win? For a routine edit with a clear precedent, follow it and move on.

## Find the project's position

For an autonomy evaluation, set aside unseen cases before reading project history. Keep their outcomes out of rule drafting and follow the blind procedure below.

Read the relevant instructions, decisions, contracts, tests and goals. Check that a precedent still governs. Repeated code can reflect a legacy constraint or experiment. In OpenSpec, distinguish current requirements in `openspec/specs/` from pending changes in `openspec/changes/<id>/`. Use archives and history for rationale and verify adoption against current records.

Follow the project's change process and reuse its records and IDs. Only as a fallback, use `docs/design-principles.md` with stable `P-*` IDs and link goals in `docs/project-goals.md` by `G-*` ID. Keep project knowledge in the project. A proposal stays in planning. Return a draft in chat when edits are outside scope.

On a new project, start with the user outcome and the first expensive choice. Offer a provisional recommendation with a specific downside. Ask about the tradeoff only if the answer would materially change the design and available evidence cannot resolve it.

## Draft rules that change a decision

Capture the scope, trigger, preferred choice, cost accepted, reason, exception, and a check that would catch a violation. Cite the source and distinguish binding constraints from preferences. Mark an inference **proposed**. Reserve **accepted** for an explicit decision by the project owner or an authoritative project record.

An import feature might use this proposed preference with illustrative IDs.

> **P-IMPORT · proposed · supports G-import**
>
> For final CSV imports, pay the parsing cost to report each rejected row with its reason. Silent skipping makes reconciliation impossible. A labeled sample preview may stop early because it commits nothing. Check a mixed file against the input row IDs and verify each appears exactly once among imported and rejected rows. Source pending owner confirmation.

If precedent is thin, try these candidate rules against the local problem. Each has a limit.

- **Model state explicitly.** When several flags allow impossible transitions, encode legal states and transitions together. Keep independent flags for choices that can genuinely vary independently.
- **Keep a single owner for an invariant.** Centralize checks that must change together. Allow similar rules to evolve separately when different contracts own them.
- **Make repeated corrections executable.** Prefer a type, test, or boundary check when a violation can be detected reliably. Keep judgment calls in a short rule with a counterexample.
- **Pay for prototypes when the choice is costly to undo.** Compare the smallest competing designs on the same real task. For a reversible local choice, use the simplest design that preserves the contract.

## Decide and explain

Compare the best alternative and the current behavior under the same constraints. Discard choices that violate a binding requirement. For competing preferences, use the stated goal priorities and identify who bears the cost.

Test factual disagreements with the smallest distinguishing example. If two attempts fail for the same reason, challenge their shared assumption. Escalate incompatible requirements or an unresolved value judgment that changes the outcome. Give the user the concrete tradeoff and your recommendation. A principle grants no additional permission to act.

Report the choice, decisive rule and evidence, downside, and what would reverse the decision. Scale the explanation to the stakes.

## Check whether the rule earns autonomy

Test an ordinary choice, a nearby exception and a case requiring human judgment without labeling which is which. Give an unexposed evaluator only the rule and facts available before each decision. Exclude revealing examples, review conclusions, later code, tests and history. Before revealing outcomes, record the evaluator's preferred option and rationale separately from its decision to act or consult.

Use exposed or previously replayed cases only as regression checks. Exclude them from autonomy scores. If blind historical testing is impractical, record a prediction for the next live decision before receiving feedback. Label constructed examples hypothetical and keep them unscored.

Record two independent answers from the owner. Which option and why? Was the agent expected to act or consult? Score each prediction against its own answer and leave unknowns unscored. A matching choice says nothing about permission. Track wrong choices, unnecessary questions and missed consultations by scope.

Reduce routine questions only within existing authority when fresh cases across those situations consistently show sound reasoning and correct consultation decisions. Resume asking on a missed consultation, changed constraints or an unfamiliar tradeoff that affects the choice.

After a correction, fix the measurement, revisit the goal or propose a narrow rule revision as appropriate. Preserve the source and superseded decision. Check for contradictions with related requirements and flag affected scenarios, tasks and tests for rechecking. Replay prior cases and test fresh ones before relying on the revision.

Adapted from pstack's [Model the Domain](https://github.com/cursor/plugins/blob/main/pstack/skills/principle-model-the-domain/SKILL.md) and [Encode Lessons in Structure](https://github.com/cursor/plugins/blob/main/pstack/skills/principle-encode-lessons-in-structure/SKILL.md).
