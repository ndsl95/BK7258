set(incs .)
include("${CMAKE_CURRENT_LIST_DIR}/pcb1_2.cmake" OPTIONAL)
include("${CMAKE_CURRENT_LIST_DIR}/device_links.cmake" OPTIONAL)

set(srcs
    ap_main.c
    cst816_touch.c
    dashboard_model.c
    display_pref.c
    dashboard_extra_font.c
    bms_page.c
    bms_bluetooth_page.c
    hyperx_speedometer.c
    )

if(dashboard_device_links)
    list(APPEND srcs device_links/bms_ble.c device_links/ant_status.c device_links/fardriver.c)
    if(dashboard_pcb1_2)
        list(APPEND srcs device_links/binding_store.c)
    endif()
else()
    list(APPEND srcs bms_ble_offline.c)
endif()

if(dashboard_pcb1_2)
    list(APPEND srcs wheel_test.c dashboard_slide_cache.c sc7a20.c)
endif()
if(dashboard_bms_nor)
    list(APPEND srcs
        bms_nor_backdrop.c
        bms_spi_nor.c
        dashboard_font_nor_assets.c
        hyperx_nor_assets.c
        nor_asset_loader.c
        bms_bluetooth_font_nor.c
        lv_font_montserrat_14_nor.c
        lv_font_montserrat_20_nor.c
        )
else()
    list(APPEND srcs bms_bluetooth_font.c hyperx_assets.c)
endif()

if(dashboard_kaifeng)
    # Both Kaifeng builds use only their own artwork and glyphs.
    list(REMOVE_ITEM srcs bms_page.c hyperx_speedometer.c hyperx_nor_assets.c bms_nor_backdrop.c
         dashboard_extra_font.c dashboard_font_nor_assets.c bms_bluetooth_font_nor.c
         lv_font_montserrat_14_nor.c lv_font_montserrat_20_nor.c)
    if(NOT dashboard_kaifeng_nor)
        list(REMOVE_ITEM srcs bms_spi_nor.c nor_asset_loader.c)
    endif()
    list(APPEND srcs kaifeng.c)
endif()
if(dashboard_fuchun)
    list(REMOVE_ITEM srcs bms_page.c hyperx_nor_assets.c bms_nor_backdrop.c)
    list(APPEND srcs fuchun.c)
endif()
set(priv_req  media_service multimedia)

if ("${ARMINO_SOC}" STREQUAL "bk7258_ap")
    list(APPEND priv_req lvgl bk_display bk_cli media_service)
    if(dashboard_device_links)
        list(APPEND priv_req bk_bluetooth easy_flash)
    endif()
endif()

armino_component_register(SRCS "${srcs}" INCLUDE_DIRS "${incs}" PRIV_REQUIRES "${priv_req}"
)

target_compile_options(${COMPONENT_LIB} PRIVATE -Wno-unused-variable -O3)
if(dashboard_device_links)
    target_compile_definitions(${COMPONENT_LIB} PRIVATE DASHBOARD_DEVICE_LINKS)
endif()
if(dashboard_fuchun)
    target_compile_definitions(${COMPONENT_LIB} PRIVATE DASHBOARD_FUCHUN)
endif()
if(dashboard_kaifeng)
    target_compile_definitions(${COMPONENT_LIB} PRIVATE DASHBOARD_KAIFENG)
endif()
if(dashboard_kaifeng_nor)
    target_compile_definitions(${COMPONENT_LIB} PRIVATE DASHBOARD_KAIFENG_NOR)
endif()
if(dashboard_starry_five)
    target_compile_definitions(${COMPONENT_LIB} PRIVATE DASHBOARD_STARRY_FIVE)
endif()
if(dashboard_starry)
    target_compile_definitions(${COMPONENT_LIB} PRIVATE DASHBOARD_STARRY)
endif()
if(dashboard_pcb1_2)
    target_compile_definitions(${COMPONENT_LIB} PRIVATE DASHBOARD_PCB1_2)
endif()
if(dashboard_bms_nor)
    target_compile_definitions(${COMPONENT_LIB} PRIVATE DASHBOARD_BMS_NOR)
endif()
