cmake_minimum_required(VERSION 3.16)
include($ENV{IDF_PATH}/tools/cmake/project.cmake)

# This tells the project to treat the parent folder as a component
set(EXTRA_COMPONENT_DIRS "../") 

project(pwm_test)
