# AI-assisted reconstruction

AI-assisted contributions are welcome. The project is **model-agnostic**: use any model or coding agent
you have access to, or none. What matters is that the result meets the same rules as hand-written work.
You are the author of record for everything you submit.

This guide explains how to set an agent up so its work is useful, verifiable and does not collide with
anyone else's. Many agents also read [AGENTS.md](../AGENTS.md) at the repository root automatically; it
holds the same rules in short form. Read [CONTRIBUTING.md](../CONTRIBUTING.md) and [WORKFLOW.md](WORKFLOW.md) first; the rules
there apply to agents unchanged.

**Layered instructions.** Besides the root file, `src/` and each library directory under it
(`src/shared/corelib/`, `src/shared/ndlib/`, `src/shared/gamelib/`, `src/shared/ailib/`, `src/shared/common/`,
`src/t1ps4/game/`, `src/include/`, `src/unsorted/`, `src/platform/`) and `tools/` carry an `AGENTS.md` with the
subsystem's files, headers, idioms and pitfalls; the root `AGENTS.md` lists them. An agent reads every
`AGENTS.md` from the root down to the file it edits. Claude Code loads them automatically, on demand, when it
first reads a file in the directory; other agents differ (some load only the files above their working
directory at start-up), so name the relevant files in the agent's brief unless you know it loads them. Each of
these directories also has a one-line `CLAUDE.md` (`@AGENTS.md`) so that Claude Code loads the same text;
write content only in `AGENTS.md`.

## What an agent needs

An agent works through the same CLI as a person. It needs:

* a shell in the repository with Python and clang available;
* your generated `db/tlou.sqlite` (from `tlou.py db build` on your own copy of the game);
* read access to `docs/WORKFLOW.md`, `docs/verification.md`, `docs/toolchain.md`, the subsystem write-up
  for its area in `docs/subsystems/`, and the shared headers in `src/include/unk/`;
* write access to `src/` and, through `tlou.py`, to `db/curated/`.

It does **not** need, and must never be given, permission to touch `CUSA00552/`, to commit game material,
or to run `tlou.py db build` while other agents are working (that is the lead's job).

## Setup prompt

Paste this into your agent to set up the project from scratch. It stops when something needs you (your
game dump, installing LLVM, downloading ps4_unfself) and it never claims work.

```text
Set up the TLOUDecomp project on this Windows machine. Work step by step and stop to ask me whenever something is missing.

1. Clone https://github.com/seralliser/TLOUDecomp.git (skip if it is already cloned) and read README.md, AGENTS.md, CONTRIBUTING.md, LEGAL.md and docs/WORKFLOW.md.
2. Check that Python 3.10+ is installed and install the capstone package with pip.
3. Check that clang++ is on PATH or in C:\Program Files\LLVM\bin. If it is missing, tell me how to install LLVM and wait for me.
4. Check that CUSA00552/eboot.bin exists. If it does not, stop: I have to copy my own game dump there myself.
5. If CUSA00552/eboot.elf does not exist, ask me before downloading ps4_unfself.py from https://github.com/SocraticBliss/ps4_unfself, then run it from inside CUSA00552: python <path-to>\ps4_unfself.py eboot.bin
6. Run: python tools/tlou.py db build, then python tools/tlou.py stats. Confirm the printed SHA-256 matches the one at the top of docs/PROGRESS.md.
7. Run the self-tests: python tools/tlou.py abi --selftest, check --selftest, progress --selftest and objdiff --selftest. Then run python tools/tlou.py check.
8. Turn on the pre-commit hook: git config core.hooksPath tools/hooks
9. Report what passed, what failed, and the current phase from ROADMAP.md.

Rules: never modify, move or commit anything in CUSA00552/ other than creating eboot.elf in step 5. Never commit game files, dumps or disassembly. Do not claim or edit any functions yet. Do not commit or push.
```

## 1. Give each agent a defined scope

One agent, one translation unit (or one small, contiguous group of TUs in the same subsystem). Scope by TU,
not by a loose topic, because TUs are what the database, the claims and the build all key on.

```powershell
python tools/tlou.py list --tu <TU> --unclaimed
```

Give every agent its own stable `--agent` name (for example `<yourname>-io-1`). Claims, ownership and the
website leaderboard all use it.

## 2. Prevent overlap with claims

Have the agent claim before it reads a single function in depth:

```powershell
python tools/tlou.py next --agent <agentname> --count 30 --tu <TU>
```

`next` is atomic: two agents asking at the same moment never receive the same function, and a function
someone else holds is never handed out. When running several agents in parallel:

* give them disjoint TU ranges;
* run them from the same database, or commit `db/curated/claims.csv` between sessions;
* give each agent its own scratch folder named after its agent name (`<scratch>/<agentname>/`); an agent
  writes temporary files only there, never elsewhere in a shared scratch folder or in another agent's;
* have each agent `release` everything it did not finish before it stops;
* run `python tools/tlou.py check` afterwards: it reports stale claims and conflicting markers;
* commit each agent's source files together with its own rows of `db/curated/*.csv`, never the rows of an
  agent that is still working: the pre-commit hook (`git config core.hooksPath tools/hooks`) refuses rows
  whose source file is not in the commit.

## 3. Provide the evidence

For each function, the agent should gather:

```powershell
python tools/tlou.py func <addr>      # TU, callers, callees, strings, data references
python tools/tlou.py disasm <addr>    # the ground truth
python tools/tlou.py abi <addr>       # argument/return register evidence
python tools/tlou.py ghidra <addr>    # optional second opinion; evidence only
```

Point it at already-reconstructed neighbours in the same TU and at the shared declarations in
`src/include/unk/`, so it reuses existing types and names instead of inventing parallel ones.

## 4. Require evidence-backed naming

Instruct the agent that:

* a name may be recorded only with a `name_source` from the table in WORKFLOW.md, and the evidence goes
  in `notes` (which string, which caller, which registration table);
* a descriptive name chosen from behaviour is `inferred`, never presented as the original name;
* anything without evidence keeps its placeholder (`sub_`, `g_`, `vt_`, `Unk_`);
* Ghidra's names, types and layouts are never copied, and Ghidra is never cited as evidence.

## 5. Require compilation and honest verification

The agent must:

1. write source with a `// @func` marker above every function;
2. run `python tools/tlou.py build --only <file> -v` until the file compiles;
3. mark guesses with `// INFERRED:` and open questions with `// UNRESOLVED:`;
4. record status only through `tlou.py set` and `build --record`, which refuse statuses that outrun their
   verification;
5. never describe a `MATCH*` or `MISMATCH` as byte-identical, and never describe compiling code as
   behaviourally verified;
6. run `python tools/tlou.py check` and get exit status 0.

## 6. Review before you submit

Generated code is a draft until a person has read it. Before opening a pull request:

* read every function the agent wrote against `disasm`, starting with `INFERRED` and `UNRESOLVED` notes;
* check each new name's evidence yourself;
* look for invented structure fields, made-up constants and "cleaned up" logic that changes behaviour;
* rerun `build` and `check` yourself;
* make sure nothing from the game (dumps, long string tables, disassembly listings) ended up in the diff.

## 7. Credit the model

Name the model in the commit message so the website's model statistics can credit it:

```text
AI-Model: <model name>
```

`Co-Authored-By:` trailers from AI providers are recognised as well. Token and cost figures are optional
and only shown when reported:

```text
AI-Tokens-Input: 1250000
AI-Tokens-Output: 84000
AI-Cost-USD: 12.40
```

## Task brief template

Copy, fill in the angle-bracketed parts, and give it to your agent as its task.

```text
You are reconstructing translation unit <TU> (<source path or module>) of The Last of Us Remastered
(PS4) in the TLOUDecomp repository. Work only through `python tools/tlou.py`.

Rules (from docs/WORKFLOW.md, which you must read first):
- Agent name: <agentname>. Claim before working:
  python tools/tlou.py next --agent <agentname> --count <N> --tu <TU>
  Work only on functions you hold. Release what you do not finish.
- Never read, write or copy anything under CUSA00552/. Never put disassembly listings or bulk game
  strings into the repository.
- For each function: read `func`, `disasm` and `abi`; `ghidra` output is evidence only, never source.
- Names need an evidence class (nid-hash, sdk-known, library-match, string-evidence); behaviour-based
  names are `inferred`; otherwise keep sub_/g_/vt_/Unk_ placeholders.
- Write C++ in <path under src/>, with `// @func 0x...` above every function. Reuse declarations from
  src/include/unk/ and add new shared ones there, not in private headers.
- Mark guesses with // INFERRED: and open questions with // UNRESOLVED:.
- The file must compile: python tools/tlou.py build --only <file> -v
  Report MATCH / MATCH* / MISMATCH honestly. Do not distort code to force a match.
- Record results with `tlou.py set` and `tlou.py build --only <file> --record`.
- Finish with `python tools/tlou.py check` (must exit 0) and release your claims.

Report at the end: functions done, build results, names added with their evidence, and everything that
remains unresolved.
```
