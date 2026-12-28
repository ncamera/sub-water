# Work continuity

For long or multi-phase requests, the coordinator maintains one local Markdown register per request under `.work-harness/`. Follow [the register guide](harness/README.md). Keep independent work in separate rows with owners, dependencies, acceptance checks and evidence. Add discoveries and user corrections as they arise. Delegates report results to the coordinator, who alone edits the register.

After a handoff or compaction, list the registers and resume the one matching the current request before acting. Check the latest instructions, repository state, outstanding reviews and live delegates. Reconcile stale evidence before relying on it. Refresh the register and checkpoint at phase boundaries, before handoffs and at completion. Keep secrets and raw logs out of registers. Never stage them.
