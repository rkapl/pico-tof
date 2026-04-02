# VL53L4CD Overview

This project uses the `VL53L4CD` time-of-flight sensor in standard ranging mode.

AI disclaimer:
This document was prepared with AI assistance from repository code and the
linked source material. Treat the ST datasheet, UM2931, and related vendor
documentation as authoritative where any wording here differs.

The sensor is not a raw ToF front-end. Most signal processing happens inside the
sensor firmware, and the host reads processed results and tuning/configuration
registers over I2C.

## Main Live Data

- `distance_mm`
  Final processed distance estimate in whole millimeters.

- `range_status`
  Validity or failure classification for the current sample.
  `0` means the reading is valid.

- `signal_rate_kcps`
  Return signal strength in kilo-counts per second.
  Higher usually means a stronger return from the target.

- `ambient_rate_kcps`
  Background light/noise level in kilo-counts per second.

- `sigma_mm`
  Estimated uncertainty / noise of the current measurement.
  Lower is better.

- `number_of_spad`
  Number of SPADs enabled for the current measurement.
  This is a measurement quality/context metric, not distance.

## SPAD Usage

`SPAD` means `single-photon avalanche diode`, the detector element inside the
sensor array.

`number_of_spad` tells you how many detector elements contributed to the current
measurement.

Practical interpretation:

- higher SPAD usage often means the sensor had more usable support for the range
  estimate
- lower SPAD usage can happen with weak targets, poor geometry, low signal, or
  internal algorithm choices
- SPAD usage is not directly controllable in the normal ranging API

## Important Settings

### Timing Budget

How long the sensor actively measures during one ranging cycle.

- higher: usually steadier readings, often better range, slower updates
- lower: faster updates, more noise

Typical ST ULD range: about `10 ms` to `200 ms`.

### Inter-Measurement Period

Time between measurements in autonomous ranging mode.

- controls update rate and power
- must be `0` or at least as large as the timing budget

### Signal Threshold

Minimum return signal required for a reading to be accepted.

- higher: stricter validity, less tolerance for weak targets
- lower: more weak/noisy returns accepted

### Sigma Threshold

Maximum tolerated uncertainty.

- lower: stricter filtering
- higher: more readings accepted

### Offset

Constant range correction in millimeters.

Use this to correct a systematic bias in measured distance.

### Xtalk

Correction for parasitic reflections, usually caused by:

- cover glass
- enclosure reflections
- nearby reflective optics/mechanics

### Detection Thresholds

Distance windows that can trigger an interrupt when a target is:

- below a low threshold
- above a high threshold
- outside a window
- inside a window

Useful for wake-up/proximity behavior.

### I2C Address

Can be reassigned when multiple sensors share the same bus.

### XSHUT

Hardware shutdown/reset pin, active low.

- low: hardware standby/reset
- high: sensor boots and can be initialized

Useful for:

- reliable hardware reset
- multi-sensor address assignment

## Calibration

The two main calibration mechanisms are:

### Offset Calibration

Corrects constant distance bias.

Example:

- true target distance is `100 mm`
- measured result is consistently `107 mm`
- offset calibration learns and applies that correction

ST generally recommends doing offset calibration around `100 mm`.

### Xtalk Calibration

Corrects parasitic reflections from cover glass or enclosure optics.

This is especially relevant if the sensor looks through a protective window.

Recommended order:

1. offset calibration
2. xtalk calibration

Calibration values should be saved and re-applied on boot if you want them to
persist across restarts.

## What You Do Not Get

The standard API does not expose:

- raw photon timestamps
- per-SPAD raw samples
- full histogram/bin data
- native fractional-mm distance output

So while the sensor provides quality metrics, the range value itself is still a
processed integer-millimeter estimate.

## Low-Level Register Areas

At a low level, the host interacts with groups of registers for:

- start/stop control
- interrupt clear/status
- timing configuration
- result block
- calibration values
- detection thresholds
- identification and firmware status

Examples from ST documentation:

- `SYSTEM_START`
- `SYSTEM_INTERRUPT_CLEAR`
- `INTERMEASUREMENT_MS`
- `RANGE_CONFIG_A`
- `RANGE_CONFIG_B`
- `RESULT_RANGE_STATUS`
- `RESULT_SIGNAL_RATE`
- `RESULT_AMBIENT_RATE`
- `RESULT_SIGMA`
- `RESULT_DISTANCE`
- `RANGE_OFFSET_MM`
- `XTALK_PLANE_OFFSET_KCPS`

## Interpreting Good vs Bad Samples

A usually trustworthy sample has:

- `status = 0`
- low `sigma_mm`
- reasonable `signal_rate_kcps`
- plausible `number_of_spad`

A weak or bad sample often shows:

- nonzero `range_status`
- low signal
- very low SPAD usage
- high sigma

## Short Distance Accuracy

Short-range accuracy can be improved by:

- offset calibration
- xtalk calibration if cover glass is present
- longer timing budget
- rejecting samples with poor status/sigma
- averaging multiple valid samples

But there is still a practical near-field limit. ST has noted publicly that,
although the part is advertised down to `1 mm`, below roughly `5 cm` accuracy
degrades significantly, and around `7 mm` is about the closest distance with
some usable accuracy.

## References

- ST datasheet:
  https://www.st.com/resource/en/datasheet/vl53l4cd.pdf

- ST ULD user manual UM2931:
  https://www.st.com/resource/en/user_manual/um2931-a-guide-to-using-the-vl53l4cd-ultra-lite-driver-uld-stmicroelectronics.pdf

- Vendored driver source adapted in this repo:
  https://github.com/stm32duino/VL53L4CD

- STSW-IMG034 ULP driver overview:
  https://www.st.com/en/embedded-software/stsw-img034.html

- ST community note on short-distance practical limits:
  https://community.st.com/t5/imaging-sensors/vl53l4cd-what-is-the-minimum-measuring-distance-of-the-vl53l4cd/td-p/688887
