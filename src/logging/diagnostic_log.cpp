#include "diagnostic_log.h"

#include <cstdarg>
#include <cstring>
#include <esp_system.h>

namespace {

constexpr size_t DIAGNOSTIC_LOG_CAPACITY = 4096;
char recent_log[DIAGNOSTIC_LOG_CAPACITY];
size_t write_position = 0;
size_t retained_size = 0;
portMUX_TYPE log_mutex = portMUX_INITIALIZER_UNLOCKED;

#if !defined(SMART_GRIND_SIM)
constexpr uint32_t kBreadcrumbMagic = 0x53474257UL; // "SGBW"
struct RtcCrashBreadcrumbs {
    uint32_t magic;
    uint8_t ui_stage;
    uint32_t lv_assert_line;
    char lv_assert_file[48];
};
RTC_NOINIT_ATTR RtcCrashBreadcrumbs g_rtc_breadcrumbs;
#endif

uint8_t g_last_boot_ui_stage = 0;
char g_last_lv_assert[64] = "";

void retain_message(const char* message, size_t length) {
    if (!message || length == 0) return;
    portENTER_CRITICAL(&log_mutex);
    for (size_t i = 0; i < length; ++i) {
        recent_log[write_position] = message[i];
        write_position = (write_position + 1) % DIAGNOSTIC_LOG_CAPACITY;
        if (retained_size < DIAGNOSTIC_LOG_CAPACITY) ++retained_size;
    }
    portEXIT_CRITICAL(&log_mutex);
}

const char* basename_ptr(const char* path) {
    if (!path) return "";
    const char* slash = strrchr(path, '/');
    const char* bslash = strrchr(path, '\\');
    const char* base = slash > bslash ? slash : bslash;
    return base ? (base + 1) : path;
}
}  // namespace

void diagnostic_log_write(const char* message) {
    if (!message) return;
    Serial.print(message);
    retain_message(message, strlen(message));
}

void diagnostic_log_printf(const char* format, ...) {
    if (!format) return;
    char message[512];
    va_list args;
    va_start(args, format);
    const int written = vsnprintf(message, sizeof(message), format, args);
    va_end(args);
    if (written <= 0) return;
    const size_t length = static_cast<size_t>(written) < sizeof(message)
                              ? static_cast<size_t>(written)
                              : sizeof(message) - 1;
    Serial.write(reinterpret_cast<const uint8_t*>(message), length);
    retain_message(message, length);
}

String diagnostic_log_snapshot() {
    char snapshot[DIAGNOSTIC_LOG_CAPACITY + 1];
    size_t size = 0;
    size_t start = 0;
    portENTER_CRITICAL(&log_mutex);
    size = retained_size;
    start = (write_position + DIAGNOSTIC_LOG_CAPACITY - retained_size) %
            DIAGNOSTIC_LOG_CAPACITY;
    for (size_t i = 0; i < size; ++i) {
        snapshot[i] = recent_log[(start + i) % DIAGNOSTIC_LOG_CAPACITY];
    }
    portEXIT_CRITICAL(&log_mutex);
    snapshot[size] = '\0';
    return String(snapshot);
}

void diagnostic_init_boot_breadcrumbs() {
#if !defined(SMART_GRIND_SIM)
    if (g_rtc_breadcrumbs.magic == kBreadcrumbMagic) {
        g_last_boot_ui_stage = g_rtc_breadcrumbs.ui_stage;
        if (g_rtc_breadcrumbs.lv_assert_file[0] != '\0') {
            g_rtc_breadcrumbs.lv_assert_file[sizeof(g_rtc_breadcrumbs.lv_assert_file) - 1] = '\0';
            snprintf(g_last_lv_assert, sizeof(g_last_lv_assert), "%s:%lu",
                     g_rtc_breadcrumbs.lv_assert_file,
                     static_cast<unsigned long>(g_rtc_breadcrumbs.lv_assert_line));
        } else {
            g_last_lv_assert[0] = '\0';
        }
    } else {
        g_last_boot_ui_stage = 0;
        g_last_lv_assert[0] = '\0';
    }
    g_rtc_breadcrumbs.magic = kBreadcrumbMagic;
    g_rtc_breadcrumbs.ui_stage = 0;
    g_rtc_breadcrumbs.lv_assert_line = 0;
    g_rtc_breadcrumbs.lv_assert_file[0] = '\0';
#endif
}

void diagnostic_set_ui_stage(uint8_t stage) {
#if !defined(SMART_GRIND_SIM)
    g_rtc_breadcrumbs.ui_stage = stage;
#else
    (void)stage;
#endif
}

uint8_t diagnostic_get_ui_stage() {
#if !defined(SMART_GRIND_SIM)
    return g_rtc_breadcrumbs.ui_stage;
#else
    return 0;
#endif
}

uint8_t diagnostic_get_last_boot_ui_stage() {
    return g_last_boot_ui_stage;
}

const char* diagnostic_get_last_lv_assert() {
    return g_last_lv_assert;
}

extern "C" void sg_lv_assert_handler(const char* file, int line) {
#if !defined(SMART_GRIND_SIM)
    static volatile bool handling = false;
    if (handling) {
        esp_restart();
    }
    handling = true;
    const char* base = basename_ptr(file);
    g_rtc_breadcrumbs.magic = kBreadcrumbMagic;
    strncpy(g_rtc_breadcrumbs.lv_assert_file, base, sizeof(g_rtc_breadcrumbs.lv_assert_file) - 1);
    g_rtc_breadcrumbs.lv_assert_file[sizeof(g_rtc_breadcrumbs.lv_assert_file) - 1] = '\0';
    g_rtc_breadcrumbs.lv_assert_line = static_cast<uint32_t>(line);
    diagnostic_log_printf("[LVGL ASSERT] %s:%d (ui_stage=%u)\n",
                          base, line, static_cast<unsigned>(g_rtc_breadcrumbs.ui_stage));
    Serial.flush();
    esp_restart();
#else
    (void)file;
    (void)line;
#endif
}
