# Dev Log

One file per dev session, named `YYYY-MM-DD.md` (add `-2`, `-3` for a second session on the
same day). Written at the end of each session so the project can be picked back up — by me or
by Claude — without re-deriving what happened.

**Start here when coming back to the project:** read the newest entry's *Next up* and
*Open questions*, then skim older entries only as needed.

## What goes in an entry

Keep it short. Plain language. Links to files rather than pasted code.

```markdown
# YYYY-MM-DD — <one-line title>

## Warm-up
Topic and exercise from the session-start warm-up (see ../warmups.md), and how it went.

## Done
What changed, in plain words. One bullet per thing.

## Decisions (and why)
Choices made this session and the reason. This is the part future-me forgets first.

## Learned
New Unreal / C++ concepts that came up (long explanations go in unreal-cpp-primer.md).

## Open questions
Things still undecided or waiting on me.

## Next up
The very next concrete step.
```

The devlog records *what happened when*. The other docs (`architecture.md`, etc.) record *how
things are now*. If a decision changes how a system works, update both.

## Sessions

| Date | Summary |
| --- | --- |
| [2026-12-14](2026-12-14.md) | First warm-up (pointers vs references vs values); Overlay Material guard with a test-first test |
| [2026-12-07](2026-12-07.md) | Fixed asset references broken by the art merge (redirectors, conflicted LFS pointers); slice 2 built (fish swim and turn) |
| [2026-12-01](2026-12-01.md) | Back after a break: fish system planned (5 slices), slice 1 built (fish spawn in the tank as 2D cards), devlog started |
