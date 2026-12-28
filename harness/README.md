# Local task register

Use Git and PowerShell 7 from the worktree root. For a new request, choose a short lowercase slug with letters, digits and hyphens. Keep the same slug through compactions.

```powershell
pwsh -NoProfile -File harness/task.ps1 new survey-dive
```

Edit `.work-harness/survey-dive.md` directly. Preserve its HTML marker. Creation refuses to overwrite an existing file. The coordinator is the only writer. Run these commands as needed.

```powershell
pwsh -NoProfile -File harness/task.ps1 list
pwsh -NoProfile -File harness/task.ps1 resume survey-dive
git status --short --untracked-files=all
git diff
git diff --cached
pwsh -NoProfile -File harness/task.ps1 checkpoint survey-dive
```

## Keep the plan current

- Record the goal, constraints and pre-existing work. Give every work item a stable ID, owner, dependencies and a check for completion. Use pending, active, blocked, done or superseded. Split rows as scope changes and keep the reason for dropped work.
- At each phase boundary, record decisions, changed paths, test commands and results, unresolved review findings and the next concrete action. Distinguish failed and unrun checks. Keep concise references to evidence, excluding secrets, private prompts and raw logs.
- After interruption, match the slug to the latest request. Resume prints the saved plan without updating it. Verify active owners and inspect staged, unstaged and untracked changes. A stale warning can come from unrelated work. Preserve that work, revisit affected decisions, and rerun affected checks. Checkpoint only after updating the plan and reconciling changes.
- Before closing, account for every row and record remaining limitations. Leave the local file available for later follow-up.

## What a checkpoint covers

Checkpoint replaces only the marker with a digest of Git status, including branch, HEAD, index changes, and the bytes of changed or untracked regular files. Register edits are excluded. Ignored files, nested repository contents and external state such as running agents, editor sessions and build results require separate checks. Linked files are unsupported. A matching digest cannot prove that a test passed. A warning leaves the saved digest untouched.

To reuse elsewhere, copy `harness/` to a Git worktree root and ignore `/.work-harness/` there. Registers are local plain text. Keep them out of version control.

Run `pwsh -NoProfile -File harness/test.ps1` for an isolated temporary repository test.
