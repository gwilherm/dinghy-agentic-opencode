# dinghy-agentic — core

FM-1 synth POC toolkit for OpenCode. Coordinator session (AGENTS.md) runs loop: spec -> plan -> build -> host checks -> rules-review -> device test. Confirm outward-facing steps (push, public repo, release, hub, website) explicitly with user.

## Map
- `AGENTS.md`: coordinator playbook, non-negotiable rules.
- `docs/WORKFLOW.md`: loop and subagent roles. `docs/LESSONS.md`: TastyWaves hard-won lessons.
- `docs/RULES.md`: JieLi AC791N chip constraints. `docs/DINGHY.md`, `docs/API.md`: platform docs.
- `docs/MODULES.md`: firmware/lib modules overview -> `mem:modules`.
- `firmware/`: Dinghy 0.4 platform (src, hal, loader, lib). `firmware/src/dinghy.c`: starter app; platform.c is plumbing.
- `firmware/lib/`: reusable modules (dsp, fx, arpseq, patchlog, link, uikit, splash) -> `mem:modules`.
- `apps/<poc>/`: one dir per POC; starts from `apps/kitchensink` (uses every module; identity placeholder FM-1_998). Each app has app.json, <poc>.c, README.md, DEVICE-TEST-PLAN.md.
- `specs/<poc>.md`, `plans/<poc>.md`: spec and plan per POC. `plans/op1-roadmap.md` exists.
- `.opencode/agents/`: 12 subagents (spec-writer, plan-writer, implementer, synth-dsp, panel-ui, fm1-platform, fm1open-expert, test-writer, build-verifier, rules-reviewer, researcher, release-engineer). `.opencode/skills/`: 17 skills.
- `tools/`: build/install/release scripts -> `mem:suggested_commands`, `mem:tools`.
- `targets/fm1open/`: M-VAVE official kit (fetched, not committed). Second target: Windows x64 build, binary engine, Q23, 128-frame. Never mix Dinghy/firmware/lib (GPL-3.0) with FM1 Open's binary engine.

## Invariants
- Integer-only DSP: no float/double, no 64-bit division (use shifts/32-bit); division by zero yields wrong value, guard divisors. Curves from offline tables (`tools/gen_dsp_tables.py`).
- Audio ISR (`app_audio`, 256 frames, 5.8 ms): no flash/screen/wait/platform_poll; per-block work every 16-32 frames; measure with fm1_ticks vs FM1_TICKS_PER_US, <2.9 ms safe; never claim CPU headroom unmeasured on device.
- Main<->ISR: single-producer event ring (`dsp_ring_t`), volatile fields one writer each, set pitch before gate; arrays read by ISR: length 0 write, change, restore length.
- Flash: erase stalls everything ~17 ms incl. audio; write only when quiet, never per knob step. Power-cut-safe saves via append-only CRC log (`patchlog.h`).
- Screen: canvas max 240x64 (tall images in strips); full redraw ~115 KB SPI; redraw only changes. Flash budget 581,564 B app; watch image size line.
- Identity: unique `FM-1_` number in app.json, checked against thefirmwarehub.com/catalog.json; never FM-1_015/016; placeholder FM-1_998 until release.
- Build checks fail on: oversize image/RAM/pool, code referencing chip ROM constants (0xFFC00000..0xFFCFFFFF), hardware register access outside hal/, calling functions from flash-busy .ram_text.
- Do only what was asked: no unrequested rewrites/order changes of working DSP; propose instead.
- Device testing is done by user: every feature needs numbered rows (Do / Expect) in app's DEVICE-TEST-PLAN.md; failures reported by row number -> fix + re-test row.
- Never claim sound/CPU/device behaviour not measured or user-reported; state "built, host checks pass, not run on FM-1".
- Commit after each feature (what and why). Outward-facing actions need explicit yes.
- Licensing GPL-3.0-only; LICENSING.md credits Felucca/SLOOP/Dinghy; vendored files unchanged.