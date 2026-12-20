if(CONFIG_ZMK_DISPLAY_STATUS_SCREEN_CUSTOM)
  zephyr_library()
  zephyr_library_sources(src/custom_status_screen.c)
  zephyr_library_include_directories(src)
  # cabeceras de ZMK (zmk/battery.h, zmk/display.h, ...)
  zephyr_library_include_directories(${APPLICATION_SOURCE_DIR}/include)
endif()

