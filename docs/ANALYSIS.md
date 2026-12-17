# Advisory temperature analysis

The controller's pump decision is independent of this model. Surface probes have delay and measure pipe surface temperature, not direct flow or combustion power. Missing/invalid/stale data produces unknown estimates rather than a fabricated measurement.

Parameters and ranges are defined in `common/analysis_fields.inc`. Export/import uses `thermal-v1`, schema 1; `analysis-defaults.json` contains the complete current set. The web translates labels only, not keys, units or numeric values.

- Short-term slopes use a configurable smoothed window. The confirmed thermal direction uses `thermal_trend_s` (180 s by default), a Schmitt band and `thermal_hold_s` (60 s) of continuous confirmation. A circulation transition interrupts direction confirmation.
- Flow score uses a logistic function of inlet/outlet slopes and their difference. Enable it only after calibration with labelled flow observations.
- Heat intensity combines outlet slope, estimated room loss and circulation export. A 100% reference is an operating calibration, not maximum rated stove power. Missing flow/calibration leaves the estimate unknown.
- Refuelling advice requires a previously observed hot cycle, sufficient history, both probes declining, a small nonnegative difference and continuous confirmation. `refuel` and `last_chance` are advisory states; they do not prove fuel quantity or remaining burn time. The feature defaults to disabled. A pump-start pattern alone must not trigger it.
- The provisional mixing estimator retains the earlier constants 0.61 of the peak inlet/outlet difference and 200 seconds. Its applicability is installation-specific and is not a general physical law.

Storage format 3 appends fields to formats 1/2. The decoder verifies size, CRC, ranges and all old values before adding defaults. It does not erase corrupt or unknown data. Language settings live in a separate namespace and never modify the model revision.
