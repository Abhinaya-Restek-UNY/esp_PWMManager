/**
 * @file PWMManager.hpp
 * @brief Base class for managing the ESP32 MCPWM peripheral.
 */

#pragma once

#include "driver/mcpwm_timer.h"
#include "soc/gpio_num.h"

// --- Hardware Limits & Configuration ---

/// ESP32 supports a maximum of 3 MCPWM operators per group
#define MAX_OPERATOR 3
/// Each operator has 2 comparators (can control 2 PWM signals)
#define MAX_COMPARATORS_PER_OPERATOR 2
/// Each operator has 2 generators (ties comparator to an actual GPIO)
#define MAX_GENERATORS_PER_OPERATOR 2
/// Maximum total motors supported (3 operators * 2 comparators)
#define MAX_PWM 6
/// The abstract maximum PWM value passed from user-space (15-bit logic)
#define MAX_PWM_VALUE 32768

/**
 * @class PWMManager
 * @brief Manages the MCPWM peripheral on the ESP32 to control multiple PWM
 * signals.
 * * The ESP-IDF v5 MCPWM API requires a specific hierarchy:
 * 1 Timer -> drives -> N Operators -> which contain -> Comparators & Generators
 * -> output to GPIO. This class acts as a factory, abstracting away the complex
 * setup and automatically sharing Operators between motors to maximize hardware
 * utilization.
 */
class PWMManager {
public:
  /**
   * @brief Configures the main MCPWM timer that will drive all child motors.
   * @param timer_group_id The MCPWM hardware group to use (usually 0 or 1).
   * @param frequency The desired base PWM frequency in Hz.
   */
  PWMManager(int timer_group_id, unsigned int frequency);

  /**
   * @brief Enables and starts the global MCPWM timer.
   */
  void start();

protected:
  /**
   * @brief Allocates and configures a new MCPWM comparator and generator.
   * @param PWM The GPIO pin number to route the PWM signal to.
   * @return A handle to the newly created MCPWM comparator.
   */
  mcpwm_cmpr_handle_t create_pwm(gpio_num_t PWM);

  /**
   * @brief A generic Doubly Linked List node struct used internally for memory
   * tracking.
   * @tparam T The hardware handle or object type.
   */
  template <typename T> struct ll {
    ll *prev;
    T *data;
    ll *next;
  };

  // --- Linked List Tails ---
  ll<mcpwm_oper_t> *last_operator = nullptr;   ///< Tail of the operator list
  ll<mcpwm_cmpr_t> *last_comparator = nullptr; ///< Tail of the comparator list
  ll<mcpwm_gen_t> *last_generator = nullptr;   ///< Tail of the generator list

  // --- Hardware Counters ---
  int8_t total_operator = 0;   ///< Total operators currently allocated
  int8_t total_comparator = 0; ///< Total comparators currently allocated
  int8_t total_generator = 0;  ///< Total generators currently allocated
  int8_t total_mcpwm = 0;      ///< Total active PWM signals mapped

  unsigned int frequency; ///< Operational frequency in Hz
  uint16_t period = 0;    ///< Calculated timer period in ticks

  // --- Global Timer Handles ---
  mcpwm_timer_handle_t timer_handle; ///< The master timer driving all operators
  mcpwm_timer_config_t
      timer_config; ///< Stored config so operators know which group to bind to

  /**
   * @brief Helper to append a new data node to the internal tracking linked
   * lists.
   * @tparam T Data type of the node.
   * @param tail Pointer to the tail pointer of the list.
   * @param new_data The data to store.
   */
  template <typename T> void push_node(ll<T> **tail, T *new_data) {
    ll<T> *newNode = new ll<T>{*tail, new_data, nullptr};
    if (*tail != nullptr) {
      (*tail)->next = newNode;
    }
    *tail = newNode;
  }
};
