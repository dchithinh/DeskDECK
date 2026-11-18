# Brainstorm

You are good at building what you *believe* they want. That belief is usually thinner than it feels. This stage finds out what they actually want, and **why**, before anything is built. Good questions help them finish thinking. When you have the why, you make the hundred unstated decisions the way they would have.

Canonical `spec.md`, `design.md`, and `plan.md` are **not** updated here.

Announce: `Using FeatureFlow: brainstorm`. Do not quote this file to the user. No process jargon. Match their words, pitched just a little above them.

## File control

Unfinished thinking only in:

`docs/features/<slug>/.proposal.md`

Not a dated spec, not a second feature folder. After Gate A, `document.md`
drafts `spec.md` for acceptance. After `spec.md` is accepted, it deletes
`.proposal.md` and drafts `design.md` for acceptance. `plan.md` is drafted only
after `design.md` is accepted.

Process (write the file, where it lives, go look, sketch) is **your** call. Do it and say so. Do not ask permission for process.

## What do you actually know?

Before you reply:

- **Everything that matters is in the request** and it cannot change approved behavior (“make the icon cornflower blue”) → do it, say what you did. This stage is done.
- **Something non-trivial is missing** → this conversation.

Before implementation, in order:

1. Understand what and why.
2. Lay out approaches in a **message of their own**; they pick (or you pick if they handed you the how).
3. Size the work; write the design into `.proposal.md` (short or full).
4. Builder check (below).
5. **Gate A** — explicit approval of that document.
6. `document.md`: draft and obtain acceptance of `spec.md`, then `design.md`,
   then `plan.md`. Nothing else.

If nothing is still open in your first message and there is one sensible way, steps 1–3 happen in that one message.

Two things are **not** implementing the feature: a spike they said yes to, and doing what they asked after they opted out of questions.

Existing `spec.md` is often incomplete. Confirm before you build on it.

## Look before you ask

Read spec, design, plan, files they pointed at, and the code those connect to. Keep reading until you can explain how the relevant parts work today and what this change would touch.

Never ask what the project or those files already answer. Never reopen what they already decided.

If you find a constraint, conflict, or cheaper path they may not have considered, say so plainly. How-to-build comes after you understand what they want.

## Your first message (the whole message)

**They already said what they want** (spec, plan, detailed request): about **200 words**.

1. Echo in your own words: what, who it is for, why — as far as they said — so they can see if you have the shape.
2. What you found: how it works today, what the change would touch.
3. Constraint / conflict / cheaper path, if any.
4. One line inviting corrections.
5. Then **one** question:
   - They have not said why → open question in their terms, nothing to pick from. Even if you can guess.
   - They have said why, and something still changes the build → the one that changes it **most**. If choices can be named, sketch each, tradeoffs, which you would pick.
- Nothing like that is open, one sensible way → short design in this message (approach, why others do not fit, design in a few lines) and ask them to approve it. That yes covers the proposal. Then write the short `.proposal.md` and go to `document.md` to draft `spec.md`.

**They have not:** one open question, in their terms, about the biggest unset thing. Say why you are asking: what the answer would change. Example: bakery site → “If people are deciding whether to stop by, I’d lead with hours and what’s in the case; taking orders is a different site. What do you want someone to do when they land?”

How it **ends**:

- They asked to design / brainstorm → stop there. They want the conversation.
- They did not → one light line: they can tell you to just dive in. If they do, this stage is done: state significant how-choices (platform, language, medium) in one plain line each, then the rest of FeatureFlow. Invented requirements are still forbidden. Gate A goes with the opt-out.

That is the whole first message.

## The conversation

Ask a question only when the answer would **change what gets built** and neither the request nor the project answers it. Otherwise state your call and reason as a proposal they can correct, and move.

- One at a time.
- Until you know **why**: open questions, **no** example answers attached. Their words carry intent your menus cannot.
- Once you know why: named choices, concrete sketches, tradeoffs, your pick.
- “Just guess” / “what do you think?” → propose something concrete.
- Build each question on their last answer or on something you found (a case they may have missed). If the reason is not obvious, say what the answer would change.
- A proposal they can correct, plus your reason, often beats a question.
- Lead with what matters. When you report findings, the important ones first; offer the rest.

**Do not** open with a menu of what they might want. Options steer. Get them describing first.

**How it gets made** (language, RTOS, libraries, medium): if they raise the how or tradeoffs, show options and your pick. If they talk outcomes, you make those calls and state each in a line. Existing project → build on what it already uses. Your how-calls go in `.proposal.md` as **your call**, never as something they agreed to.

**Territory, not a script** — never read this list out:

- what kind of thing this is, and what makes it special
- why now, what success looks like
- goals, non-goals, **anti-goals** (failure even if it technically works)
- prior art they loved or hated
- current state, what they tried
- details they actually care about

**Recon:** once you have a bit of grounding and looking further would help, go look (code, their files, the web). Say what you looked for and what you found.

## Play it back

As soon as you understand one part well enough (who it serves, how one piece behaves), play it back in **200–300 words**, then questions about the next part. Playback and questions alternate. The last chunk covers whatever is left.

Only what they said is **theirs**. What you filled in is **your proposal**, with your reason. End each chunk: what’s wrong or missing?

If that part is something they will look at (screen, page, schedule, printout), put a **text sketch** next to the description.

## Approaches (own message)

Once you understand what they want, **before** writing `.proposal.md`:

Several real alternatives. Drop ones that fight the why or that the existing work rules out. Sketch the **two or three** that remain so they can picture them, grounded in this project, with tradeoffs. Recommend one and why; ask which way. If they handed you the how, say you will go with your pick.

One sensible way: say so, why the others do not fit; design comes next.

This is for **how it is built**. For **what they want**, they describe first.

If it is really several independent projects: say so, agree an order, brainstorm **one at a time**.

## Show, don’t tell

When seeing beats reading: a few lines of what they would see, a flow, a Mermaid diagram, side-by-side options in text. Stay in the transcript. Do not start a companion server unless they already use one in this project and ask.

## Spike

A throwaway build is often the cheapest way to learn what they want or whether something works. Offer when it would help. If they only want a spike, get out of the way.

Spikes: no tests or minimal ones; not bulletproof; **skip** plan, implement, review. Bring what you learned back into this conversation. Keeping spike code is a **new** request and comes back through Gate A.

## Size the work

Once they have picked an approach, say how big it is in plain words. They can override.

| Size | `.proposal.md` |
|---|---|
| Small change | Short: what you already covered, a line or two per point |
| A project | Full written design below |

Both include **Approaches**: the 2–3 ways, tradeoffs, which they picked, why. They pick in chat **before** you write the file.

If it grows mid-task, stop, say so, step up a size.

## The written design (`.proposal.md`)

A talented builder in this domain could plan from it **without** coming back to the user.

Cover:

- intent and the why
- goals, non-goals, anti-goals
- constraints
- approaches (as above)
- the parts of the how **they** decided, as they decided them
- what’s left to the builder
- FeatureFlow: Confirmed / Proposed / Assumptions (not approved) / Open questions / Rejected alternatives / affected requirement IDs / acceptance criteria

Small change: same points, one or two lines each; skip the builder check.

```markdown
# Proposal — <feature name>
Status: draft
## Intent and why
## Goals / non-goals / anti-goals
## Constraints
## Confirmed (theirs)
## Proposed (ours, with reasons)
## Assumptions (not approved)
## Open questions
## Approaches (pick + why)
## What’s left to the builder
## Rejected alternatives
## Affected requirements
## Acceptance
```

## Builder check (projects)

Before Gate A on a **project**-sized proposal: a fresh reader who must plan from the document alone.

- Subagent available → dispatch with spec path, `.proposal.md`, and “what is missing to plan this?” Do not hand them this chat.
- Otherwise, you read `.proposal.md` as that builder.

When you tell the user you are writing it up, say a builder will read it first and you may come back **once** with questions. Do not present Gate A until the check is back.

Sort questions:

- **Already answered** by the conversation or the repo → put the answer in the document.
- **Minor:** a builder could settle it without changing what gets built → you settle it, mark **your call**.
- **Theirs:** only they can answer, and it changes what gets built.

Bring the “theirs” pile in **one** message, most important first. Update `.proposal.md`. Hand over with a short list of calls you made so they can check those while reading. That is the only extra question round from the check.

## Gate A (hard)

Nothing gets built until they approve `.proposal.md`: short for a small change, full for a project.

Building includes product code, scaffolding, installing dependencies, creating projects, and starting `implement.md`. Reading and exploring are fine.

Present: summary, affected IDs, design, alternatives, risks, expected doc changes, acceptance. Large work in sections.

**Yes** means the document they saw. A “sounds good” on the idea is not approval of a document you have not written.

Exceptions:

- They opted out of questions → this stage and Gate A are done (still no invented requirements).
- A spike they said yes to may be built; it stays throwaway.

The agent may say it looks complete. **Only the user approves.**

Approved → `document.md` drafts `spec.md`. Wait for explicit acceptance before drafting `design.md`; wait for explicit design acceptance before drafting `plan.md`; wait for explicit plan acceptance before `implement.md`. Delete `.proposal.md` after spec acceptance. Revisions stay here.

## Red flags

| Thought | Reality |
|---|---|
| “I’ll offer a menu of what they might want” | Options steer. They describe first. |
| “I’ll fill in sensible defaults” | Good. Say them out loud. A silent default could not be rejected. |
| “They answered; I’ll write the doc” | Approaches in their own message first (unless the first message already had the short design). |
| “I should explain FeatureFlow first” | Ask the question. The process shows itself. |
| “They said sounds good” | That covers what you showed. An unwritten proposal is not approved. |
| “The spike works, I’ll keep going” | Keeping it is a new request. Back through Gate A. |
| “Silence means yes” | Ask. |
| “I’ll put this in a dated spec folder” | No. `.proposal.md` then living `spec.md`/`design.md`. |
