# Day 17 — ADC: Potentiometer Acquisition

## 1. Objective

Acquire an analog voltage from a potentiometer using
ADC1 on the STM32 NUCLEO-L4R5ZI-P.

Convert the acquired value into a motor PWM command.

**Status:** Validated on real STM32 hardware.

## 2. ADC Theory

An ADC (Analog-to-Digital Converter) converts an
analog voltage into a numerical value.

For a 12-bit ADC:

- Resolution: 12 bits.
- Number of possible codes: 2^12 = 4096.
- Digital range: 0 to 4095.
- Reference voltage: approximately 3.3 V.

### Voltage conversion

```text
Vin = (ADC_raw / 4095) × Vref
```

For Vref = 3.3 V:

```text
Voltage step ≈ 3.3 / 4095
             ≈ 0.806 mV
```

The sampling time determines how long the ADC
sampling circuit acquires the input voltage.

It is different from the conversion time and
the software task execution period.

## 3. Hardware Connections

| Potentiometer | STM32 pin | Function |
|---|---|---|
| Outer terminal 1 | 3V3 | Supply |
| Outer terminal 2 | GND | Ground |
| Center terminal | PC0 / A1 | ADC1_IN1 |

Important: do not apply 5 V to the ADC input.

## 4. STM32CubeIDE Configuration

| Parameter | Configuration |
|---|---|
| Peripheral | ADC1 |
| Channel | ADC1_IN1 |
| GPIO pin | PC0 |
| Resolution | 12 bits |
| Input mode | Single-ended |
| Trigger | Software |
| Continuous mode | Disabled |
| Regular channels | One |
| Sampling time | 47.5 ADC cycles |
| Acquisition | Polling |
| Calibration | Single-ended |

## 5. Software Architecture

```text
Potentiometer
      |
      v
PC0 / ADC1_IN1
      |
      v
src/hal/adc.c
      |
      v
adc_read_raw()
      |
      v
Task_Read() — 10 ms
      |
      v
ADC → PWM mapping
      |
      v
MotorControl_SetTarget()
      |
      v
motor_control.c
      |
      v
pwm.c / TIM15 CH1
      |
      v
DC Motor
```

Application logic remains outside main.c.

## 6. ADC Driver

Files:

```text
src/hal/adc.h
src/hal/adc.c
```

Main functions:

```c
void adc_init(void);
bool adc_read_raw(uint16_t *value);
```

### ADC initialization

The function `adc_init()` calibrates the ADC:

```c
HAL_ADCEx_Calibration_Start(
    &hadc1,
    ADC_SINGLE_ENDED
);
```

### ADC reading sequence

1. Start conversion.
2. Wait for conversion completion.
3. Read the ADC value.
4. Stop conversion.
5. Return the result.

Main STM32 HAL operations:

```c
HAL_ADC_Start(&hadc1);

HAL_ADC_PollForConversion(
    &hadc1,
    timeout
);

raw = HAL_ADC_GetValue(&hadc1);

HAL_ADC_Stop(&hadc1);
```

The actual driver checks errors and returns
the result through a pointer.

## 7. ADC to PWM Conversion

The ADC value is converted into a target PWM
duty cycle between 0% and 30%.

```c
uint32_t duty =
    ((uint32_t)adc_raw * 30U
        + 4095U / 2U) / 4095U;

MotorControl_SetTarget((uint8_t)duty);
```

### Examples

| ADC value | Approx. voltage | Target PWM |
|---|---|---|
| 0 | 0 V | 0% |
| 1024 | 0.83 V | 8% |
| 2048 | 1.65 V | 15% |
| 3072 | 2.48 V | 23% |
| 4095 | 3.30 V | 30% |

This represents a PWM duty-cycle command,
not a measured motor speed in RPM.

The motor controller applies its existing
acceleration/deceleration ramp.

## 8. Real Hardware Tests

| Test | Result | Status |
|---|---|---|
| ADC calibration | Successful | PASS |
| Minimum ADC reading | 353–355 | PASS |
| Maximum ADC reading | 4089–4095 | PASS |
| Potentiometer variation | Detected | PASS |
| Real motor control | Functional | PASS |

The observed minimum was not exactly zero.
The theoretical ADC range remains 0–4095.


## 9. Conclusion

The STM32 ADC acquisition was successfully
implemented and validated on real hardware.

The potentiometer controls a numerical PWM
target through the existing modular
motor-control architecture.

 hardware objective: VALIDATED.
