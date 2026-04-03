# Agent Notes

AI-maintained local notes for working in this repo.

## Fast Path

- Prefer `./check_tof.sh` for anything that needs build + flash + console.
- Do not split build, flash, and read into separate steps unless there is a specific reason.
- Current approved shortcuts already include `./check_tof.sh`, `cmake --build build -j4`, and `picotool`.

## check_tof.sh

Current behavior:

- Builds with `cmake --build build -j4`
- Flashes `build/i2c-tof.uf2` with `picotool load -f -v -x`
- Waits for `/dev/ttyACM0`
- Sets the tty to raw mode
- Starts the reader first
- Sends queued commands
- Waits for the reader
- Cleans up the reader on exit / `Ctrl-C`

Typical usage:

```bash
./check_tof.sh
./check_tof.sh --timeout 4s
./check_tof.sh --cmd 'stop' --cmd 'dump_range 00ea 00ff' --timeout 4s
./check_tof.sh --no-flash --cmd 'write_reg 0073 10' --cmd 'dump_range 0072 0075' --timeout 4s
./check_tof.sh --tty /dev/ttyACM1 --no-flash --cmd 'show_cal' --timeout 4s
```

Notes:

- `--cmd` can be repeated.
- `--no-flash` is useful for quick register experiments on a running board.
- The script currently assumes the main board path is `/dev/ttyACM0` unless overridden.

## Firmware Commands

Commands currently accepted by `src/main.cpp`:

```text
help
start
stop
dump_range <start_hex> <end_hex>
write_reg <addr_hex> <value_hex>
show_cal
calib_offset <target_mm> <samples>
calib_xtalk <target_mm> <samples>
set_offset <mm>
set_xtalk <kcps>
```

Practical patterns:

- Stop before register poking:

```bash
./check_tof.sh --cmd 'stop' --cmd 'dump_range 013e 013f' --timeout 4s
```

- Restore normal operation afterward:

```bash
./check_tof.sh --no-flash --cmd 'start' --timeout 4s
```

## Hardware Assumptions

- Board: `waveshare_rp2040_zero`
- I2C sensor bus: `i2c1`
- `GP26 = SDA`
- `GP27 = SCL`
- `GP28 = XSHUT`
- Sensor: `VL53L4CD`

## Known Working Facts

- Basic ranging works with the vendored `VL53L4CD` driver.
- `dump_range` works end-to-end over USB console.
- `write_reg` works on writable config registers.
- Example confirmed writable block:
  - `0x0072..0x0075`
- Example readable-but-not-obviously-writable block:
  - `0x013E..0x013F`

## L3CX / LX Experiment Notes

- `VL53L3CX/` may be present as a local reference tree for register definitions.
- Shared `VL53LX` low-level registers clearly exist on the `VL53L4CD`.
- This does not imply full `VL53L3CX` feature compatibility.
- Live result area `0x0088..0x00E9` is active.
- `0x00EA..0x00FF` is readable and partly nonzero.
- `0x0FB0..0x0FFF` has appeared zero in prior probes, so shadow-bank behavior is not established on `VL53L4CD`.
- Treat histogram support on `VL53L4CD` as unproven.

## Calibration Notes

- Offset calibration should be done at a known close distance, typically around `100 mm`.
- Large offset calibration distances can produce nonsense values that wrap sensor limits.
- Xtalk calibration is most relevant if there is cover glass / optical contamination.

## Documentation Files

- `VL53LX_REGISTERS.md`: practical notes about `VL53LX` register families and L4CD observations
- `VL53L4CD_OVERVIEW.md`: higher-level device behavior/control notes
- `LINKS.md`: source/reference links

## Current Baseline

- Last observed HEAD while writing this note: `f20303f`
