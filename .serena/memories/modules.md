# firmware/lib modules

Each header has its contract at top; each has host test in tests/lib_*_check.c; all together in apps/kitchensink. Change rules: keep contract, add check failing without change, run `sh tests/run_lib.sh`, note in header.
- dsp.h (+dsp_tables.h): pitch (note, 1/256 semitone), sine/noise/LFO, ADSR (Q30, 0.5ms..10s), trapezoidal SVF (LP/BP/HP, cutoff as note), glide, soft clip, voice stealing, main->ISR event ring, CPU meter. Tables ~7KB flash.
- fx.h: 4 serial slots: chorus, flanger, phaser, ping-pong delay (0.55s), reverb; click-free bypass preserving tails. Costs ~20KB pool + 96KB delay + 24KB reverb; CPU ~ one voice per slot. Round toward zero in feedback loops so effects silence (limit cycles).
- arpseq.h: arp (7 modes, 1/4..1/32 incl triplets, 1-4 octaves, gate, swing, latch) + two 32-step sequencers on one clock, chords, per-pattern arp/level, mod lane, MIDI clock. ~2KB RAM.
- patchlog.h: power-cut-safe append-only CRC'd log in one store slot; 32 ids + 32 companions, <=80 values + 33 words per record, compaction. One 16KB flash slot, ~5KB RAM.
- link.h: USB SysEx request/reply beside updater: HELLO, custom commands, patch list/get/put/delete. ~1KB RAM; JS side tools/web/link.js tested with node.
- uikit.h: screen pieces (knob row, tabs, status line, title+save flash, help, hold hints, strips, wave plot), button gestures (press/hold), timed messages; needs FONTS_SPLEEN for FONT_M.
- splash.h: code-drawn power-on wave animation (~3s, ~1.3KB flash).
Platform app hooks: DINGHY_HOST for host build; host script lines in tests/host.c docs; BOARD_SMK37 for SMK-37. Use skills synth-modules, fm1-fixed-point, fm1-host-mode, fm1-screen-ui, fm1-storage for details.