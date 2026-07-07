/**
 * @file MotorABManager.hpp
 * @brief Object-oriented interface for controlling dual-PWM DC motors with
 * hardware operator sharing.
 */

#pragma once
#include "PWMManager.hpp"
#include "soc/gpio_num.h"

class MotorABManager;

/**
 * @class MotorAB
 * @brief Represents a single DC motor controlled using two PWM lines (A and B).
 * * This control method is typical for dual-input motor driver ICs such as the
 * MX1508, DRV8833, or HR8833, where the speed and direction are both determined
 * by pulsing one line while holding the other low.
 */
class MotorAB {
  friend class MotorABManager;

protected:
  /**
   * @brief Hidden constructor managed exclusively by MotorABManager.
   * @param A Hardware MCPWM comparator handle assigned to the PWM_A pin.
   * @param B Hardware MCPWM comparator handle assigned to the PWM_B pin.
   * @param scale Internal duty cycle scaler based on voltage compensation
   * profiles.
   */
  MotorAB(mcpwm_cmpr_handle_t A, mcpwm_cmpr_handle_t B, double scale);

public:
  /**
   * @brief Adjusts the speed and rotational direction of the motor.
   * @param direction An integer representing speed and polarity.
   * - `0`: Complete stop (both outputs pulled low / coast or slow brake).
   * - `> 0`: Drives forward. Range [1 to 32768].
   * - `< 0`: Drives backward. Range [-1 to -32768].
   */
  void set_direction(int16_t direction);

  /**
   * @brief Adjusts the scaling multiplier used for voltage scaling
   * calculations.
   * @param new_scale The computed ratio based on the updated battery pack cell
   * readings.
   * @param max_period The ceiling value defined by the hardware timer limits.
   */
  void update_scale(double new_scale, uint16_t max_period);

private:
  int16_t prev; ///< Stored historical state context for deadtime optimizations.
  mcpwm_cmpr_handle_t A; ///< Comparator handle for state A channel logic.
  mcpwm_cmpr_handle_t B; ///< Comparator handle for state B channel logic.
  double scale = 1; ///< Combined factor for normal operating period values.
};

/**
 * @class MotorABManager
 * @brief Hardware allocator and factory manager for groups of dual-PWM MotorAB
 * instances.
 * * Inherits from PWMManager. This class safely splits single MCPWM hardware
 * operators across pairs of independent hardware comparators to generate
 * synchronized dual-PWM output channels.
 */
class MotorABManager : public PWMManager {
public:
  /**
   * @brief Initializes a Dual-PWM driven group array on a targeted MCPWM timer
   * block.
   * @param timer_group_id The target hardware peripheral identifier (typically
   * 0 or 1).
   * @param frequency Desired carrier frequency for the motor outputs in Hz
   * (e.g., 20000 for 20kHz).
   * @param max_voltage Absolute voltage threshold safe for the connected
   * hardware motor coils.
   * @param current_voltage Initial measured source/battery voltage layout
   * configuration.
   * @param target_voltage Base normalization reference voltage point for
   * consistency calculations.
   */
  MotorABManager(int timer_group_id, unsigned int frequency, float max_voltage,
                 float current_voltage, float target_voltage);

  /**
   * @brief Factory method that builds a standalone dual-line controlled motor
   * module.
   * * Instantiates sequential hardware comparators and explicitly forces them
   * to pack into a single shared hardware MCPWM operator block, maximizing
   * efficiency.
   * * @param PWM_A Target GPIO pin for forward logic channel lines.
   * @param PWM_B Target GPIO pin for reverse logic channel lines.
   * @return MotorAB* Reference to the newly mapped instance, or `nullptr` if
   * hardware limits are exceeded.
   */
  MotorAB *create_motor(gpio_num_t PWM_A, gpio_num_t PWM_B);

  /**
   * @brief Updates all child motor scaling factors live based on fresh ADC
   * voltage evaluations.
   * @param voltage The newest read potential across raw supply rails.
   */
  void update_voltage(float voltage);

private:
  float max_voltage;     ///< Maximum operational ceiling system bounds.
  float current_voltage; ///< Current actual source rail tracking.
  float target_voltage;  ///< Normalization reference voltage target.
  ll<MotorAB> *last_motor = nullptr; ///< Pointer tracking internal references.
};
