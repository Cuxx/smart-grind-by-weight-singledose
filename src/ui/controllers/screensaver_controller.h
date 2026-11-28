#pragma once

#include <lvgl.h>
#include <Arduino.h>
#include <cstdint>

/**
 * ScreensaverController - Loads and displays a custom screensaver image
 * from LittleFS as a full-screen LVGL overlay.
 *
 * Used for startup splash and power-save display modes.
 */
class ScreensaverController {
public:
    ScreensaverController();
    ~ScreensaverController();

    /// Check if a screensaver image file exists on LittleFS
    bool has_image() const;

    /// Read NVS preference: show image on startup
    bool is_startup_enabled() const;

    /// Read NVS preference: show image during sleep/dim
    bool is_sleep_enabled() const;

    /// Read NVS preference: startup display duration in milliseconds
    uint32_t get_startup_timeout_ms() const;

    /// Load image from LittleFS and display as full-screen overlay
    void show();

    /// Hide overlay
    void hide();

    /// Invalidate cached image buffer in PSRAM (e.g. after new upload or delete)
    static void invalidate_image_cache();

    /// Invalidate cached custom font buffer (e.g. after new upload or delete)
    static void invalidate_font_cache();

    /// Invalidate cached clock settings (e.g. after web settings save)
    static void invalidate_settings_cache();

    /// Free any cached image buffer in PSRAM
    void free_image();

    bool is_visible() const { return visible_; }

private:
    lv_obj_t* overlay_screen_;
    lv_obj_t* previous_screen_;
    lv_obj_t* image_widget_;
    lv_obj_t* primary_label_;
    lv_obj_t* secondary_label_;
    lv_obj_t* detail_label_;
    lv_obj_t* hours_label_;
    lv_obj_t* colon_label_;
    lv_obj_t* minutes_label_;
    lv_timer_t* animation_timer_;
    uint8_t* image_buffer_;
    lv_image_dsc_t image_dsc_;
    String style_;
    uint8_t animation_step_;
    bool visible_;

    String selected_style() const;
    String selected_clock_position() const;
    uint8_t selected_clock_pos_y() const;
    uint8_t selected_clock_spacing() const;
    uint8_t selected_clock_scale() const;
    String selected_clock_layout() const;
    uint32_t selected_clock_color() const;
    String selected_clock_font() const;
    String selected_clock_size() const;
    int32_t calculate_fitted_custom_font_size(const String& layout, const String& size_choice, uint8_t scale_percent = 100);
    uint32_t clock_color_ = 0xFFFFFF;
    String clock_font_choice_ = "montserrat";
    String clock_size_choice_ = "auto";
    int32_t last_rendered_font_size_ = 0;
    uint8_t* clock_font_buffer_ = nullptr;
    size_t clock_font_size_ = 0;
    lv_font_t* custom_clock_font_ = nullptr;
    int32_t custom_clock_font_size_ = 0;
    float cached_w_ref_horiz_ = 0.0f;
    float cached_w_ref_stacked_ = 0.0f;

    struct ClockSettingsCache {
        String layout = "horizontal";
        String position = "center";
        uint8_t pos_y = 50;
        uint8_t spacing = 100;
        uint8_t scale = 100;
        uint32_t color = 0xFFFFFF;
        String font = "montserrat";
        String size = "auto";
        uint32_t loaded_at_ms = 0;
        bool valid = false;
    } clock_cfg_;

    int last_hour_ = -1;
    int last_min_ = -1;
    String last_layout_;
    uint8_t last_pos_y_ = 255;
    uint8_t last_spacing_ = 255;

    void refresh_clock_settings(bool force = false);

    bool has_custom_image() const;
    bool has_custom_clock_font() const;
    bool load_custom_font(int32_t font_size);
    void free_custom_font();
    const lv_font_t* resolve_clock_font(const String& layout, const String& font_choice, const String& size_choice = "auto", uint8_t scale_percent = 100);
    bool create_builtin(const String& style);
    bool create_clock();
    void update_builtin();
    void update_clock();
    static void animation_timer_callback(lv_timer_t* timer);
    bool load_image();
};
