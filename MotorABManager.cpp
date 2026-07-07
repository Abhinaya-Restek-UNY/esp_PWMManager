/**
 * @file MotorABManager.cpp
 * @brief Implementation of the MotorAB and MotorABManager classes with
 * optimized operator packing.
 */

#include "MotorABManager.hpp"
#include "driver/gpio.h"
#include "driver/mcpwm_cmpr.h"
#include "freertos/FreeRTOS.h"

MotorAB::MotorAB(mcpwm_cmpr_handle_t A, mcpwm_cmpr_handle_t B, double scale)
    : A(A), B(B), scale(scale) {
  // Ensure the motor begins in an inactive, neutral state
  this->set_direction(0);
}

void MotorAB::set_direction(int16_t direction) {
  // Neutral state: Pull both A and B to 0 to stop driving the motor coils
  if (direction == 0) {
    ESP_ERROR_CHECK(mcpwm_comparator_set_compare_value(this->A, 0));
    ESP_ERROR_CHECK(mcpwm_comparator_set_compare_value(this->B, 0));
    return;
  }

  // Calculate the scaled duty cycle ticks based on requested speed [0 to 32768]
  uint16_t speed = (uint32_t)((float)abs(direction) * this->scale);

  if (direction > 0) {
    // Forward: Ensure B is fully off before asserting a PWM duty on channel A
    ESP_ERROR_CHECK(mcpwm_comparator_set_compare_value(this->B, 0));
    ESP_ERROR_CHECK(mcpwm_comparator_set_compare_value(this->A, speed));
  } else {
    // Reverse: Ensure A is fully off before asserting a PWM duty on channel B
    ESP_ERROR_CHECK(mcpwm_comparator_set_compare_value(this->A, 0));
    ESP_ERROR_CHECK(mcpwm_comparator_set_compare_value(this->B, speed));
  }
}

void MotorAB::update_scale(double new_scale, uint16_t max_period) {
  this->scale = new_scale;
  // Safety guard: Prevent calculated ticks from surpassing hardware period
  // boundaries
  if ((32768.0 * this->scale) > max_period) {
    this->scale = (double)max_period / 32768.0;
  }
}

MotorABManager::MotorABManager(int timer_group_id, unsigned int frequency,
                               float max_voltage, float current_voltage,
                               float target_voltage)
    : PWMManager(timer_group_id, frequency), max_voltage(max_voltage),
      current_voltage(current_voltage), target_voltage(target_voltage) {}

MotorAB *MotorABManager::create_motor(gpio_num_t PWM_A, gpio_num_t PWM_B) {
  // Ensure there are at least 2 free hardware comparator slots remaining out of
  // the 6 total maximum
  if (this->total_mcpwm > MAX_PWM - 2) {
    return nullptr;
  }

  // Determine voltage compensation factor ratios
  double voltage_ratio = (double)this->target_voltage / this->current_voltage;
  double base_scale = (double)this->period / 32768.0;
  double final_scale = base_scale * voltage_ratio;

  if ((32768.0 * final_scale) > this->period) {
    final_scale = (double)this->period / 32768.0;
  }

  /*
   * ARCHITECTURE CRITICAL CRITERIA:
   * To achieve packing optimization, we split calls apart manually.
   * `create_pwm` looks at `this->total_mcpwm % 2`. By updating the counter
   * sequentially between lines, we ensure that both lines land on the exact
   * same underlying hardware Operator.
   */
  mcpwm_cmpr_handle_t cmpA = create_pwm(PWM_A);
  this->total_mcpwm++; // Increment allows cmpB to link as the second channel
                       // pair index on Operator A

  mcpwm_cmpr_handle_t cmpB = create_pwm(PWM_B);
  this->total_mcpwm++; // Closes allocation sequence safely

  // Instantiate the independent high-level object wrapping these hardware pairs
  MotorAB *new_motor = new MotorAB(cmpA, cmpB, final_scale);

  // Track allocation reference node locally within custom tracking arrays
  push_node(&last_motor, new_motor);

  return new_motor;
}

void MotorABManager::update_voltage(float voltage) {
  // Prevent division or zero scaling errors
  if (voltage <= 0.1f) {
    voltage = 0.1f;
  }

  this->current_voltage = voltage;

  double voltage_ratio = (double)this->target_voltage / this->current_voltage;
  double base_scale = (double)this->period / 32768.0;
  double new_scale = base_scale * voltage_ratio;

  // Propagate the updated scaling envelope down the structural collection
  // matrix
  ll<MotorAB> *curr = last_motor;
  while (curr != nullptr) {
    if (curr->data != nullptr) {
      curr->data->update_scale(new_scale, this->period);
    }
    curr = curr->prev;
  }
}
