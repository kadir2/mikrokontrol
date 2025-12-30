# CROSS COMPILER SETTING
SET(CMAKE_SYSTEM_NAME Generic)
CMAKE_MINIMUM_REQUIRED (VERSION 3.10.0)

# THE VERSION NUMBER
SET (Tutorial_VERSION_MAJOR 1)
SET (Tutorial_VERSION_MINOR 0)

# ENABLE ASM
ENABLE_LANGUAGE(ASM)

SET(CMAKE_STATIC_LIBRARY_PREFIX)
SET(CMAKE_STATIC_LIBRARY_SUFFIX)

SET(CMAKE_EXECUTABLE_LIBRARY_PREFIX)
SET(CMAKE_EXECUTABLE_LIBRARY_SUFFIX)

# CURRENT DIRECTORY
SET(ProjDirPath ${CMAKE_CURRENT_SOURCE_DIR})

SET(EXECUTABLE_OUTPUT_PATH ${ProjDirPath}/${CMAKE_BUILD_TYPE})
SET(LIBRARY_OUTPUT_PATH ${ProjDirPath}/${CMAKE_BUILD_TYPE})


project(lpc_i2c_interrupt_b2b_transfer_master)

set(MCUX_BUILD_TYPES debug release)

set(MCUX_SDK_PROJECT_NAME lpc_i2c_interrupt_b2b_transfer_master.elf)

if (NOT DEFINED SdkRootDirPath)
    SET(SdkRootDirPath ${ProjDirPath}/../../../../../../..)
endif()

include(${ProjDirPath}/flags.cmake)

add_executable(${MCUX_SDK_PROJECT_NAME} 
"${ProjDirPath}/../i2c_interrupt_b2b_transfer_master.c"
"${ProjDirPath}/../pin_mux.c"
"${ProjDirPath}/../pin_mux.h"
"${ProjDirPath}/../board.c"
"${ProjDirPath}/../board.h"
"${ProjDirPath}/../clock_config.c"
"${ProjDirPath}/../clock_config.h"
)

target_include_directories(${MCUX_SDK_PROJECT_NAME} PUBLIC
    ${ProjDirPath}/..
)

set(CMAKE_MODULE_PATH
    ${SdkRootDirPath}/devices/LPC824/utilities
    ${SdkRootDirPath}/devices/LPC824/utilities/debug_console_lite
    ${SdkRootDirPath}/devices/LPC824/drivers
    ${SdkRootDirPath}/devices/LPC824
    ${SdkRootDirPath}/components/uart
    ${SdkRootDirPath}/CMSIS/Core/Include
)

# include modules
include(utility_debug_console_lite_LPC824)

include(utility_assert_lite_LPC824)

include(driver_lpc_i2c_LPC824)

include(driver_common_LPC824)

include(driver_clock_LPC824)

include(driver_power_no_lib_LPC824)

include(driver_lpc_gpio_LPC824)

include(driver_inputmux_LPC824)

include(driver_swm_LPC824)

include(driver_syscon_LPC824)

include(device_LPC824_CMSIS_LPC824)

include(component_miniusart_adapter_LPC824)

include(device_LPC824_startup_LPC824)

include(driver_lpc_miniusart_LPC824)

include(driver_lpc_iocon_lite_LPC824)

include(driver_reset_LPC824)

include(CMSIS_Include_core_cm_LPC824)

include(driver_inputmux_connections_LPC824)

include(utilities_misc_utilities_LPC824)

include(driver_swm_connections_LPC824)

include(driver_syscon_connections_LPC824)

include(device_LPC824_system_LPC824)


IF(NOT DEFINED TARGET_LINK_SYSTEM_LIBRARIES)  
    SET(TARGET_LINK_SYSTEM_LIBRARIES "-lm -lc -lgcc -lnosys")  
ENDIF()  

TARGET_LINK_LIBRARIES(${MCUX_SDK_PROJECT_NAME} PRIVATE -Wl,--start-group)

target_link_libraries(${MCUX_SDK_PROJECT_NAME} PRIVATE ${TARGET_LINK_SYSTEM_LIBRARIES})

TARGET_LINK_LIBRARIES(${MCUX_SDK_PROJECT_NAME} PRIVATE -Wl,--end-group)


