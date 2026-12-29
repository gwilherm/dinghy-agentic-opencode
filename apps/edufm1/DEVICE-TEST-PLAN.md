# EduFM-1: device test plan

Install: `APP=edufm1 ./build.sh`, then `tools/install_fw.sh build/edufm1.fwsc`. Report results by row number.

## 1. First boot

| # | Do | Expect |
|---|----|--------|
| 1.1 | Switch on | the splash, then the HOME page with four knob values on top |
| 1.2 | Play a chord | it sounds; the voices light on the screen; V n/8 on the status line |
| 1.3 | Hold HOME | the help page; HOME again: back |
