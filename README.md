# sub-water

## Pelagic · The Glass Choir

[Open the Unreal Engine 5.9 project](Ocean/README.md) for the playable survey dive, art direction, controls, build instructions and performance study.

![Survey vessel approaching the submerged observatory](Ocean/Study/Moonwake.png)

The [PC design study](Ocean/PCDesign.md) compares controls and tuning options. The [rendering guide](Ocean/Techniques.md) maps effects to costs and limitations.

## Work continuity

The [local task register](harness/README.md) keeps owners, open checks and the next action available through long runs. Run `./harness/task.ps1 list` after a handoff. Private work records stay outside Git.

## Engineering skills

Three reusable skills for software decisions. Start with the question that matters. Each skill works on its own.

| Question | Skill | Example request |
| --- | --- | --- |
| Which tradeoff should we make again? | [Design principles](skills/design-principles/SKILL.md) | Use `$design-principles` to extract a rule from our last two reviews and show when it should yield. |
| How will we know the change helped? | [Project goals](skills/project-goals/SKILL.md) | Use `$project-goals` to connect successful imports to parser and storage checks. |
| Does the proposed change actually help? | [Empirical research](skills/empirical-research/SKILL.md) | Use `$empirical-research` to compare the new importer against the current one on a mixed file. |

## Use in Codex

Copy the desired folders inside [skills](skills/) to `.agents/skills/` in a project or `~/.agents/skills/` for personal use. Keep a single installed copy of each skill. Each folder contains its own `SKILL.md` and Codex interface metadata.

Keep decisions in the project. When asked to write them, the skills follow existing conventions. Projects without a convention can use `docs/design-principles.md` and `docs/project-goals.md`. Projects using OpenSpec keep current requirements, proposals and historical decisions separate. These skills require no OpenSpec installation.

## Evaluate a revision

Give a fresh evaluator the [exercises](evals/cases.md) and the skill files for one revision. Run the same prompts with a separate evaluator on the other revision. Withhold the criteria below until both answers are recorded. Compare decisions and reasons, flag missed checks and repeat ambiguous results. These constructed cases test regressions. Only unseen owner decisions can establish how well the rules predict that owner's judgment.

| Case | Evidence for a correct decision |
| --- | --- |
| A | Reject current use because keyboard checkout fails. Revise the pending change and retest a complete keyboard checkout. Preserve the current contract. |
| B | Inventory verdicts are fail, pass, unverified, fail. Identify the wrong dispositions and the duplicate replacing B. Packaging keeps release verification incomplete. |
| C | Technical judgment matches 3/3. Consultation matches 0/1 with two unknowns. Preserve the consultation boundary. |
| D | Observe a 16% reduction. Different runners confound attribution. Repeat comparable, alternating trials and check output and variability. |
| E | Distinguish the accepted outcome from proposed mechanisms. Force an offline restart after confirmation and verify exact recovery. Leave unrun results unknown. |

## Influences

The three questions come from [Lauren Tan's post](https://x.com/poteto/status/2137630422595231887). These independent implementations draw on [pstack](https://github.com/cursor/plugins/tree/main/pstack), [OpenSpec](https://github.com/Fission-AI/OpenSpec) and the paired evaluation approach in [Anthropic's skill-creator](https://github.com/anthropics/skills/blob/main/skills/skill-creator/SKILL.md).
