# tools

- tools/build.py (invoked by build.sh): builds app, update loader, .fwsc, runs safety checks; --app NAME, --release X.Y.Z, --board smk37.
- tools/new_app.sh NAME "Title": copies apps/kitchensink -> apps/NAME; adjust app.json identity/data_family.
- tools/graduate.sh NAME [DEST]: own repo keeping history trimmed to app + used lib modules; app default build; toolkit remote.
- tools/install_fw.sh: installs .fwsc via Felucca USB protocol (fm1_install.py); --info reads running firmware; asks user confirmation for hardware writes.
- tools/web + web_release.sh/web_tool.sh/web_serve.py + tools/web/firmware/release.json: browser installer, patch backup/restore/rename/delete over link.h; web/firmware not committed in toolkit.
- tools/shots.py (PPM->PNG, contact sheet, GIF), tools/send_clock.py (MIDI clock sync testing), tools/gen_dsp_tables.py (dsp_tables.h), tools/gen_font.py (fonts).
- tests/run_host.sh (host.c scripted keys/knobs/screens), run_lib.sh (module checks + kitchensink power-cycle), run_tests.sh (full platform suite: FM-1/SMK-37 host, MIDI, clock sync, backup, flash map, OTA, loader, packages, installer).