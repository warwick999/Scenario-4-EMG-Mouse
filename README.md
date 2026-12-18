# Scenario 4 — EMG-controlled mouse

### Version-by-version record

| Version / historical time (UTC) | Observed problem or result | Rationale for the next change |
|---|---|---|
| [V01](V01_Baseline_Envelope/V01_Baseline_Envelope.ino), 10:18 | A prominent sinusoidal wave was visible even at rest. Muscle contraction added relatively small fluctuations. | Baseline subtraction removes DC, but rectifying a strong sinusoidal interference also generates a positive envelope. Add a 50 Hz notch before rectification. The interference was suspected to be mains-related; its exact physical origin was not established. |
| [V02](V02_Notch_50Hz/V02_Notch_50Hz.ino), 11:12 | A 50 Hz notch was introduced. There is no verified quantitative performance result for this specific revision. | Broaden the notch (Q 5.0 to 2.5) and speed up the envelope response (EMA weight 0.01 to 0.03). A wider notch gives more attenuation near 50 Hz but also affects nearby EMG frequency components. |
| [V03](V03_Wider_Notch/V03_Wider_Notch.ino), 11:15 | Subsequent readings were still jumping, sometimes reaching tens of ADC units. | Transient spikes, measurement interference or movement artefacts were possible causes, but were not independently confirmed. Add block averaging and a median filter before envelope smoothing. |
| [V04](V04_Block_Median_Envelope/V04_Block_Median_Envelope.ino), 12:01 | The user reported readings around 4 at rest and above 8 during contraction after optimisation. These were processed signal values, not voltages. | The observed separation suggested testing left-click detection, while preserving the existing signal-processing scale. |
| [V05](V05_Mouse_Click/V05_Mouse_Click.ino), 12:17 | An intermediate mouse-code revision had displayed values over 200. The user requested that the working filtering code be left unchanged. After the later mouse-only revision, the user reported that the mouse did not click, even after connecting D2 to GND. | Preserve V04 processing and add only switch-gated HID click detection with hysteresis. Check actual envelope, switch state, clipping, re-arming below 5.5, and HID operation separately. The root cause of the non-click was not established. |



### References and AI disclosure

- Arduino Leonardo: https://docs.arduino.cc/hardware/leonardo/
- Arduino Mouse library: https://docs.arduino.cc/language-reference/en/functions/usb/Mouse/
- Arduino input modes: https://docs.arduino.cc/language-reference/en/variables/constants/inputOutputPullup/
- UCL Regaining Control Scenario safety protocol and introductory presentation.
- AI-assisted code development and troubleshooting and Development notes: ChatGPT, 16 December