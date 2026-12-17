# Project Rules

## Session Logging

Keep a detailed markdown log for every session in `sessions/session-<N>.md`, where `<N>` is a sequential integer starting at `1`.

1. **Determining the Session Number**:
   - At the start of a new session, check `sessions/` for existing `session-*.md` files.
   - Use `<N> = max(existing session numbers) + 1`, or `1` if none exist yet.
   - Create `sessions/session-<N>.md` for the new session (do not overwrite previous sessions).

2. **Required Contents**:
   Each `sessions/session-<N>.md` file should capture a detailed log including:
   - **Header / Metadata**: Session number and date/time.
   - **Prompts & Goals**: The user prompts, overall objectives, and the files changed (with line-by-line changes / unified diffs) for each prompt.
   - **Key Decisions & Reasoning**: Design choices, clarifications, trade-offs, and rationale.
   - **Changes Made**: Detailed file-change tracking including:
     - Per-file breakdown of every file created, modified, or deleted, with `+/-` line stats and the exact symbols, functions, or sections changed.
     - Line-by-line changes (unified `diff` hunks showing `+`/`-` lines and line numbers) for each project file modified/created/deleted by the session's prompts (excluding recursive self-diffs of the current `session-<N>.md` file).
     - Chronological edit history capturing each significant modification (initial edits, bug fixes, and follow-up updates) as it happens.
   - **Commands & Verification**: Relevant commands, builds, or tests run and their observed results.
   - **Open Items / Next Steps**: Any remaining tasks or follow-ups.

3. **Maintenance & Git**:
   - Update the current session's markdown file as significant work happens and before concluding the session.
   - Keep `sessions/session-*.md` files tracked in git (do not add them to `.gitignore`).
