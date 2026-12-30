# Pico 2 Class D experiments

W6300-EVB-Pico2 with 384 kHz PWM on GP28 (pin 34). GP7 stays high impedance. **PWM starts automatically on boot.** Read the [bench procedure](docs/bench.md) before connecting power. No power stage or speaker. Feedback is disabled in all default builds.

**01E** automatically sweeps 35–65% duty and 125 nominal phase offsets twice. The USB console starts after acquisition. Follow the [01E procedure](docs/bench.md#01e-open-loop-phase-sweep) for the initial JP1-open check and the ADC1 connection. Run `powershell.exe -NoProfile -ExecutionPolicy RemoteSigned -File .\tools\read_sweep.ps1 COM5` from this folder with the actual COM port to save a CSV.

**01D** runs continuously without USB serial. GP26 (ADC0) controls PWM duty within 35–65%. GP27 (ADC1) is sampled for observation only. Use an oscilloscope to compare the input with the filtered output.

**01F** is a separate, explicitly enabled passive feedback test. Read the [01F procedure](docs/bench.md) before flashing. Configure with `-DBUILD_FEEDBACK_TEST=ON` and build target `e01f`. This image automatically uses ADC1 after startup qualification. Default builds omit it.

**01G** tests phase-started open-loop passthrough. Use [the diagnostic first](docs/bench.md#01g-stream-timing). Target `e01g` captures two continuous bursts and enables USB afterwards. Target `e01g_live` runs indefinitely without USB at nominal phase 89 (configure `-DSTREAM_PHASE=8` to change). Both start PWM automatically. Only ADC0 commands duty.

**01B** holds duty fixed for USB diagnostics and finite ADC/DMA captures.

Send `status`, then `capture` over USB CDC to collect 256 alternating ADC0/ADC1 pairs. Use `capture 0` or `capture 1` for 512 samples on one channel. Each command replaces the previous record. Use `dump` to export raw codes as CSV followed by `end`. The [timing notes](docs/timing.md) explain sampling skew and phase limitations. The earlier GP7 marker build is preserved at commit `4f91175`.

## Linux build

Use a fresh checkout of the official SDK. Example for Ubuntu with CMake 3.17 or later and Ninja. The SDK can download and build matching picotool on first use. Keep network access available or install picotool 2.3.1 beforehand.

```sh
sudo apt update
sudo apt install git cmake ninja-build build-essential python3 gcc-arm-none-eabi libnewlib-arm-none-eabi libstdc++-arm-none-eabi-newlib libusb-1.0-0-dev pkg-config
git clone --depth 1 --branch 2.3.1 https://github.com/raspberrypi/pico-sdk.git .deps/pico-sdk
export PICO_SDK_PATH="$PWD/.deps/pico-sdk"
git -C "$PICO_SDK_PATH" submodule update --init --recursive
cmake -S . -B build -G Ninja -DPICO_BOARD=pico2 -DPICO_PLATFORM=rp2350-arm-s -DCMAKE_BUILD_TYPE=Release
cmake --build build
cc -std=c11 -Wall -Wextra -Werror -Iinclude tests/duty.c -o build/duty && build/duty
cc -std=c11 -Wall -Wextra -Werror -Iinclude tests/passthrough.c -o build/passthrough && build/passthrough
cc -std=c11 -Wall -Wextra -Werror -Iinclude -DPHASE_SWEEP=1 -DMIN_DUTY=35 -DMAX_DUTY=65 -DBOOT_DUTY=50 tests/sweep.c src/sweep_stats.c -lm -o build/sweep && build/sweep
cc -std=c11 -Wall -Wextra -Werror -Iinclude tests/feedback.c -o build/feedback && build/feedback
python3 tools/feedback_model.py
cc -std=c11 -Wall -Wextra -Werror -Iinclude -DMIN_DUTY=35 -DMAX_DUTY=65 -DBOOT_DUTY=50 tests/capture.c src/record.c -o build/capture
build/capture | python3 tests/check_capture.py
python3 tools/filter_model.py
```

Flash `build/e01e.uf2` for phase characterization, `build/e01d.uf2` for passthrough or `build/e01b.uf2` for diagnostics. For VS Code, launch from the exported environment and use CMake Tools with the SDK toolchain selected by CMake. The [experiment log](docs/results.md) records the tested host.

Defaults are `-DBOOT_DUTY=50 -DMIN_DUTY=35 -DMAX_DUTY=65 -DDRIVE_MA=4`. Narrow limits inside 35–65 only. Drive choices are 2, 4, 8 and 12 mA. Use a separate build directory for changes to avoid cache carryover. Drive selects pad characteristics and does not limit current.

See [timing and design review](docs/timing.md) and [project handoff](AGENTS.md).
