# ESP-IDF PWMManager

A lightweight, object-oriented C++ component for ESP-IDF (v5.x+) that simplifies the complex MCPWM hardware peripheral. 

This library abstracts away the ESP32 MCPWM hierarchy (Timers -> Operators -> Comparators -> Generators) and provides a simple factory API to control DC Motors and Servos. It automatically shares MCPWM operators to maximize hardware utilization and includes real-time voltage compensation to keep DC motor speeds consistent as battery voltage drops.

## Features
* **ESP-IDF v5 Native**: Uses the modern `driver/mcpwm_*.h` API (no legacy driver warnings).
* **Hardware Optimization**: Automatically packs multiple PWM signals into shared MCPWM operators.
* **DC Motor Control (`MotorManager`)**: Control speed and direction using a PWM pin + 2 logic pins. Includes dead-time braking.
* **Voltage Compensation**: Automatically scales PWM duty cycles in real-time based on battery voltage readings to maintain consistent motor RPM.
* **Servo Control (`ServoManager`)**: Easily control servos by mapping angles directly to pulse widths.

## Hardware Limits (per Timer Group)
Because of the ESP32's internal MCPWM architecture, this library enforces the following maximums per Timer Group:
* **Max Operators**: 3
* **Max Motors/Servos**: 6 (2 comparators per operator)

---

## Installation

To use this in your ESP-IDF project, you can add it as a local component.

### Option 1: Using the `components` directory (Recommended)
If your project does not already have a `components` directory in its root, create one. Then, clone this repository into it:

```bash
mkdir -p components
cd components
git clone [https://github.com/yourusername/PWMManager.git](https://github.com/yourusername/PWMManager.git)
```
ESP-IDF will automatically find and build the component on your next `idf.py build`.

### Option 2: Using `EXTRA_COMPONENT_DIRS`
If you want to store this library outside of your project (e.g., in a shared folder for multiple projects), add the path to your project's top-level `CMakeLists.txt` before the `project()` call:

```cmake
cmake_minimum_required(VERSION 3.16)
include($ENV{IDF_PATH}/tools/cmake/project.cmake)

# Point this to the folder containing the PWMManager folder
set(EXTRA_COMPONENT_DIRS "path/to/shared/libraries") 

project(my_project)
```

---

## Usage Examples

### 1. Driving DC Motors with Voltage Compensation
```cpp
#include "MotorManager.hpp"

extern "C" void app_main() {
    // 1. Initialize the MotorManager
    // Params: Timer Group 0, 20kHz freq, Max Volts, Current Volts, Target Volts
    MotorManager motor_ctrl(0, 20000, 12.6f, 12.0f, 11.1f);
    motor_ctrl.start();

    // 2. Create a motor (Forward Pin, Reverse Pin, PWM Pin)
    Motor* left_motor = motor_ctrl.create_motor(GPIO_NUM_16, GPIO_NUM_17, GPIO_NUM_18);
    Motor* right_motor = motor_ctrl.create_motor(GPIO_NUM_19, GPIO_NUM_21, GPIO_NUM_22);

    if (left_motor != nullptr && right_motor != nullptr) {
        // Drive forward at ~50% speed (Max value is 32768)
        left_motor->set_direction(16384);
        right_motor->set_direction(16384);
        
        // Stop (short brake)
        vTaskDelay(pdMS_TO_TICKS(2000));
        left_motor->set_direction(0);
        
        // Drive in reverse
        vTaskDelay(pdMS_TO_TICKS(1000));
        left_motor->set_direction(-16384);
    }

    // 3. (Optional) Update voltage periodically to maintain consistent speed
    // float current_batt_v = read_adc_voltage();
    // motor_ctrl.update_voltage(current_batt_v);
}
```

### 2. Controlling Servos
```cpp
#include "ServoManager.hpp"

extern "C" void app_main() {
    // 1. Initialize the ServoManager
    // Params: Timer Group 1, 50Hz freq (standard for analog servos)
    ServoManager servo_ctrl(1, 50);
    servo_ctrl.start();

    // 2. Create a servo (PWM Pin, Max Angle, Min Pulse ms, Max Pulse ms)
    // Standard 180-degree servo, 500us (0.5ms) to 2500us (2.5ms) pulse
    Servo* arm_servo = servo_ctrl.create_servo(GPIO_NUM_4, 180, 0.5f, 2.5f);

    if (arm_servo != nullptr) {
        // Sweep the servo
        arm_servo->set_angle(0.0f);
        vTaskDelay(pdMS_TO_TICKS(1000));
        
        arm_servo->set_angle(90.0f);
        vTaskDelay(pdMS_TO_TICKS(1000));
        
        arm_servo->set_angle(180.0f);
    }
}
