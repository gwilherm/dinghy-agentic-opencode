# tech_stack

- Target: M-VAVE FM-1 (and SMK-37 / SMK-37 Pro / Elite / MKE-P37 variants), JieLi AC791N (pi32v2), JieLi clang toolchain at ~/.jieli/toolchain (JIELI_TOOLCHAIN), AC79 SDK at ~/fw-AC79_AIoT_SDK (AC79_SDK). Docker required for build only on non-Linux-x86_64.
- Firmware: C, integer fixed-point (Q15 levels, Q12 gains, 32-bit phase; dsp.h ADSR Q30); 44.1 kHz audio, 256-frame blocks.
- Build orchestration: Python 3.12 (pinned .python-version) via uv .venv with Pillow, mido, python-rtmidi, numpy; tools/build.py, packaging via fm1pkg_make.py/lz4blk.py -> .fwsc.
- Host mode: gcc/cc compiles firmware with -DDINGHY_HOST and stub hal, writes WAV and PPM screens (converted to PNG with Pillow).
- Tests: C host checks with AddressSanitizer/UBSan (most modules), shell harnesses, Node for tools/web/link.js check, Python for clock/install/package tests.
- Browser tool: static web/ with Felucca's fm1ota.js/fm1pkg.js (vendored unchanged), Python server tools/web_serve.py; GitHub Pages + releases.
- Second target FM1 Open: M-VAVE kit (fetched by targets/fm1open/fetch.sh, not committed), Windows x64 + JieLi Windows toolchain 2.5.3 + WASI SDK 27 for workbench; Q23, 128 frames, identity FM-1_8NNNNNN.