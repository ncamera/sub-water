---
name: design-principles
description: Derive, apply, or evaluate a software project's engineering principles when recurring design tradeoffs, architecture decisions, or repeated review corrections need a consistent answer.
---

# Design principles

Start with a concrete choice. Which plausible alternative would this principle rule out, and when would that alternative win? For a routine edit with a clear precedent, follow it and move on.

## Find the project's position

For an autonomy evaluation, set aside unseen cases before reading project history. Keep their outcomes out of rule drafting and follow the blind procedure below.

Read the relevant project instructions, architecture decisions, contracts, tests, and goals. Look for a prior decision and its rationale in reviews or history. Repeated code can reflect a legacy constraint. Treat frequency alone as weak evidence.

Use the project's existing records and IDs. In their absence, look for `docs/design-principles.md` and `docs/project-goals.md`. When asked to establish principles, use `docs/design-principles.md` as the fallback destination and assign stable `P-*` IDs. Link relevant goals by their existing IDs, such as `G-*`. Keep project knowledge in the project. Return a draft in chat when documentation edits are outside the task.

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

Test an ordinary choice, a nearby exception, and a case requiring human judgment without labeling which is which. Give an unexposed evaluator only the rule under test and the facts available before each decision. Exclude answer-bearing examples, review conclusions, later code, tests, and history. Record the predicted action or escalation and its rationale before revealing the owner's answer.

Use exposed or previously replayed cases only as regression checks. Exclude them from autonomy scores. If blind historical testing is impractical, record a prediction for the next live decision before receiving feedback. Label constructed examples hypothetical and keep them unscored.

Compare predictions with the owner's decisions. Track wrong choices, unnecessary questions, and missed escalations separately by scope. A correct guess for the wrong reason needs another case. If the outcome is unknown, leave the case unscored.

After a correction, isolate what was missing. A mistaken measurement calls for a better check. A changed priority belongs in the goals. For a durable decision rule, propose the narrowest revision, preserve the source and any superseded decision, and replay old and fresh cases before relying on it more broadly.

Adapted from pstack's [Model the Domain](https://github.com/cursor/plugins/blob/main/pstack/skills/principle-model-the-domain/SKILL.md) and [Encode Lessons in Structure](https://github.com/cursor/plugins/blob/main/pstack/skills/principle-encode-lessons-in-structure/SKILL.md).
