# EduFM-1

An interactive music theory and ear-training firmware for the M-VAVE FM-1, built with dinghy-agentic. Spec: `specs/edufm1.md`; plan: `plans/edufm1.md`.

```sh
APP=edufm1 ./build.sh                                 # build/edufm1.fwsc
APP=edufm1 sh tests/run_host.sh apps/edufm1/tests/smoke.txt   # host mode: screens and WAV
tools/install_fw.sh build/edufm1.fwsc                 # onto the FM-1
```
