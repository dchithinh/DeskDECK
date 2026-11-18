# Finish

After implementation is verified. You do not merge, push, or open a PR unless the user picks that option.

Announce: `Using FeatureFlow: finish`.

## 1. Suite

Run the project’s full test command. Failures → report and stop. No menu on a red suite.

Confirm `plan.md` statuses, spec/design current, no `.proposal.md`.

## 2. Branch

Note current branch vs the base this work forked from (ask if unsure). Confirm before any merge: wrong base is expensive.

Never start this menu from uncommitted wreckage — say what is dirty.

## 3. Ask (exactly these options)

```text
Implementation complete. What would you like to do?

1. Merge back to <base-branch> locally
2. Push and create a Pull Request
3. Keep the branch as-is (I'll handle it later)

Which option?
```

Detached HEAD: omit local merge; offer push-as-branch+PR or keep as-is.

Discard the work only if they **explicitly** ask to discard.

## 4. Execute the choice

Do only what they picked. Then stop.
