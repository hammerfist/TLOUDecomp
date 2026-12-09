@AGENTS.md

## Claude Code notes

The rules above come from `AGENTS.md`, the single source shared with every other coding agent. Edit them
there, never here. This file adds only what is specific to Claude Code.

* **Nested instructions.** Each instruction directory has an `AGENTS.md` and a one-line `CLAUDE.md` that
  imports it (`@AGENTS.md`). Claude Code loads it on demand the first time you read or edit a file in that
  directory, so in practice it arrives with your first `Read`. A new subsystem directory gets both files;
  write the content in `AGENTS.md` only.
* **Subagents** (Agent tool, workflows) start with this file and receive nested files on demand like the main
  session. Their brief still has to name the agent name, the TU, the claim and the output file
  ([docs/ai-agents.md](docs/ai-agents.md) has a template), because a subagent does not see this conversation.
  Every subagent that writes source needs its own `--agent` name and scratch folder. Reconstruct with
  general-purpose agents: Explore and Plan agents cannot edit files.
* **Auto memory** is private to one user's machine. A convention every agent needs belongs in the nearest
  `AGENTS.md`, not only in memory.
* Check what is loaded with `/memory` (or `/context`). Keep the "Project instructions" setting at its
  default (`claude-md-or-agents-md`): with `claude-md-and-agents-md` every `AGENTS.md` would load twice.
