# task_completion

When a coding task is considered done:
1. Build affected target(s): `APP=<poc> ./build.sh` (or `./build.sh` for Dinghy); check image size / free flash line.
2. Host checks: `APP=<poc> sh tests/run_host.sh <script>` and inspect screens (tools/shots.py sheet) + sound (WAV), including DINGHY_FLASH power-cycle save/load where storage changed.
3. Module changes: `sh tests/run_lib.sh`.
4. Full suite when platform or multiple things changed: `sh tests/run_tests.sh` after the builds it names.
5. Run rules-reviewer subagent over whole diff before asking for device test; fix findings.
6. Add/update numbered Do/Expect rows in app's DEVICE-TEST-PLAN.md; give exact build/install command and file.
7. Commit per feature (what + why), attribution lines as session specifies.
8. Never claim unmeasured device/CPU/sound behaviour; state build+host-pass + device-untested status.