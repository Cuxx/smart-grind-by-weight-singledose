#pragma once

#include <Arduino.h>
#include <cstdint>

// Writes to the existing USB serial console and retains a bounded recent-log
// snapshot for read-only Wi-Fi diagnostics. The buffer is intentionally kept
// in RAM so normal logging never adds flash wear.
#if defined(__GNUC__)
#define SMART_GRIND_PRINTF_FORMAT __attribute__((format(printf, 1, 2)))
#else
#define SMART_GRIND_PRINTF_FORMAT
#endif
void diagnostic_log_printf(const char* format, ...) SMART_GRIND_PRINTF_FORMAT;
void diagnostic_log_write(const char* message);
String diagnostic_log_snapshot();
#undef SMART_GRIND_PRINTF_FORMAT

enum class DiagnosticUiStage : uint8_t {
    IDLE = 0,
    UI_EVENTS = 1,
    UI_MANAGER = 2,
    TOUCH_UPDATE = 3,
    TOUCH_RECOVER = 4,
    LV_TIMER = 5,
    DISPLAY_FLUSH = 6,
};

void diagnostic_init_boot_breadcrumbs();
void diagnostic_set_ui_stage(uint8_t stage);
uint8_t diagnostic_get_ui_stage();
uint8_t diagnostic_get_last_boot_ui_stage();
const char* diagnostic_get_last_lv_assert();
