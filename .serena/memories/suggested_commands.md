# suggested_commands

Run from repo root unless noted. Scripts cd to repo root themselves.

- First-time setup: `tools/install.sh` (uv venv, JieLi toolchain, AC79 SDK files, then build + host tests)
- Build Dinghy (FM-1): `./build.sh` -> build/dinghy.fwsc
- Build a POC: `APP=<poc> ./build.sh` -> build/<poc>.fwsc (or `--app <poc>` to build.py)
- Release build: `APP=<name> ./build.sh --release X.Y.Z` -> build/name-X.Y.Z.fwsc
- SMK-37 build: `BOARD=smk37 sh build.sh` (plus `MODEL=elite`, `MODEL=mke`)
- Host run of an app: `APP=<poc> sh tests/run_host.sh script.txt` -> build/host/<poc>.wav + <poc>-*.png; default script if omitted
- Host SMK-37: `BOARD=smk37 sh tests/run_host.sh ...`
- Flash-image persistence test: set `DINGHY_FLASH=build/host/<name>.flash` on run_host.sh across runs (power cycle)
- Module checks + kitchensink power-cycle: `sh tests/run_lib.sh`
- Full suite (after builds named in run_tests.sh): `sh tests/run_tests.sh`
- New POC from kitchensink: `tools/new_app.sh NAME "Title"`
- Screen contact sheet: `tools/shots.py sheet ...`; MIDI clock sender: `tools/send_clock.py`
- Install on device: `tools/install_fw.sh build/<poc>.fwsc` (asks first); `tools/install_fw.sh --info` shows running firmware
- Browser tool: `tools/web_release.sh APP X.Y.Z`; serve `tools/web_tool.sh` (localhost:8000)
- Graduate app to own repo: `tools/graduate.sh NAME [DEST]`
- Memory reference check: `serena memories check`