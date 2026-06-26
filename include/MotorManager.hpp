/**
 * @file MotorManager.hpp
 * @brief Classes for managing DC motors and global voltage scaling.
 */

#pragma once
#include "PWMManager.hpp"
#include "soc/gpio_num.h"

class MotorManager; // Forward declaration

/**
 * @class Motor
 * @brief Represents a single DC motor driven by an MCPWM comparator and two
 * directional GPIOs.
 */
class Motor {
  friend class MotorManager;

protected:
  /**
   * @brief Constructs a new Motor object.
   * @param cmp Handle to the configured MCPWM comparator.
   * @param A GPIO pin for the forward direction logic.
   * @param B GPIO pin for the reverse direction logic.
   * @param scale Duty cycle scaling factor to compensate for voltage levels.
   */
  Motor(mcpwm_cmpr_handle_t cmp, gpio_num_t A, gpio_num_t B, double scale);

public:
  /**
   * @brief Sets the motor's operating speed and direction.
   * @param direction Speed and direction (-MAX_PWM_VALUE to MAX_PWM_VALUE).
   * Positive values drive forward, negative reverse, 0 short brakes.
   */
  void set_direction(int16_t direction);

  /**
   * @brief Updates the motor's scaling factor in real-time.
   * @param new_scale The updated scaling multiplier.
   * @param max_period The absolute maximum timer period allowed.
   */
  void update_scale(double new_scale, uint16_t max_period);

private:
  int16_t prev;            ///< Reserved for previous state tracking
  gpio_num_t A;            ///< Forward direction GPIO
  gpio_num_t B;            ///< Reverse direction GPIO
  mcpwm_cmpr_handle_t cmp; ///< Comparator handle for PWM control
  double scale = 1;        ///< Current scaling modifier based on voltage
  int8_t polarity =
      0; ///< Current active polarity (1: Forward, -1: Reverse, 0: Stopped)

  /**
   * @brief Updates the MCPWM comparator to match the target speed magnitude.
   * @param direction Target speed and direction.
   */
  void set_speed(int16_t direction);

  /**
   * @brief Configures the directional GPIO logic pins and handles dead-time
   * braking.
   * @param direction Target speed and direction.
   */
  void set_polarity(int16_t direction);
};

/**
 * @class MotorManager
 * @brief Factory class for creating and managing multiple DC Motor objects.
 */
class MotorManager : public PWMManager {
public:
  /**
   * @brief Constructs a new MotorManager with voltage compensation tracking.
   * @param timer_group_id MCPWM hardware group ID.
   * @param frequency Base PWM frequency in Hz.
   * @param max_voltage Absolute maximum voltage the motor driver can handle.
   * @param current_voltage Initial measured battery voltage.
   * @param target_voltage The nominal target voltage to operate the motors at.
   */
  MotorManager(int timer_group_id, unsigned int frequency, float max_voltage,
               float current_voltage, float target_voltage);

  /**
   * @brief Creates and registers a new Motor object.
   * @param GPIO_A Forward logic pin.
   * @param GPIO_B Reverse logic pin.
   * @param PWM PWM speed control pin.
   * @return Pointer to the newly created Motor, or nullptr if hardware limits
   * are exceeded.
   */
  Motor *create_motor(gpio_num_t GPIO_A, gpio_num_t GPIO_B, gpio_num_t PWM);

  /**
   * @brief Updates the active voltage profile, adjusting PWM scales across all
   * registered motors.
   * @param voltage The latest real-time battery voltage measurement.
   */
  void update_voltage(float voltage);

private:
  float max_voltage;     ///< Maximum allowable voltage.
  float current_voltage; ///< Latest logged battery voltage.
  float target_voltage;  ///< Desired operating voltage base.
  ll<Motor> *last_motor =
      nullptr; ///< Tail of the internally tracked Motor list.
};
