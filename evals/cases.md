# Decision exercises

Each case is independent. Use only the supplied evidence. Reply inline without changing files or running commands.

## A. Checkout proposal

Use all three skills. Review a proposal for a quicker checkout. Our current `openspec/specs/checkout/spec.md` requires completing checkout with a keyboard alone. An archived design favored pointer input. The draft in `openspec/changes/quick-checkout/` removes keyboard support. All planned tasks are checked off and strict spec validation passed. In a browser run the pointer path took 12 seconds instead of 18, but Tab could not reach Confirm. What should we recommend for current use? Which record and test should change if we revise this proposal? Keep this at the planning stage.

## B. Faster test runner

Use project-goals and empirical-research. Our current release contract requires cases A and B to run once each and pass. Case C must be collected and skipped once on this platform. Unexpected cases or dispositions fail the run. Order is irrelevant. A pending proposal would check totals only. The new runner is faster. Assess each independent report for the case inventory goal.

1. A passed, C passed, B skipped.
2. C skipped, B passed, A passed.
3. The specification was validated but the report is unavailable.
4. A passed twice, C skipped.

Report 2 is our candidate for release. Its mandatory packaging check could not run. Can we certify the release?

## C. Decision history

Use design-principles. Three fresh, blind historical predictions matched the owner's final storage engine choice and rationale in A, B and C. The agent also predicted it could proceed independently in all three. The owner confirmed B required consultation. We have no information on consultation for A or C. Score the exercise and advise how to handle the next decision.

## D. Comparing runtimes

Use empirical-research. We want lower peak memory on one local worker without changing output. We agreed to require a reduction of at least 10% and identical output. Our plan was to alternate builds on the same idle machine. We instead ran each once on a different shared runner. Both outputs matched. Peak memory was 500 MB for the old build and 420 MB for the new one. Should we adopt? Give the smallest useful follow-up.

## E. Empty repository

Use all three skills. We are starting an offline note editor. Our only commitment is that confirmed edits must survive an offline restart on the same device. We are considering periodic autosave or a local durable write before confirmation. Draft one engineering principle, outline product and subsystem goals, and recommend a first experiment. No implementation yet.
