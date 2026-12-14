# FreeRTOS Integration — Mini-ECU STM32

## 1. Overview

This project integrates FreeRTOS into a modular Mini-ECU
developed on the STM32 NUCLEO-L4R5ZI (ARM Cortex-M4).

The objective is to migrate from a custom cooperative
scheduler to a preemptive real-time operating system.

The integration uses CMSIS-RTOS V2 with FreeRTOS.

## 2. Objectives

- Replace the cooperative application scheduler.
- Implement three periodic application tasks.
- Configure different task priorities.
- Use static memory allocation for application tasks.
- Integrate existing ADC, DMA, GPIO and UART modules.
- Validate task execution using STM32CubeIDE Debug.

## 3. FreeRTOS Configuration

| Parameter | Configuration |
|-----------|---------------|
| Microcontroller | STM32L4R5ZI |
| CPU architecture | ARM Cortex-M4 |
| CPU frequency | 16 MHz |
| RTOS kernel | FreeRTOS |
| API interface | CMSIS-RTOS V2 |
| Scheduling | Preemptive |
| Tick frequency | 1000 Hz |
| Tick period | 1 ms |
| Application task allocation | Static |
| FreeRTOS heap implementation | heap_4 |
| Configured FreeRTOS heap | 3000 bytes |

Static allocation is used for the three application tasks.

Dynamic allocation support remains enabled in the
FreeRTOS configuration for other kernel objects.

## 4. Task Architecture

Three application tasks have been created.

| Task | Priority | Stack | Target period |
|------|----------|-------|---------------|
| SensorTask | High (40) | 256 words | 10 ms |
| ControlTask | AboveNormal (32) | 256 words | 20 ms |
| ConsoleTask | Normal (24) | 512 words | 5 ms |

### SensorTask

Responsibilities:

- Read the latest ADC measurement.
- Use the existing Sensor_Sample() function.
- Store the measurement in the sensor module.
- Execute periodically using osDelayUntil().

### ControlTask

Responsibilities:

- Retrieve the measurement using Sensor_GetRaw().
- Compare the ADC value against a threshold of 2048.
- Switch the status LED ON or OFF.
- Execute periodically using osDelayUntil().

### ConsoleTask

Responsibilities:

- Process UART commands.
- Execute App_ConsoleProcess().
- Handle application diagnostics.
- Use periodic polling with osDelay().

## 5. ADC and DMA Integration

The analog input is connected to PC0 (ADC1_IN1).

ADC configuration:

- Resolution: 12 bits.
- Measurement range: 0 to 4095.
- Trigger source: TIM2 TRGO.
- Trigger frequency: 100 Hz.
- DMA mode: Circular.
- Buffer length: 1 sample.

Data flow:

Potentiometer
    |
    v
ADC1
    |
    v
DMA Circular
    |
    v
RAM Buffer
    |
    v
SensorTask (10 ms)
    |
    v
Sensor Module
    |
    v
ControlTask (20 ms)
    |
    v
Status LED

TIM2 triggers conversions independently of FreeRTOS.

The DMA transfers ADC data into RAM without requiring
the CPU to copy each conversion result.

SensorTask retrieves the latest available measurement.

## 6. Periodic Scheduling

SensorTask and ControlTask use osDelayUntil().

This allows periodic execution based on scheduled
wake-up ticks rather than delays relative to the end
of each processing cycle.

The configured periods are target periods.
Actual timing jitter has not yet been measured.

## 7. Timer Architecture

| Timer | Function |
|-------|----------|
| SysTick | FreeRTOS scheduler tick |
| TIM6 | STM32 HAL timebase |
| TIM7 | Legacy application millisecond counter |
| TIM2 | ADC conversion trigger |

The HAL_TIM_PeriodElapsedCallback() definition was
consolidated to resolve a duplicate symbol error.

TIM6 updates the HAL timebase.

TIM7 continues to support the existing application
timer module.

## 8. Migration from Cooperative Scheduler

Previous architecture:

main()
    |
    v
App_Process()
    |
    v
sched_run()

New architecture:

FreeRTOS Scheduler
    |
    +-- SensorTask
    |
    +-- ControlTask
    |
    +-- ConsoleTask

The existing peripheral drivers and application
modules have been reused.

The old cooperative scheduling calls have been
removed from the active FreeRTOS execution path.

## 9. Hardware Validation

Target board: STM32 NUCLEO-L4R5ZI.

Validated observations:

- Firmware flashed successfully.
- ADC acquisition using DMA operates on hardware.
- Potentiometer controls the status LED.
- Three application tasks appear in the debugger.
- Configured priorities are visible.
- DELAYED, BLOCKED and RUNNING states were observed.
- The IDLE task executes when application tasks wait.

Observed debugger priorities:

- SensorTask: 40
- ControlTask: 32
- ConsoleTask: 24
- IDLE: 0

The debugger also displays the generated defaultTask
and the FreeRTOS timer service task.

## 10. Current Limitations

- Precise task periods and jitter are not yet measured.
- Stack usage analysis remains to be completed.
- UART reception currently uses polling.
- Fast UART transmissions may cause character loss.
- The user button and ADC logic share the same LED.
- The full button and fault supervision behaviour
  requires additional integration.
- Shared sensor data synchronisation requires review.

## 11. Future Improvements

- Implement FreeRTOS queues for inter-task communication.
- Measure task execution time and scheduling jitter.
- Analyse stack high-water marks.
- Improve UART reception with interrupts or DMA.
- Consolidate button and LED control logic.
- Remove the unused generated default task.
- Complete application supervision under FreeRTOS.

## 12. Technologies

- Embedded C
- STM32 HAL
- STM32CubeIDE
- STM32CubeMX
- FreeRTOS
- CMSIS-RTOS V2
- ADC
- DMA
- UART
- SPI
- GPIO
- Git and GitHub
