# Testing and Debugging

CrossPoint runs on real hardware, so debugging usually combines local build checks and on-device logs.

## Local checks

Make sure `clang-format` 21+ is installed and available in `PATH` before running the formatting step.
If needed, see [Getting Started](./getting-started.md).

```sh
./bin/clang-format-fix
pio check --fail-on-defect low --fail-on-defect medium --fail-on-defect high
pio run
```

## Flash and monitor

Flash firmware:

```sh
pio run --target upload
```

Open serial monitor:

```sh
pio device monitor
```

Optional enhanced monitor:

```sh
python3 -m pip install pyserial colorama matplotlib
python3 scripts/debugging_monitor.py
```

## Measuring chapter builds

Two opt-in build flags help when timing chapter layout; no release environment sets them.

- `-DCHAPTER_BUILD_PROFILE` logs `[PROF]` lines while a chapter builds: time per page and per stage, SD write time, log volume and task run times.
- `-DCHAPTER_BUILD_O2` compiles the hottest layout code at `-O2`. It costs about 33 KB of flash, so it stays off by default.

Add either to `build_flags` in a local environment, build, flash, and open a long chapter with the serial monitor running.

## Useful bug report contents

- Firmware version and build environment
- Exact steps to reproduce
- Expected vs actual behavior
- Serial logs from boot through failure
- Whether issue reproduces after clearing `.crosspoint/` cache on SD card

## Common troubleshooting references

- [User Guide troubleshooting section](../../USER_GUIDE.md#7-troubleshooting-issues--escaping-bootloop)
- [Webserver troubleshooting](../troubleshooting.md)
