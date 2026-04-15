# VL53LX Register Notes

AI-assisted summary derived from:
- [VL53L3CX/src/vl53lx_def.h](/home/roman/projects/pico-misc/i2c-tof/VL53L3CX/src/vl53lx_def.h)
- [VL53L3CX/src/vl53lx_class.cpp](/home/roman/projects/pico-misc/i2c-tof/VL53L3CX/src/vl53lx_class.cpp)

This is a practical register map for the `VL53LX` family as used by the `VL53L3CX` source. It focuses on registers that are actually referenced by the driver, grouped by what the code uses them for. It is not a full copy of `vl53lx_def.h`.

For this repo, the important question is which of these `VL53LX` registers also behave meaningfully on the `VL53L4CD`.

## Notes

- The `VL53L3CX` source references about `208` register-like `VL53LX_*` macros from `vl53lx_def.h`.
- Many low-level addresses are shared with the `VL53L4CD`.
- Not every `VL53L3CX` feature implied by the shared register namespace is implemented or populated on the `VL53L4CD`.

## Glossary

These terms appear in the ST code and register names. Confidence labels:

- `standard`: widely used ST/ToF terminology with a clear meaning.
- `inferred`: meaning is clear enough from code usage, but the exact vendor wording may differ.
- `uncertain`: abbreviation or internal label is visible, but the exact expansion is not established from the code alone.

| Term | Confidence | Meaning |
| --- | --- | --- |
| `NVM` | `standard` | Non-volatile memory storing factory/programmed identity and calibration data. |
| `SPAD` | `standard` | Single-photon avalanche diode, the detector element used by the sensor. |
| `VCSEL` | `standard` | Vertical-cavity surface-emitting laser, the IR emitter. |
| `ROI` | `standard` | Region of interest, the selected detector area / SPAD region. |
| `WOI` | `inferred` | Window of interest, closely related to ROI selection. |
| `DSS` | `standard` | Dynamic SPAD selection, internal control of active detector usage. |
| `xtalk` | `standard` | Crosstalk compensation for parasitic optical returns. |
| `sigma` | `standard` | Estimated measurement uncertainty/noise. |
| `ambient` | `standard` | Background light / ambient optical event level. |
| `signal rate` | `standard` | Strength of the returned signal. |
| `MCPS` | `standard` | Mega-counts per second, an ST event-rate unit. |
| `KCPS` | `standard` | Kilo-counts per second, an ST event-rate unit. |
| `phasecal` | `standard` | Phase calibration. |
| `VHV` | `inferred` | Internal calibration/status area associated with startup/bias/reference tuning. |
| `GPH` | `standard` | Grouped parameter hold, used to update related registers atomically. |
| `shadow result` | `inferred` | Buffered copy of a result block. |
| `prev shadow` | `inferred` | Previous buffered copy of a result block. |
| `interrupt status` | `standard` | Status indicating a new sample or event is ready. |
| `range status` | `standard` | Validity/error classification for a range result. |
| `SD0` / `SD1` | `inferred` | Two result channels / sub-results in the common `VL53LX` processing pipeline. |
| `GO1` | `uncertain` | Internal ST control/power domain label visible in register names. |
| `EWS` | `uncertain` | NVM layout section label; exact expansion unclear from code alone. |
| `FMT` | `uncertain` | NVM layout section label; exact expansion unclear from code alone. |

## Identification And Boot

| Address | Name | Used for |
| --- | --- | --- |
| `0x0000` | `VL53LX_SOFT_RESET` | Software reset during data init and boot sequences. |
| `0x0001` | `VL53LX_I2C_SLAVE__DEVICE_ADDRESS` | Sets the runtime I2C address. |
| `0x0008` | `VL53LX_NVM__IDENTIFICATION__MODEL_ID` | Reads model ID from NVM image. |
| `0x000C` | `VL53LX_NVM__IDENTIFICATION__MODULE_TYPE` | Reads module type from NVM image. |
| `0x000D` | `VL53LX_NVM__IDENTIFICATION__REVISION_ID` | Reads silicon/module revision from NVM image. |
| `0x000E` | `VL53LX_NVM__IDENTIFICATION__MODULE_ID` | Reads module ID from NVM image. |
| `0x010F` | `VL53LX_IDENTIFICATION__MODEL_ID` | Direct live model ID read from the device. |

## Firmware / Patch Control

| Address | Name | Used for |
| --- | --- | --- |
| `0x0085` | `VL53LX_FIRMWARE__ENABLE` | Enables/disables firmware while patching. |
| `0x0470` | `VL53LX_PATCH__CTRL` | Patch control. |
| `0x0472` | `VL53LX_PATCH__JMP_ENABLES` | Patch jump enable table. |
| `0x0474` | `VL53LX_PATCH__DATA_ENABLES` | Patch data enable table. |
| `0x0476` | `VL53LX_PATCH__OFFSET_0` | Patch offset payload. |
| `0x0496` | `VL53LX_PATCH__ADDRESS_0` | Patch address payload. |

## Power / Interrupt / Group Hold

| Address | Name | Used for |
| --- | --- | --- |
| `0x0071` | `VL53LX_SYSTEM__GROUPED_PARAMETER_HOLD_0` | Starts grouped parameter updates. |
| `0x0083` | `VL53LX_POWER_MANAGEMENT__GO1_POWER_FORCE` | GO1 power control. |
| `0x0086` | `VL53LX_SYSTEM__INTERRUPT_CLEAR` | Clears range interrupt. |
| `0x0088` | `VL53LX_RESULT__INTERRUPT_STATUS` | Checks new data ready and grouped-parameter state. |
| `0x00FD` | `VL53LX_INTERRUPT_MANAGER__ENABLES` | Interrupt manager enables. |

## Timing / Ranging Configuration

| Address | Name | Used for |
| --- | --- | --- |
| `0x0024` | `VL53LX_DSS_CONFIG__TARGET_TOTAL_RATE_MCPS` | DSS target rate configuration. |
| `0x0044` | `VL53LX_GPH_CONFIG__STREAM_COUNT_UPDATE_VALUE` | Stream-count update behavior. |
| `0x0047` | `VL53LX_CAL_CONFIG__VCSEL_START` | VCSEL start configuration. |
| `0x004A` | `VL53LX_GLOBAL_CONFIG__VCSEL_WIDTH` | VCSEL width. |
| `0x004B` | `VL53LX_PHASECAL_CONFIG__TIMEOUT_MACROP` | Phase calibration timeout. |
| `0x005A` | `VL53LX_MM_CONFIG__TIMEOUT_MACROP_A_HI` | MM timeout block. |
| `0x0060` | `VL53LX_RANGE_CONFIG__VCSEL_PERIOD_A` | Range VCSEL timing. |
| `0x0061` | `VL53LX_RANGE_CONFIG__TIMEOUT_MACROP_B_HI` | Range timeout block. |
| `0x0064` | `VL53LX_RANGE_CONFIG__SIGMA_THRESH` | Sigma acceptance threshold. |
| `0x0066` | `VL53LX_RANGE_CONFIG__MIN_COUNT_RATE_RTN_LIMIT_MCPS` | Minimum return signal threshold. |

## Live Result Block

This is the most important shared block for `VL53L3CX` and `VL53L4CD`.

| Address | Name | Used for |
| --- | --- | --- |
| `0x0088` | `VL53LX_RESULT__INTERRUPT_STATUS` | New sample ready status. |
| `0x0089` | `VL53LX_RESULT__RANGE_STATUS` | Range status / validity bits. |
| `0x008E..0x008F` | `VL53LX_RESULT__PEAK_SIGNAL_COUNT_RATE_MCPS_SD0` | Peak signal rate for SD0. |
| `0x0090..0x0091` | `VL53LX_RESULT__AMBIENT_COUNT_RATE_MCPS_SD0` | Ambient rate for SD0. |
| `0x0092..0x0093` | `VL53LX_RESULT__SIGMA_SD0` | Sigma estimate for SD0. |
| `0x0094..0x0095` | `VL53LX_RESULT__PHASE_SD0` | Phase result for SD0. |
| `0x0096..0x0097` | `VL53LX_RESULT__FINAL_CROSSTALK_CORRECTED_RANGE_MM_SD0` | Final corrected range for SD0. |
| `0x00A8..0x00A9` | `VL53LX_RESULT__PHASE_SD1` | Phase result for SD1. |
| `0x00AC..0x00AF` | `VL53LX_RESULT__SPARE_0_SD1` and neighbors | Spare/result-adjacent fields. |
| `0x00DE..0x00DF` | `VL53LX_RESULT__OSC_CALIBRATE_VAL` | Oscillator calibration result. |

## Core Event Counters

These are useful for extracting more than the simplified ULD result.

| Address | Name | Used for |
| --- | --- | --- |
| `0x00B4..0x00B7` | `VL53LX_RESULT_CORE__AMBIENT_WINDOW_EVENTS_SD0` | Raw ambient event count for SD0. |
| `0x00B8..0x00BB` | `VL53LX_RESULT_CORE__RANGING_TOTAL_EVENTS_SD0` | Total ranging events for SD0. |
| `0x00BC..0x00BF` | `VL53LX_RESULT_CORE__SIGNAL_TOTAL_EVENTS_SD0` | Signal total events for SD0. |
| `0x00C0..0x00C3` | `VL53LX_RESULT_CORE__TOTAL_PERIODS_ELAPSED_SD0` | Timing periods for SD0. |
| `0x00C4..0x00C7` | `VL53LX_RESULT_CORE__AMBIENT_WINDOW_EVENTS_SD1` | Raw ambient event count for SD1. |
| `0x00C8..0x00CB` | `VL53LX_RESULT_CORE__RANGING_TOTAL_EVENTS_SD1` | Total ranging events for SD1. |
| `0x00CC..0x00CF` | `VL53LX_RESULT_CORE__SIGNAL_TOTAL_EVENTS_SD1` | Signal total events for SD1. |
| `0x00D0..0x00D3` | `VL53LX_RESULT_CORE__TOTAL_PERIODS_ELAPSED_SD1` | Timing periods for SD1. |

## Phasecal / VHV / Firmware Tail

| Address | Name | Used for |
| --- | --- | --- |
| `0x00D6..0x00D7` | `VL53LX_PHASECAL_RESULT__REFERENCE_PHASE` | Reference phase result. |
| `0x00D8` | `VL53LX_PHASECAL_RESULT__VCSEL_START` | VCSEL phasecal start point. |
| `0x00D9` | `VL53LX_REF_SPAD_CHAR_RESULT__NUM_ACTUAL_REF_SPADS` | Reference SPAD characterization result. |
| `0x00E5` | `VL53LX_FIRMWARE__SYSTEM_STATUS` | Firmware system status. |
| `0x00EA` | `VL53LX_FIRMWARE__HISTOGRAM_BIN` | Histogram-related firmware byte. |
| `0x00F0` | `VL53LX_DEVICEMEASUREMENTMODE_MODE_MASK` | Device measurement mode bits. |

## ROI / DSS / Grouped Config

In ST's `VL53L3CX` ULP terminology, ROI primarily controls how many SPADs are active, not the optical field of view.
Reducing ROI can reduce power consumption, but it can also reduce maximum ranging distance.
The default is effectively full-array `16x16`, while the minimum ROI is `4x4`.

| Address | Name | Used for |
| --- | --- | --- |
| `0x0078` | `VL53LX_SD_CONFIG__WOI_SD0` | Window-of-interest config. |
| `0x00F2?` | `-` | Not directly used in current code; grouped config exists nearby. |
| `0x013E` | `VL53LX_ROI_CONFIG__MODE_ROI_CENTRE_SPAD` | ROI center SPAD, selecting where the active SPAD region is anchored. |
| `0x013F` | `VL53LX_ROI_CONFIG__MODE_ROI_XY_SIZE` | ROI size, effectively controlling how many SPADs are active. |
| `0x0F2F` | `VL53LX_GPH__DSS_CONFIG__ROI_MODE_CONTROL` | Grouped-hold ROI/DSS control mirror. |
| `0x0F54` | `VL53LX_DSS_CALC__ROI_CTRL` | DSS ROI calculation control. |

## Shadow And Previous-Shadow Results

These are important in `VL53L3CX`, but on the `VL53L4CD` they currently appear unpopulated in our probe runs.

| Address | Name | Used for |
| --- | --- | --- |
| `0x0ED0..0x0F1C` | `VL53LX_PREV_SHADOW_RESULT__*` and `VL53LX_PREV_SHADOW_RESULT_CORE__*` | Previous buffered result block. |
| `0x0FAE` | `VL53LX_SHADOW_PHASECAL_RESULT__VCSEL_START` | Shadowed phasecal VCSEL start. |
| `0x0FB0..0x0FDB` | `VL53LX_SHADOW_RESULT__*` | Shadow result block. |
| `0x0FDC..0x0FFC` | `VL53LX_SHADOW_RESULT_CORE__*` | Shadow core event counters. |
| `0x0FFE..0x0FFF` | `VL53LX_SHADOW_PHASECAL_RESULT__REFERENCE_PHASE_*` | Shadowed reference phase. |

## Histogram-Specific Aliases

The `VL53L3CX` header aliases part of the normal live result space as histogram bins in histogram mode.

| Address | Name | Used for |
| --- | --- | --- |
| `0x008E..0x00DA` | `VL53LX_RESULT__HISTOGRAM_BIN_*` | Histogram bin payload in histogram-oriented modes. |

Important caveat:
- On the `VL53L4CD`, this address space is also the normal result block.
- Shared addresses do not prove that `VL53L4CD` supports `VL53L3CX` histogram mode.

Current experiment note:
- A pure `SYSTEM_START` poke (`0x0087 = 0x26`) changes the live block but does not by itself make the data clearly histogram-like.
- Writing the small `VL53L3CX` histogram preset block below makes the `0x0088..0x00DA` payload decode much more plausibly as `24` histogram bins on the `VL53L4CD`:
  - `0x005A..0x0063 = 00 20 00 1A 00 28 09 00 21 0B`
  - `0x0078..0x0079 = 09 0B`
  - `0x0087 = 26`
- In that mode, the live block can be decoded using the `VL53LX_get_histogram_bin_data()` layout:
  - header at `0x0088..0x008D`
  - bins at `0x008E..0x00D5`
  - reference phase at `0x00D6..0x00D7`
  - VCSEL start at `0x00D8`
  - special handling for bin `23` using `0x00D9..0x00DA`
- This is still experimental and does not establish full `VL53L3CX` compatibility.

## NVM / Calibration Data Windows

The source reads a large amount of manufacturing and customer calibration data from NVM-backed layouts.

Key examples:

| Address | Name | Used for |
| --- | --- | --- |
| `0x0014` | `VL53LX_NVM__EWS__OSC_MEASURED__FAST_OSC_FREQUENCY` | EWS oscillator calibration data. |
| `0x001C` | `VL53LX_NVM__FMT__OSC_MEASURED__FAST_OSC_FREQUENCY` | FMT oscillator calibration data. |
| `0x00B8` | `VL53LX_NVM__FMT__OPTICAL_CENTRE_DATA_INDEX` | Optical center calibration block. |
| `0x015C` | `VL53LX_NVM__FMT__CAL_PEAK_RATE_MAP_DATA_INDEX` | Peak rate map block. |
| `0x0194` | `VL53LX_NVM__FMT__ADDITIONAL_OFFSET_CAL_DATA_INDEX` | Additional offset calibration data. |
| `0x01F8..0x01FF` | `VL53LX_NVM__EWS__LOT__BYTE_*`, wafer, XY | UID/lot/wafer identity area. |

## Ranging Core NVM Engine

These are used by the source to read raw NVM data.

| Address | Name | Used for |
| --- | --- | --- |
| `0x0683` | `VL53LX_RANGING_CORE__CLK_CTRL1` | NVM read sequencing. |
| `0x0780` | `VL53LX_RANGING_CORE__NVM_CTRL__MODE` | NVM engine mode. |
| `0x0781` | `VL53LX_RANGING_CORE__NVM_CTRL__PDN` | NVM power-down control. |
| `0x0783` | `VL53LX_RANGING_CORE__NVM_CTRL__READN` | NVM read trigger. |
| `0x0784` | `VL53LX_RANGING_CORE__NVM_CTRL__PULSE_WIDTH_MSB` | NVM pulse width. |
| `0x0790` | `VL53LX_RANGING_CORE__NVM_CTRL__DATAOUT_MMM` | NVM data output. |
| `0x0794` | `VL53LX_RANGING_CORE__NVM_CTRL__ADDR` | NVM read address. |

## L4CD Experiment Notes

From host-side probing against the `VL53L4CD` in this repo:

- `0x013E..0x013F` is readable and non-zero.
- `0x00EA..0x00FF` is readable and partly non-zero.
- `0x0072..0x0075` is writable with `write_reg`.
- `0x004F` is writable, but in our stopped-state tests it did not materially change the tail or wake additional result banks.
- `0x013E` did not visibly change when written, so it is likely read-only, mirrored, or mode-controlled.
- `0x0FB0..0x0FFF` appeared zero in our tests, both stopped and running, so the `VL53L3CX` shadow bank does not currently look useful on the `VL53L4CD`.
- `0x0ED0..0x0F1C` also appeared zero in our tests, both stopped and in the experimental histogram-like mode.
- `0x0087` is a meaningful live control byte on the `VL53L4CD`:
  - normal running mode from the L4CD driver reads back as `0x21`
  - `0x26` is accepted and changes the live result/tail blocks
  - the tail bytes around `0x00E0` and `0x00E6..0x00E9` are especially mode-sensitive
- A small subset of the `VL53L3CX` histogram preset does appear to influence how `0x0088..0x00DA` is formatted on the `VL53L4CD`, even though the shadow banks remain inactive.

## Practical Conclusion

The `VL53L4CD` appears to implement a substantial subset of the common `VL53LX` low-level register map:

- live result and phase registers
- core event counters
- ROI-related registers
- firmware / phasecal / VHV tail registers

But the `VL53L3CX`-specific higher-level data paths do not automatically carry over:

- shadow result banks do not appear populated
- histogram mode is not established by shared addresses alone
- multitarget / multizone behavior should not be assumed

For this board, the most promising extra data to use beyond the L4CD ULD is:

- `0x0094..0x00A9` phase outputs
- `0x00B4..0x00D3` core event counters
- `0x00D6..0x00FF` phasecal / VHV / firmware tail
