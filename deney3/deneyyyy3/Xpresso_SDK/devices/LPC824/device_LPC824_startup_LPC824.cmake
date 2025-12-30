include_guard()
message("device_LPC824_startup component is included.")

target_sources(${MCUX_SDK_PROJECT_NAME} PRIVATE
    ${CMAKE_CURRENT_LIST_DIR}/gcc/startup_LPC824.S
)


include(device_LPC824_system_LPC824)

