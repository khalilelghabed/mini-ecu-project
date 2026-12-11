# ADC Acquisition Using Circular DMA

## 1. Objective

Implement non-blocking analog data acquisition on the
STM32L4R5ZI using ADC1, DMA in Circular mode and TIM2.

The system reads a potentiometer connected to PC0.
The acquired ADC value is used to control an LED or
provide a motor command, depending on the test mode.

## 2. Hardware

- Board: STM32 NUCLEO-L4R5ZI-P
- Microcontroller: STM32L4R5ZI
- Analog input: PC0 (ADC1_IN1)
- Potentiometer supply: 3.3 V
- Potentiometer output: PC0
- Common ground: GND
- LED: On-board status LED

## 3. System Architecture

Potentiometer (0–3.3 V)
        |
        v
ADC1 (12-bit conversion)
        ^
        |
TIM2 TRGO (100 Hz)
        |
        v
ADC data register
        |
        v
DMA Circular (Peripheral to Memory)
        |
        v
RAM buffer (latest ADC sample)
        |
        v
Task_Read() every 10 ms
        |
        v
LED / Motor Control

TIM2 triggers ADC conversions independently of the
application scheduler.

TIM7 remains responsible for the scheduler time base.

## 4. ADC Configuration

| Parameter | Configuration |
|-----------|---------------|
| Peripheral | ADC1 |
| Channel | ADC1_IN1 |
| Pin | PC0 |
| Resolution | 12 bits |
| Data alignment | Right |
| Sampling time | 47.5 cycles |
| Number of conversions | 1 |
| Continuous conversion | Disabled |
| External trigger | TIM2 TRGO |
| Trigger edge | Rising |
| DMA continuous requests | Enabled |

The ADC converts an analog voltage to a digital
value ranging from 0 to 4095.

## 5. DMA Configuration

| Parameter | Configuration |
|-----------|---------------|
| Direction | Peripheral to Memory |
| Mode | Circular |
| Peripheral increment | Disabled |
| Memory increment | Disabled |
| Peripheral data width | Half Word (16 bits) |
| Memory data width | Half Word (16 bits) |
| Buffer length | 1 sample |

The DMA copies ADC conversion results into RAM.

Circular mode automatically reuses the same buffer
for successive ADC conversions.

With a single-element buffer, each new measurement
overwrites the previous value.

## 6. TIM2 Configuration

System and timer clock: 16 MHz

| Parameter | Value |
|-----------|-------|
| Clock source | Internal |
| Prescaler (PSC) | 1599 |
| Auto-reload (ARR) | 99 |
| Counter mode | Up |
| TRGO | Update Event |

Trigger frequency:

f = 16,000,000 / ((1599 + 1) * (99 + 1))

f = 100 Hz

Trigger period:

T = 1 / 100 = 10 ms

TIM2 automatically triggers an ADC conversion
every 10 ms.

## 7. Software Implementation

Main files:

- src/hal/adc.h
- src/hal/adc.c
- src/app/sensor.c
- src/app/app_tasks.c
- src/app/ecu_app.c

The ADC driver uses:

- adc_init(): ADC calibration
- adc_dma_start(): Start DMA acquisition
- adc_read_raw(): Read the latest sample
- adc_dma_has_error(): Report ADC/DMA errors

HAL functions:

- HAL_ADCEx_Calibration_Start()
- HAL_ADC_Start_DMA()
- HAL_TIM_Base_Start()
- HAL_ADC_ConvCpltCallback()
- HAL_ADC_ErrorCallback()

Initialization sequence:

1. Initialize GPIO, DMA, ADC and TIM2.
2. Calibrate ADC1.
3. Start ADC with circular DMA.
4. Start TIM2.
5. Read the latest available ADC value in Task_Read().

The CPU does not need to poll for every conversion.

## 8. LED Test

Test mode:

ADC_DMA_LED_TEST = 1

LED behavior:

- ADC < 2048: LED OFF
- ADC >= 2048: LED ON

The threshold corresponds approximately to 1.65 V
for a 3.3 V ADC reference.

The potentiometer was tested on the physical board.

Result: The LED changes state when the ADC value
crosses the threshold of 2048.

## 9. CPU Cycle Measurement

The Cortex-M DWT cycle counter was used to measure
the execution time of the software sample read.

Measured code:

Sensor_Sample();
Sensor_GetRaw(&adc_value);

Observed result:

- CPU clock: 16 MHz
- Execution cycles: 144
- Measured duration: 9 microseconds

Calculation:

Time = 144 / 16,000,000

Time = 9 us

Observed ADC readings near maximum:

4091, 4092, 4093

Important:

This measurement represents the elapsed execution
time of the software read block.

It does not represent the total CPU cost of ADC,
DMA and interrupt handling.

A direct quantitative comparison against polling
was not performed.

## 10. Validation

Validated on the STM32 NUCLEO-L4R5ZI-P:

- ADC potentiometer acquisition
- Timer-triggered DMA acquisition
- Circular buffer operation
- LED threshold control
- UART ADC monitoring
- DWT cycle measurement

## 11. Conclusion

ADC acquisition using Circular DMA is functional.

TIM2 generates periodic ADC triggers, DMA transfers
conversion results to RAM, and the application reads
the latest sample without polling for conversion.

The architecture can be reused for additional
embedded monitoring and control applications.
