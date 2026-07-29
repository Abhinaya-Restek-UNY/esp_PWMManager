/**
 * @file ServoManager.hpp
 * @brief Classes for managing standard servos via MCPWM.
 */

#pragma once
#include "PWMManager.hpp"
#include "driver/mcpwm_types.h"

class ServoManager; // Forward declaration

/**
 * @class Servo
 * @brief Represents a single servo motor driven by an MCPWM comparator.
 */
class Servo {
  friend class ServoManager;

protected:
  /**
   * @brief Constructs a new Servo object.
   * @param cmp Handle to the MCPWM comparator.
   * @param max_angle Maximum operational angle of the servo in degrees.
   * @param min_tick Timer tick equivalent to the minimum pulse width.
   * @param max_tick Timer tick equivalent to the maximum pulse width.
   */
  Servo(mcpwm_cmpr_handle_t cmp, uint16_t max_angle, uint32_t min_tick,
        uint32_t max_tick, bool reversed);

public:
  /**
   * @brief Actuates the servo to the specified angle.
   * @param angle The target angle in degrees (0.0 to max_angle).
   */
  void set_angle(float angle);

  uint16_t max_angle = 0; ///< Maximum rotational range of the servo in degrees.

private:
  bool is_reversed = false;
  mcpwm_cmpr_handle_t cmp; ///< Comparator handle for PWM control.
  double scale = 0;        ///< Modifier used to map degrees to timer ticks.
  uint32_t min_tick = 0;   ///< Base tick offset for 0 degrees.
};

/**
 * @class ServoManager
 * @brief Factory class for creating and managing multiple Servo objects.
 */
class ServoManager : public PWMManager {
public:
  using PWMManager::PWMManager; // Inherit base constructors

  /**
   * @brief Creates and registers a new Servo object.
   * @param PWM The GPIO pin connected to the servo's signal line.
   * @param max_angle The maximum physical angle range of the servo (e.g., 180).
   * @param min_pulse_ms Minimum pulse width in milliseconds (e.g., 0.5 for
   * 500us).
   * @param max_pulse_ms Maximum pulse width in milliseconds (e.g., 2.5 for
   * 2500us).
   * @return Pointer to the newly created Servo, or nullptr if hardware limits
   * are exceeded.
   */
  Servo *create_servo(gpio_num_t PWM, uint16_t max_angle, float min_pulse_ms,
                      float max_pulse_ms, bool reversed = false);

private:
  ll<Servo> *last_serv =
      nullptr; ///< Tail of the internally tracked Servo list.
};
