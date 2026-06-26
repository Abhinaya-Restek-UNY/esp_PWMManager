idf_component_register(SRCS "PWMManager.cpp" "MotorManager.cpp" "ServoManager.cpp"
    INCLUDE_DIRS "include"
    REQUIRES esp_driver_mcpwm esp_driver_gpio
)
