# Register the main component and its source files
# Note: Using an explicit list is safer for ESP-IDF to ensure 
# exactly what is being compiled.

idf_component_register(
    SRCS
        "main.c"
        "rumba_comms.c"
        "rumba_uart.c"
        "ui/screens/screen_startup.c"
        "ui/screens/screen_menu.c"
        "ui/screens/screen_operate.c"
        "ui/screens/screen_diagnostics.c"  # <--- RESTORED
        "ui/screens/screen_service.c"
    INCLUDE_DIRS
        "."                                # Root main folder
        "ui"                               # UI base folder
        "ui/screens"                       # Individual screen headers
)

# Fix for LVGL simple include (Required for Waveshare BSP compatibility)
# This ensures lvgl.h can be included as #include "lvgl.h" 
idf_component_get_property(LVGL_LIB lvgl__lvgl COMPONENT_LIB)
target_compile_options(${LVGL_LIB} PRIVATE -DLV_LVGL_H_INCLUDE_SIMPLE)