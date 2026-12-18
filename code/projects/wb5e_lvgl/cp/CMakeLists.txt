set(incs .)
include("${CMAKE_CURRENT_LIST_DIR}/../ap/pcb1_2.cmake" OPTIONAL)

set(srcs
    cp_main.c
    temperature_cli.c
    )

armino_component_register(SRCS "${srcs}" INCLUDE_DIRS "${incs}" PRIV_REQUIRES bk_cli)

# Change the clock at the SDK's post-detection step, before AP boot.
if(dashboard_psram_160)
    target_compile_definitions(${COMPONENT_LIB} PRIVATE DASHBOARD_PSRAM_160)
    target_link_options(${COMPONENT_LIB} INTERFACE "-Wl,--wrap=psram_hal_set_default_clk")
endif()

if(dashboard_pcb1_2)
    target_compile_definitions(${COMPONENT_LIB} PRIVATE DASHBOARD_PCB1_2)
endif()
