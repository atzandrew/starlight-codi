/* starlight-codi: LVGL 9.6 configuration. Anything not set here keeps the
 * LVGL default from lv_conf_internal.h. */
#ifndef LV_CONF_H
#define LV_CONF_H

#define LV_COLOR_FORMAT_DEFAULT LV_COLOR_FORMAT_RGB565

#define LV_USE_STDLIB_MALLOC    LV_STDLIB_BUILTIN
#define LV_USE_STDLIB_STRING    LV_STDLIB_BUILTIN
#define LV_USE_STDLIB_SPRINTF   LV_STDLIB_BUILTIN
#define LV_MEM_SIZE             (64 * 1024U)

#define LV_USE_OS               LV_OS_NONE
#define LV_DEF_REFR_PERIOD      16
#define LV_DPI_DEF              200

#define LV_USE_LOG              0

/* STM32 DMA2D for fills and image blits (polled, no OS) */
#define LV_USE_DRAW_DMA2D           1
#define LV_DRAW_DMA2D_HAL_INCLUDE   "stm32l4xx_hal.h"
#define LV_USE_DRAW_DMA2D_INTERRUPT 0

/* Frame rate and CPU load overlay (B2 measurement) */
#define LV_USE_SYSMON           1
#define LV_USE_PERF_MONITOR     1
#define LV_USE_PERF_MONITOR_POS LV_ALIGN_BOTTOM_RIGHT
#define LV_USE_ASSERT_NULL          1
#define LV_USE_ASSERT_MALLOC        1

#define LV_FONT_MONTSERRAT_14   1
#define LV_FONT_MONTSERRAT_16   1
#define LV_FONT_MONTSERRAT_48   1
#define LV_FONT_DEFAULT         &lv_font_montserrat_16

#define LV_BUILD_EXAMPLES       0
#define LV_BUILD_DEMOS          0

#endif
