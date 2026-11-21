# Project workflow

## Git

- Work on the currently checked-out branch. Do not create a branch or worktree unless the user explicitly asks.
- The user manages branches and merges. Do not switch, rebase, merge, delete, or push branches unless explicitly asked.

## Feature work

- For software changes, read `.agents/skills/featureflow/SKILL.md` and follow its relevant stage. The project rules in this file take priority.

## Living docs approval gate

The living record is `docs/features/<slug>/{spec,design,plan}.md`. Every change to
those files needs explicit user approval **first**, in this order:

1. Show the proposed change (the exact requirement/design/plan text, or a clear
   before/after diff) and what behavior it affects. Do not edit the file yet.
2. Wait for an explicit yes. Silence, "ok" on an unrelated point, or approval of a
   Figma preview is not approval of a doc change.
3. Only then write the file, and tell the user which gate they approved.

This applies to requirement edits, new requirement IDs, design decisions, plan task
rows, status flips, and History rows. Batching several doc changes into one gate is
fine; writing them unapproved is not.

Exceptions, and only these: a typo, a dead link, or a formatting fix that cannot
change meaning. If unsure whether a doc edit changes meaning, treat it as gated.

Do not record work you already implemented as an after-the-fact doc update without
saying so. If code shipped before the design/spec was accepted, say that plainly in
the gate request instead of presenting the doc as if it were pre-approved.

## Firmware UI changes

- Before changing firmware UI source, update the Figma design and keep the `figma/` preview in sync.
- Show the updated design to the user and ask for explicit approval. Wait for approval before editing firmware UI source, including visual fixes and layout adjustments.
- If the shared Figma design cannot be updated or reviewed, explain the blocker and leave firmware UI source untouched.
- Build and run the simulator only through `./sim/run.ps1` (or `.\sim\run.ps1` in PowerShell); use its `-Test` option for simulator tests.

## Figma and shared UI style

- `figma/` is the single reference for every screen. A component that appears on more
  than one screen must look the same in all of them; do not restyle a per-screen copy.
- Shared primitives live in `components/ui/src/ui_theme.{h,c}`:
  `ui_style_keyboard`, `ui_style_textarea`, `ui_style_primary_button`,
  `ui_style_outline_button`, `ui_style_card`, `ui_strip`.
- New or changed controls use these helpers instead of local style calls. If a screen
  needs a new look, add or extend a helper and apply it everywhere the control appears.
- The keyboard, the text field, and the caret are shared: one overlay style, one field
  style, and a caret that only appears in the focused field.
- Mirror the same treatment in `figma/src/App.tsx` and `figma/src/index.css` so the
  mock and firmware cannot drift.
- Product UI strings must stay in the glyphs our LVGL fonts actually draw. Do not
  use middot (`·`), em dash, en dash, or other punctuation that paints as `[]`.
  Use ASCII hyphen `-` (and `--` for empty weather/temps). This already bit Wi-Fi
  meta and the weather subtitle.
- A new screen, dialog, popup, or control must reuse the existing design language:
  `COL_CARD` surfaces, `COL_LINE` outlines, `COL_LIME` primary actions, muted body
  text, large rounded corners, and the existing button/field helpers. Do not ship a
  stock widget look (default LVGL theme, default message box, browser default) in the
  product UI. If a stock widget is unavoidable, restyle it with the shared helpers and
  prove the result in the Figma preview before firmware work.
- When a new element has no existing Figma counterpart, design it in `figma/` first
  using the same tokens as neighbouring screens, and show that design for approval
  before writing firmware UI code.

## Build

Environment variables set here
IDF_PATH: C:\esp\v6.1\esp-idf
IDF_TOOLS_PATH: C:\Espressif\tools
IDF_PYTHON_ENV_PATH: C:\Espressif\tools\python\v6.1\venv