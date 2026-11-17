# PWM Generation and Motor Control
## Implementation and Validation

### 1. Objective

Implement and validate hardware PWM generation, UART duty-cycle
control, and motor-control logic on the STM32 NUCLEO-L4R5ZI-P.

The system supports:
- Automatic and manual PWM control.
- Motor acceleration and deceleration ramps.
- UART command processing.
- ECU FAULT protection.
- Safe switching between application modes.

The motor-control logic was tested using LD3 (red LED).
No physical DC motor was connected.

### 2. Hardware Configuration

| Parameter | Configuration |
|-----------|---------------|
| Microcontroller | STM32L4R5ZI |
| Development board | NUCLEO-L4R5ZI-P |
| PWM peripheral | TIM15 |
| PWM channel | Channel 1 |
| Output pin | PB14 |
| Test output | LD3 (red LED) |
| Timer clock | 16 MHz |
| Prescaler (PSC) | 15 |
| Auto-reload (ARR) | 999 |
| Expected frequency | 1 kHz |
| Expected period | 1 ms |

PWM frequency calculation:

    f_PWM = f_TIM / ((PSC + 1) * (ARR + 1))

    f_PWM = 16,000,000 / (16 * 1000)
          = 1000 Hz

Duty-cycle calculation:

    CCR1 = (ARR + 1) * Duty / 100

Examples:

| Duty | CCR1 |
|------|------|
| 0% | 0 |
| 25% | 250 |
| 50% | 500 |
| 75% | 750 |
| 100% | 1000 |

### 3. Software Architecture

The Mini-ECU uses separate modules for application logic,
UART commands, motor control, and hardware access.

    PC UART Terminal
           |
           v
    uart.c / console.c
           |
           v
        ecu_app.c
       /         \
      v           v
    pwm_demo.c  motor_control.c
       \         /
        v       v
           pwm.c
             |
             v
       TIM15 CH1 / PB14
             |
             v
          LD3 LED

Main modules:

| Module | Responsibility |
|--------|----------------|
| console.c | Parse UART commands and percentages |
| ecu_app.c | Coordinate modules and select output mode |
| pwm_demo.c | Automatic and manual LED brightness |
| motor_control.c | Motor target, ramp, and stop logic |
| pwm.c | Hardware PWM driver |
| timer.c | Millisecond time reference |
| app_tasks.c | ECU state and periodic tasks |

Only one application module controls TIM15 at a time.

### 4. PWM Control

The PWM driver exposes functions to:
- Start PWM generation.
- Set a duty cycle between 0% and 100%.
- Read the stored duty cycle.
- Stop PWM generation.

The LED demonstration supports:

AUTO mode:
- Duty increases from 0% to 100%.
- Step size: 5 percentage points.
- Update period: 100 ms.

MANUAL mode:
- UART selects a fixed PWM percentage.
- Automatic progression is suspended.

### 5. Motor Control

Motor control uses two variables:

    s_target_duty
    s_applied_duty

Target duty represents the requested command.

Applied duty represents the current PWM command.

Ramp parameters:

    MOTOR_RAMP_PERIOD_MS = 100
    MOTOR_RAMP_STEP_PERCENT = 5

Example for a target of 80%:

    0 -> 5 -> 10 -> 15 -> ... -> 80%

The nominal transition time from 0% to 80% is 1.6 s.

Normal stop:
- Target duty is set to 0%.
- Applied duty decreases gradually.

ECU FAULT:
- Motor PWM is commanded to 0% without a ramp.
- New motor activation commands are rejected.

A 0% duty request does not guarantee an immediate
physical stop of a real motor.

### 6. UART Commands

| Command | Function |
|---------|----------|
| pwm 50 | Set manual PWM to 50% |
| pwm auto | Enable automatic PWM demonstration |
| motor 80 | Request 80% motor duty |
| motor 30 | Request 30% motor duty |
| motor stop | Request gradual stop |
| motor status | Display target and applied duty |
| status | Display ECU state |
| version | Display firmware version |

Invalid percentages outside 0-100 are rejected.

Mode switching from MOTOR to PWM DEMO is allowed
only when target and applied motor duty are zero.

### 7. Validation Results

The following functional tests were reported as successful
on the STM32 board with LD3 as the test output.

| Test | Description | Result |
|------|-------------|--------|
| MC-01 | ECU initialization | PASS |
| MC-02 | Motor acceleration | PASS |
| MC-03 | Motor status reporting | PASS |
| MC-04 | Motor deceleration | PASS |
| MC-05 | Gradual motor stop | PASS |
| MC-06 | PWM mode switching | PASS |
| MC-07 | Invalid command handling | PASS |
| MC-08 | B1-triggered ECU FAULT | PASS |

Functional validation: 8/8 tests passed.

TIM15 configuration and compare-register values
were also checked through STM32CubeIDE Debug.

The 1 kHz frequency is calculated from timer settings.
The physical output waveform was not measured using
an oscilloscope or logic analyzer.

### 8. AUTOSAR Classic Mapping

This project uses an AUTOSAR-inspired modular structure.

Application Layer:
- ECU application
- PWM demonstration
- Motor control
- UART command interpretation

BSW / MCAL conceptual equivalents:
- Pwm: hardware PWM driver
- Gpt: timer services
- Uart: UART peripheral driver

The implementation uses STM32 HAL and is not
a complete AUTOSAR Classic stack.

### 9. Conclusion

Hardware PWM control and motor-control application logic
were successfully implemented on the STM32 platform.

The project demonstrates:
- Timer-based PWM generation.
- Modular embedded C programming.
- UART command processing.
- Non-blocking acceleration and deceleration.
- Application mode management.
- ECU fault handling.

Future work includes physical waveform measurements,
integration of a suitable motor driver, motor current
monitoring, and closed-loop speed feedback.
