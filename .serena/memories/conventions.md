# conventions

- Code style: C for firmware; k&r-ish existing style; fixed-point integer only; comments explain contracts and reasons. Each module's contract lives at top of its header; changing a module keeps contract, adds a failing test first, updates header note.
- Synth/UI conventions (docs/LESSONS.md, skill fm1-screen-ui): four knobs always set top four screen values; page button opens page, press again steps tabs, tag shows SET n/n; press = page / hold = switch for on/off (ARP, SEQ, FX bypass) consistently; PLAY = transport when sequencer lit else LATCH; hold HOME = help (global then page); status shows edited dot, SAVED flash, CPU.
- Add a control end-to-end via skill fm1-add-control: parameter table, ISR read, knob/page, screen value, patch save, host check, device test row.
- Workflow: features flow spec -> plan -> implement -> host verify -> rules-reviewer -> user device test. Plan steps marked [implementer] or expert (synth-dsp, panel-ui, etc.). Agents inherit session model.
- Tests: host scripts lines in time order; use `btndown`/`btnup` for holds; test tone keeps phase across helpers. Add host checks + DEVICE-TEST-PLAN numbered rows per feature.
- Patches/app identity in apps/<poc>/app.json (name, identity, data_family, colour, about, title, link_id, patch_ids).
- Storage: settings/blobs/slots via store.h, patches via append-only CRC log patchlog.h; write when quiet; think wear and power-cut safety.
- Browser cache: web_serve.py sends Cache-Control: no-store.