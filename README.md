# ESP-IDF PWMManager

A lightweight, object-oriented C++ component for ESP-IDF (v5.x+) that simplifies the complex MCPWM hardware peripheral. 

This library abstracts away the ESP32 MCPWM hierarchy (Timers -> Operators -> Comparators -> Generators) and provides a simple factory API to control different variants of DC Motors and Servos. It automatically shares MCPWM operators to maximize hardware utilization and includes real-time voltage compensation to keep DC motor speeds consistent as battery voltage drops.

## Features
* **ESP-IDF v5 Native**: Uses the modern `driver/mcpwm_*.h` API (no legacy driver warnings).
* **Hardware Optimization**: Automatically packs multiple PWM signals into shared hardware MCPWM operators.
* **Standard Motor Control (`MotorManager`)**: Control speed and direction using a single dedicated PWM speed pin + 2 digital directional logic pins. Includes dead-time braking.
* **Dual-PWM Motor Control (`MotorABManager`)**: Control speed and direction using exactly 2 PWM signals directly mapped to drivers like the **MX1508, DRV8833, or HR8833**.
* **Voltage Compensation**: Automatically scales PWM duty cycles in real-time based on battery voltage readings to maintain consistent motor RPM across various motor components.
* **Servo Control (`ServoManager`)**: Easily control servos by mapping angles directly to pulse widths.

## Hardware Limits (per Timer Group)
Because of the ESP32's internal MCPWM architecture, this library enforces the following maximum limits per Timer Group:
* **Max Operators**: 3
* **Max Output Channels**: 6 (2 comparators per operator)
* **Maximum Motor Capacity**:
  * Up to **6 standard motors** using `MotorManager` (1 PWM pin each).
  * Up to **3 dual-PWM motors** using `MotorABManager` (2 PWM pins each).

---

## Installation

To use this in your ESP-IDF project, add it as a local component.

### Option 1: Using the `components` directory (Recommended)
If your project does not already have a `components` directory in its root, create one. Then, clone this repository into it:

```bash
mkdir -p components
cd components
git clone [https://github.com/yourusername/PWMManager.git](https://github.com/yourusername/PWMManager.git)
```
ESP-IDF will automatically find and build the component on your next `idf.py build`.

### Option 2: Using `EXTRA_COMPONENT_DIRS`
If you want to store this library outside of your project, add the path to your project's top-level `CMakeLists.txt` before the `project()` call:

```cmake
cmake_minimum_required(VERSION 3.16)
include($ENV{IDF_PATH}/tools/cmake/project.cmake)

# Point this to the folder containing the PWMManager folder
set(EXTRA_COMPONENT_DIRS "path/to/shared/libraries") 

project(my_project)
```

---

## Usage Examples

### 1. Driving DC Motors with Voltage Compensation (1 PWM + 2 Logic Pins)
```cpp
#include "MotorManager.hpp"

extern "C" void app_main() {
    // Initialize the MotorManager (Timer Group 0, 20kHz, Max 12.6V, Current 12.0V, Target 11.1V)
    MotorManager motor_ctrl(0, 20000, 12.6f, 12.0f, 11.1f);
    motor_ctrl.start();

    // Create a motor (Forward Pin, Reverse Pin, PWM Pin)
    Motor* left_motor = motor_ctrl.create_motor(GPIO_NUM_16, GPIO_NUM_17, GPIO_NUM_18);

    if (left_motor != nullptr) {
        left_motor->set_direction(16384); // Drive forward at ~50% speed (Max input value is 32768)
        vTaskDelay(pdMS_TO_TICKS(2000));
        left_motor->set_direction(0);      // Stop (short brake configuration)
    }
}
```

### 2. Driving Dual-PWM DC Motors (MX1508 / DRV8833 - 2 PWM Pins)
```cpp
#include "MotorABManager.hpp"

extern "C" void app_main() {
    // Initialize the MotorABManager (Timer Group 0, 20kHz, Max 8.4V, Current 7.4V, Target 6.0V)
    MotorABManager motor_ctrl(0, 20000, 8.4f, 7.4f, 6.0f);
    motor_ctrl.start();

    // Create a dual-PWM motor using exactly two pins directly mapped to the H-bridge inputs
    MotorAB* drive_motor = motor_ctrl.create_motor(GPIO_NUM_18, GPIO_NUM_19);

    if (drive_motor != nullptr) {
        drive_motor->set_direction(16384);  // Pulsate PWM_A, hold PWM_B at zero (Forward)
        vTaskDelay(pdMS_TO_TICKS(2000));

        drive_motor->set_direction(-16384); // Hold PWM_A at zero, pulsate PWM_B (Reverse)
        vTaskDelay(pdMS_TO_TICKS(2000));

        drive_motor->set_direction(0);      // Hold both lines at zero (Stop)
    }
}
```

### 3. Controlling Servos
```cpp
#include "ServoManager.hpp"

extern "C" void app_main() {
    // Initialize the ServoManager (Timer Group 1, 50Hz frequency standard for analog servos)
    ServoManager servo_ctrl(1, 50);
    servo_ctrl.start();

    // Create a servo (PWM Pin, Max Angle, Min Pulse ms, Max Pulse ms)
    Servo* arm_servo = servo_ctrl.create_servo(GPIO_NUM_4, 180, 0.5f, 2.5f);

    if (arm_servo != nullptr) {
        arm_servo->set_angle(0.0f);
        vTaskDelay(pdMS_TO_TICKS(1000));
        arm_servo->set_angle(90.0f);
    }
}
```
