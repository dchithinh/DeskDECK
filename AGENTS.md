# Project workflow

## Git

- Work on the currently checked-out branch. Do not create a branch or worktree unless the user explicitly asks.
- The user manages branches and merges. Do not switch, rebase, merge, delete, or push branches unless explicitly asked.

## Feature work

- For software changes, read `.agents/skills/featureflow/SKILL.md` and follow its relevant stage. The project rules in this file take priority.
- Do not use Superpowers plugin skills (`using-superpowers`, brainstorming, writing-plans, executing-plans, subagent-driven-development, and the rest of that library). Do not write `docs/superpowers/` or `.superpowers/`.

## Firmware UI changes

- The shared DeskDECK Figma Make design is the review source: https://www.figma.com/make/y3J6XUSQfc9Jkgp4oyqatS/DeskDECK
- Before changing firmware UI source, update the shared Figma design and keep the `figma/` source in sync with it.
- Show the updated design to the user and ask for explicit approval. Wait for approval before editing firmware UI source, including visual fixes and layout adjustments.
- If the shared Figma design cannot be updated or reviewed, explain the blocker and leave firmware UI source untouched.
- Build and run the simulator only through `./sim/run.ps1` (or `.\sim\run.ps1` in PowerShell); use its `-Test` option for simulator tests.
