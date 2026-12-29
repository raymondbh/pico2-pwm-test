# Pico 2 Class D experiment 01A

W6300-EVB-Pico2 with open-loop GP28 (header pin 34) fixed PWM and an optional GP7 wrap marker for a passive LC filter. **PWM starts automatically on boot**, even without a terminal. Read the [bench procedure](docs/bench.md) before connecting power. No power stage, speaker, ADC conversions or feedback.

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
python3 tools/filter_model.py
```

Output is `build/e01a.uf2`. For VS Code, launch from the exported environment and use CMake Tools with the SDK toolchain selected by CMake. The [experiment log](docs/results.md) records the tested host.

Defaults are `-DBOOT_DUTY=50 -DMIN_DUTY=35 -DMAX_DUTY=65 -DDRIVE_MA=4 -DSYNC_OUTPUT=ON`. Narrow limits inside 35–65 only. Drive choices are 2, 4, 8 and 12 mA. Use a separate build directory for changes to avoid cache carryover. Drive selects pad characteristics and does not limit current.

See [timing and design review](docs/timing.md) and [project handoff](AGENTS.md).
