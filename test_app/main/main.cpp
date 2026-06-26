#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"
#include "MotorManager.hpp"
#include "ServoManager.hpp"

static const char *TAG = "TEST_APP";

extern "C" void app_main(void) {
    ESP_LOGI(TAG, "Starting PWMManager Test App...");

    // ==========================================
    // 1. Test MotorManager (Timer Group 0)
    // ==========================================
    ESP_LOGI(TAG, "Initializing MotorManager...");
    // 20kHz, Max 12.6V, Current 12.0V, Target 11.1V
    MotorManager motor_ctrl(0, 20000, 12.6f, 12.0f, 11.1f);
    motor_ctrl.start();

    // Create a test motor on arbitrary pins (e.g., A=16, B=17, PWM=18)
    Motor* test_motor = motor_ctrl.create_motor(GPIO_NUM_16, GPIO_NUM_17, GPIO_NUM_18);
    
    if (test_motor != nullptr) {
        ESP_LOGI(TAG, "Motor created successfully. Testing forward driving...");
        test_motor->set_direction(16384); // ~50% speed forward
        vTaskDelay(pdMS_TO_TICKS(2000));

        ESP_LOGI(TAG, "Testing short brake...");
        test_motor->set_direction(0);
        vTaskDelay(pdMS_TO_TICKS(1000));

        ESP_LOGI(TAG, "Testing reverse driving...");
        test_motor->set_direction(-16384); // ~50% speed reverse
        vTaskDelay(pdMS_TO_TICKS(2000));

        test_motor->set_direction(0);
    } else {
        ESP_LOGE(TAG, "Failed to create motor!");
    }

    // ==========================================
    // 2. Test ServoManager (Timer Group 1)
    // ==========================================
    ESP_LOGI(TAG, "Initializing ServoManager...");
    // 50Hz for standard analog servos
    ServoManager servo_ctrl(1, 50);
    servo_ctrl.start();

    // Create a test servo on pin 4 (180 deg max, 0.5ms - 2.5ms pulse)
    Servo* test_servo = servo_ctrl.create_servo(GPIO_NUM_4, 180, 0.5f, 2.5f);

    if (test_servo != nullptr) {
        ESP_LOGI(TAG, "Servo created successfully. Testing angles...");
        
        test_servo->set_angle(0.0f);
        vTaskDelay(pdMS_TO_TICKS(1000));
        
        test_servo->set_angle(90.0f);
        vTaskDelay(pdMS_TO_TICKS(1000));
        
        test_servo->set_angle(180.0f);
        vTaskDelay(pdMS_TO_TICKS(1000));
        
        test_servo->set_angle(0.0f);
    } else {
        ESP_LOGE(TAG, "Failed to create servo!");
    }

    ESP_LOGI(TAG, "Tests completed successfully!");
}
