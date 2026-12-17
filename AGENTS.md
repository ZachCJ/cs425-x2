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
   - **Prompts & Goals**: The user prompts and overall objectives for the session.
   - **Key Decisions & Reasoning**: Design choices, clarifications, trade-offs, and rationale.
   - **Changes Made**: Files created, modified, or deleted, with summaries of what changed.
   - **Commands & Verification**: Relevant commands, builds, or tests run and their observed results.
   - **Open Items / Next Steps**: Any remaining tasks or follow-ups.

3. **Maintenance & Git**:
   - Update the current session's markdown file as significant work happens and before concluding the session.
   - Keep `sessions/session-*.md` files tracked in git (do not add them to `.gitignore`).
