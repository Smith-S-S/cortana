/**
 * @file sp-esp32-s3-1.28-box.cc
 * @brief This file defines the hardware configuration for the Spotpear ESP32-S3 1.28-inch Box.
 *
 * Think of this file as the "Hardware Driver" or "Glue Code" that tells the main application
 * exactly how to talk to the physical components (Screen, Touch, Battery, Audio) on this specific
 * board.
 *
 * For Python Developers:
 * - In C++, we use "Classes" just like Python.
 * - "override" means we are replacing a function from a parent class (like inheritance in Python).
 * - "nullptr" is the same as "None" in Python.
 * - Hardware initialization here is similar to setting up a library like RPi.GPIO or smbus.
 */

#include <driver/i2c_master.h>
#include <esp_efuse_table.h>
#include <esp_log.h>
#include "application.h"
#include "assets/lang_config.h"
#include "button.h"
#include "codecs/es8311_audio_codec.h"
#include "config.h"
#include "display/lcd_display.h"
#include "display/robot_face.h"
#include "lvgl_theme.h"
#include "led/single_led.h"
#include "wifi_board.h"
#include "wifi_manager.h"
#if __has_include("personal_info.h")
#include "personal_info.h"          // private, git-ignored
#else
#include "personal_info.example.h"  // placeholder template
#endif

// QR encoder from the esp_emote_gfx component (its header is private, so declare what we use)
extern "C" {
enum qrcodegen_Ecc { qrcodegen_Ecc_LOW = 0, qrcodegen_Ecc_MEDIUM };
enum qrcodegen_Mask { qrcodegen_Mask_AUTO = -1 };
#define qrcodegen_BUFFER_LEN_FOR_VERSION(n) ((((n) * 4 + 17) * ((n) * 4 + 17) + 7) / 8 + 1)
bool qrcodegen_encodeText(const char* text, uint8_t tempBuffer[], uint8_t qrcode[],
                          enum qrcodegen_Ecc ecl, int minVersion, int maxVersion,
                          enum qrcodegen_Mask mask, bool boostEcl);
int qrcodegen_getSize(const uint8_t qrcode[]);
bool qrcodegen_getModule(const uint8_t qrcode[], int x, int y);
}

// Hardware specific drivers for this board
#include <driver/rtc_io.h>
#include <driver/spi_common.h>
#include <esp_lcd_gc9a01.h>
#include <esp_lcd_panel_io.h>
#include <esp_lcd_panel_ops.h>
#include <esp_lcd_panel_vendor.h>
#include <esp_sleep.h>
#include <esp_timer.h>
#include <ctime>
#include "driver/gpio.h"
#include "driver/spi_master.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "i2c_device.h"
#include "power_manager.h"
#include "power_save_timer.h"
#include "system_reset.h"

// mcp server import
#include "mcp_server.h"

#define TAG "Spotpear_ESP32_S3_1_28_BOX"

// Pull in the custom fonts for the UI
LV_FONT_DECLARE(font_puhui_16_4);
LV_FONT_DECLARE(font_awesome_16_4);
LV_FONT_DECLARE(font_clock_110);  // Montserrat Black digits only (0-9 -), generated with lv_font_conv

/**
 * @class Cst816d
 * @brief Driver for the CST816D touch screen controller.
 *
 * This class handles communication with the touch sensor via I2C (a communication protocol).
 * It reads the physical "taps" and "swipes" and converts them into X/Y coordinates.
 */
class Cst816d : public I2cDevice {
public:
    // A simple container (like a Python dictionary or namedtuple) for touch data
    struct TouchPoint_t {
        int num = 0;  // Number of points (0 or 1)
        int x = -1;   // Horizontal coordinate
        int y = -1;   // Vertical coordinate
    };

    /**
     * @brief Constructor - Initializes the touch screen communication.
     * @param i2c_bus The communication line to use.
     * @param addr The "ID" of the touch chip on the line.
     */
    Cst816d(i2c_master_bus_handle_t i2c_bus, uint8_t addr) : I2cDevice(i2c_bus, addr) {
        // Read a specific "DNA" register from the chip to make sure it's the right one
        uint8_t chip_id = ReadReg(0xA3);
        ESP_LOGI(TAG, "Get chip ID: 0x%02X", chip_id);
        last_chip_id_ = chip_id;
        // Allocate a small buffer for reading data (like a Python bytearray)
        read_buffer_ = new uint8_t[6];
    }

    /**
     * @brief Destructor - Cleans up memory when the object is deleted.
     */
    ~Cst816d() {
        if (read_buffer_) {
            delete[] read_buffer_;
            read_buffer_ = nullptr;
        }
    }

    /**
     * @brief Reads the current touch state from the hardware.
     */
    void UpdateTouchPoint() {
        if (!read_buffer_)
            return;
        // Read 6 bytes of raw data starting at register 0x02
        ReadRegs(0x02, read_buffer_, 6);
        if (read_buffer_[0] == 0xFF) {
            read_buffer_[0] = 0x00;
        }
        // Bitwise logic to extract X and Y coordinates from the raw bytes
        tp_.num = read_buffer_[0] & 0x01;
        tp_.x = ((read_buffer_[1] & 0x0F) << 8) | read_buffer_[2];
        tp_.y = ((read_buffer_[3] & 0x0F) << 8) | read_buffer_[4];
    }

    // Helper to get the saved touch point
    const TouchPoint_t& GetTouchPoint() const { return tp_; }

    /**
     * @brief Checks if the touch chip is actually connected.
     * Similar to a "try-except" check to see if hardware exists.
     */
    static bool Probe(i2c_master_bus_handle_t i2c_bus, uint8_t addr, uint8_t& chip_id) {
        if (!i2c_bus)
            return false;
        i2c_master_dev_handle_t dev = nullptr;
        i2c_device_config_t cfg = {
            .dev_addr_length = I2C_ADDR_BIT_LEN_7,
            .device_address = addr,
            .scl_speed_hz = 400 * 1000,
            .scl_wait_us = 0,
            .flags =
                {
                    .disable_ack_check = 0,
                },
        };
        // Attempt to "Ping" the device
        esp_err_t ret = i2c_master_bus_add_device(i2c_bus, &cfg, &dev);
        if (ret != ESP_OK || dev == nullptr) {
            return false;
        }
        uint8_t reg = 0xA3;
        uint8_t id = 0;
        // Ask for the chip ID
        ret = i2c_master_transmit_receive(dev, &reg, 1, &id, 1, 100);
        i2c_master_bus_rm_device(dev);
        if (ret == ESP_OK) {
            chip_id = id;
            return true;
        }
        return false;
    }

private:
    uint8_t* read_buffer_ = nullptr;
    TouchPoint_t tp_;
    uint8_t last_chip_id_ = 0;
};

/**
 * @class RobotFaceLcdDisplay
 * @brief Eilik/EMO-style animated robot face for the circular 1.28" screen.
 *
 * Replaces the default emoji UI with two expressive animated eyes.
 * Adapts to light/dark theme automatically.
 * States: standby (relaxed), listening (wide alert), speaking (happy), thinking (squint + drift).
 * Also supports a fullscreen timer countdown overlay.
 */
class RobotFaceLcdDisplay : public SpiLcdDisplay {
public:
    RobotFaceLcdDisplay(esp_lcd_panel_io_handle_t io_handle, esp_lcd_panel_handle_t panel_handle,
                        int width, int height, int offset_x, int offset_y, bool mirror_x,
                        bool mirror_y, bool swap_xy)
        : SpiLcdDisplay(io_handle, panel_handle, width, height, offset_x, offset_y, mirror_x,
                        mirror_y, swap_xy) {}

    ~RobotFaceLcdDisplay() {
        delete robot_face_;
    }

    virtual void SetupUI() override {
        // Run base setup (creates LVGL screen, status bar, emoji box, etc.)
        SpiLcdDisplay::SetupUI();

        DisplayLockGuard lock(this);

        // Adjust status bar padding for round screen
        lv_obj_set_style_pad_left(status_bar_, LV_HOR_RES * 0.33, 0);
        lv_obj_set_style_pad_right(status_bar_, LV_HOR_RES * 0.33, 0);

        // Hide the default emoji elements — robot face replaces them
        if (emoji_box_) {
            lv_obj_add_flag(emoji_box_, LV_OBJ_FLAG_HIDDEN);
        }
        if (emoji_label_) {
            lv_obj_add_flag(emoji_label_, LV_OBJ_FLAG_HIDDEN);
        }
        if (emoji_image_) {
            lv_obj_add_flag(emoji_image_, LV_OBJ_FLAG_HIDDEN);
        }

        // Create the robot face on the active screen
        auto screen = lv_screen_active();
        robot_face_ = new RobotFace(screen, width_, height_);

        // Create timer overlay (hidden by default)
        CreateTimerOverlay(screen);

        // Create clock overlay on the top layer so it covers everything (hidden by default)
        CreateClockOverlay();

        // Apply current theme colors to the face
        ApplyThemeToFace();
    }

    virtual void SetTheme(Theme* theme) override {
        // Let the base class handle all standard theme updates
        SpiLcdDisplay::SetTheme(theme);

        // Now update the robot face colors to match
        ApplyThemeToFace();
        ApplyThemeToTimer();
    }

    virtual void SetStatus(const char* status) override {
        // Let the base class handle status bar text
        SpiLcdDisplay::SetStatus(status);

        // Wi-Fi config mode replaces the eyes with a scan-to-join QR code
        if (status && strcmp(status, Lang::Strings::WIFI_CONFIG_MODE) == 0) {
            ShowWifiQr();
        } else if (status && (strcmp(status, Lang::Strings::STANDBY) == 0 ||
                              strcmp(status, Lang::Strings::CONNECTING) == 0)) {
            HideWifiQr();
        }

        // Map status strings to face states (only if timer is not showing)
        if (robot_face_ && status && !timer_active_) {
            if (strcmp(status, Lang::Strings::STANDBY) == 0) {
                robot_face_->SetState(FaceState::STANDBY);
            } else if (strcmp(status, Lang::Strings::LISTENING) == 0) {
                robot_face_->SetState(FaceState::LISTENING);
            } else if (strcmp(status, Lang::Strings::SPEAKING) == 0) {
                robot_face_->SetState(FaceState::SPEAKING);
            }
        }
    }

    virtual void SetEmotion(const char* emotion) override {
        // Map emotion keywords to face states for extra expressiveness
        if (robot_face_ && emotion) {
            if (strcmp(emotion, "thinking") == 0) {
                robot_face_->SetState(FaceState::THINKING);
            }
        }
        // Don't call base SetEmotion — we don't use emoji images
    }

    virtual void SetChatMessage(const char* role, const char* content) override {
        SpiLcdDisplay::SetChatMessage(role, content);
    }

    // ---- Timer Countdown UI ----

    void ShowTimerCountdown(int total_seconds, int remaining_seconds) {
        DisplayLockGuard lock(this);
        timer_active_ = true;
        timer_total_ = total_seconds;

        // Timer takes priority over the clock
        if (clock_active_) HideClock();

        // Hide robot face, show timer overlay
        if (robot_face_) robot_face_->Hide();
        if (timer_container_) {
            lv_obj_remove_flag(timer_container_, LV_OBJ_FLAG_HIDDEN);
        }

        UpdateTimerDisplay(remaining_seconds);
    }

    void UpdateTimerDisplay(int remaining_seconds) {
        DisplayLockGuard lock(this);
        if (!timer_active_ || !timer_label_ || !timer_arc_) return;

        // Format as MM:SS
        int mins = remaining_seconds / 60;
        int secs = remaining_seconds % 60;
        char buf[16];
        snprintf(buf, sizeof(buf), "%d:%02d", mins, secs);
        lv_label_set_text(timer_label_, buf);

        // Update arc progress (full circle = total time)
        if (timer_total_ > 0) {
            int angle = 360 * remaining_seconds / timer_total_;
            lv_arc_set_value(timer_arc_, angle);
        }
    }

    void HideTimerCountdown() {
        DisplayLockGuard lock(this);
        timer_active_ = false;

        // Hide timer overlay, show robot face
        if (timer_container_) {
            lv_obj_add_flag(timer_container_, LV_OBJ_FLAG_HIDDEN);
        }
        if (robot_face_) robot_face_->Show();
    }

    bool IsTimerActive() const { return timer_active_; }

    // ---- Clock Mode UI ----

    void ShowClock() {
        DisplayLockGuard lock(this);
        if (!clock_container_) return;
        clock_active_ = true;
        UpdateClock();
        lv_obj_remove_flag(clock_container_, LV_OBJ_FLAG_HIDDEN);
        lv_timer_resume(clock_timer_);
    }

    void HideClock() {
        DisplayLockGuard lock(this);
        if (!clock_container_) return;
        clock_active_ = false;
        lv_timer_pause(clock_timer_);
        lv_obj_add_flag(clock_container_, LV_OBJ_FLAG_HIDDEN);
    }

    bool IsClockActive() const { return clock_active_; }

private:
    RobotFace* robot_face_ = nullptr;

    // Wi-Fi setup QR overlay (created on demand, only in Wi-Fi config mode)
    lv_obj_t* wifi_qr_container_ = nullptr;

    void ShowWifiQr() {
        DisplayLockGuard lock(this);
        if (wifi_qr_container_) {
            lv_obj_remove_flag(wifi_qr_container_, LV_OBJ_FLAG_HIDDEN);
            return;
        }

        auto& wifi_manager = WifiManager::GetInstance();
        std::string ssid = wifi_manager.GetApSsid();
        std::string url = wifi_manager.GetApWebUrl();
        // The setup hotspot is open; phones join it from this standard Wi-Fi QR payload
        // and the captive portal then opens the setup page on its own.
        std::string payload = "WIFI:T:nopass;S:" + ssid + ";;";

        // Fullscreen black overlay on the top layer, covering status bar and chat text
        wifi_qr_container_ = lv_obj_create(lv_layer_top());
        lv_obj_remove_style_all(wifi_qr_container_);
        lv_obj_set_size(wifi_qr_container_, width_, height_);
        lv_obj_center(wifi_qr_container_);
        lv_obj_set_style_bg_color(wifi_qr_container_, lv_color_black(), 0);
        lv_obj_set_style_bg_opa(wifi_qr_container_, LV_OPA_COVER, 0);
        lv_obj_clear_flag(wifi_qr_container_, LV_OBJ_FLAG_SCROLLABLE);

        auto add_text = [this](const char* text, int y) {
            lv_obj_t* label = lv_label_create(wifi_qr_container_);
            lv_obj_set_style_text_font(label, &font_puhui_16_4, 0);
            lv_obj_set_style_text_color(label, lv_color_white(), 0);
            lv_label_set_text(label, text);
            lv_obj_align(label, LV_ALIGN_CENTER, 0, y);
        };

        add_text("Scan to set up Wi-Fi", -90);

        CreateQrCanvas(payload.c_str(), 120, -6);

        // Fallback for phones that don't open the setup page automatically
        add_text(ssid.c_str(), 70);
        if (url.rfind("http://", 0) == 0) {
            url = url.substr(7);
        }
        add_text(url.c_str(), 92);
    }

    /**
     * @brief Draws a QR code onto a canvas, with a white quiet zone so phones can read it
     *        on the black screen. Uses the qrcodegen copy already linked in by esp_emote_gfx
     *        (LVGL's own QR widget would link a second, clashing copy).
     */
    void CreateQrCanvas(const char* text, int max_side, int y_offset) {
        static constexpr int kMaxVersion = 5;  // Up to 37x37 modules, plenty for a Wi-Fi payload
        static constexpr int kQuietZone = 2;   // Modules of white border on each side
        uint8_t temp[qrcodegen_BUFFER_LEN_FOR_VERSION(kMaxVersion)];
        uint8_t qrcode[qrcodegen_BUFFER_LEN_FOR_VERSION(kMaxVersion)];
        if (!qrcodegen_encodeText(text, temp, qrcode, qrcodegen_Ecc_MEDIUM, 1, kMaxVersion,
                                  qrcodegen_Mask_AUTO, true)) {
            ESP_LOGE(TAG, "QR encode failed");
            return;
        }

        int modules = qrcodegen_getSize(qrcode);
        int total = modules + kQuietZone * 2;
        int scale = max_side / total;
        int side = total * scale;

        lv_draw_buf_t* buf = lv_draw_buf_create(side, side, LV_COLOR_FORMAT_RGB565, 0);
        if (!buf) {
            ESP_LOGE(TAG, "QR canvas alloc failed");
            return;
        }
        lv_obj_t* canvas = lv_canvas_create(wifi_qr_container_);
        lv_canvas_set_draw_buf(canvas, buf);
        lv_canvas_fill_bg(canvas, lv_color_white(), LV_OPA_COVER);

        for (int y = 0; y < modules; y++) {
            for (int x = 0; x < modules; x++) {
                if (!qrcodegen_getModule(qrcode, x, y)) continue;
                int px0 = (x + kQuietZone) * scale;
                int py0 = (y + kQuietZone) * scale;
                for (int dy = 0; dy < scale; dy++) {
                    for (int dx = 0; dx < scale; dx++) {
                        lv_canvas_set_px(canvas, px0 + dx, py0 + dy, lv_color_black(), LV_OPA_COVER);
                    }
                }
            }
        }
        lv_obj_align(canvas, LV_ALIGN_CENTER, 0, y_offset);
    }

    void HideWifiQr() {
        DisplayLockGuard lock(this);
        if (wifi_qr_container_) {
            lv_obj_add_flag(wifi_qr_container_, LV_OBJ_FLAG_HIDDEN);
        }
    }

    // Clock overlay objects: hours on top, minutes below, each drawn as outlined digits.
    // The outline is faked with white copies offset around a black fill copy.
    static constexpr int kClockOutlineCopies = 8;
    static constexpr int kClockLabelsPerLine = kClockOutlineCopies + 1;  // last one is the fill
    static constexpr int kClockLineOffsetY = 42;                         // half the line spacing
    lv_obj_t* clock_container_ = nullptr;
    lv_obj_t* clock_lines_[2][kClockLabelsPerLine] = {};
    lv_timer_t* clock_timer_ = nullptr;
    bool clock_active_ = false;
    char clock_text_[2][4] = {};

    void CreateClockOverlay() {
        // Fullscreen black container, only the time in white
        clock_container_ = lv_obj_create(lv_layer_top());
        lv_obj_remove_style_all(clock_container_);
        lv_obj_set_size(clock_container_, width_, height_);
        lv_obj_center(clock_container_);
        lv_obj_set_style_bg_color(clock_container_, lv_color_black(), 0);
        lv_obj_set_style_bg_opa(clock_container_, LV_OPA_COVER, 0);
        lv_obj_clear_flag(clock_container_, LV_OBJ_FLAG_SCROLLABLE);
        lv_obj_add_flag(clock_container_, LV_OBJ_FLAG_HIDDEN);

        // Outline offsets: a ring of radius ~3px
        static const int8_t kOffsets[kClockOutlineCopies][2] = {
            {-3, 0}, {3, 0}, {0, -3}, {0, 3}, {-2, -2}, {2, -2}, {-2, 2}, {2, 2}};

        for (int line = 0; line < 2; line++) {
            int y = (line == 0) ? -kClockLineOffsetY : kClockLineOffsetY;
            for (int i = 0; i < kClockLabelsPerLine; i++) {
                bool is_fill = (i == kClockOutlineCopies);
                lv_obj_t* label = lv_label_create(clock_container_);
                lv_obj_set_style_text_font(label, &font_clock_110, 0);
                lv_obj_set_style_text_color(label, is_fill ? lv_color_black() : lv_color_white(), 0);
                lv_label_set_text(label, "--");
                if (is_fill) {
                    lv_obj_align(label, LV_ALIGN_CENTER, 0, y);
                } else {
                    lv_obj_align(label, LV_ALIGN_CENTER, kOffsets[i][0], y + kOffsets[i][1]);
                }
                clock_lines_[line][i] = label;
            }
        }

        // Refresh once per second while visible (runs in the LVGL task)
        clock_timer_ = lv_timer_create(
            [](lv_timer_t* t) {
                static_cast<RobotFaceLcdDisplay*>(lv_timer_get_user_data(t))->UpdateClock();
            },
            1000, this);
        lv_timer_pause(clock_timer_);
    }

    void UpdateClock() {
        // System time is set from the OTA server response (already shifted to local time)
        time_t now = time(nullptr);
        struct tm tm_now;
        localtime_r(&now, &tm_now);
        char text[2][4];
        if (tm_now.tm_year < 2024 - 1900) {
            // Time not synced yet
            strcpy(text[0], "--");
            strcpy(text[1], "--");
        } else {
            snprintf(text[0], sizeof(text[0]), "%02d", tm_now.tm_hour);
            snprintf(text[1], sizeof(text[1]), "%02d", tm_now.tm_min);
        }

        // Only touch the labels when the text changes (avoids redrawing 18 big labels every second)
        for (int line = 0; line < 2; line++) {
            if (strcmp(clock_text_[line], text[line]) == 0) continue;
            strcpy(clock_text_[line], text[line]);
            for (int i = 0; i < kClockLabelsPerLine; i++) {
                lv_label_set_text(clock_lines_[line][i], text[line]);
            }
        }
    }

    // Timer overlay objects
    lv_obj_t* timer_container_ = nullptr;
    lv_obj_t* timer_arc_ = nullptr;
    lv_obj_t* timer_label_ = nullptr;
    lv_obj_t* timer_subtitle_ = nullptr;
    bool timer_active_ = false;
    int timer_total_ = 0;

    void CreateTimerOverlay(lv_obj_t* screen) {
        // Fullscreen container for the timer UI
        timer_container_ = lv_obj_create(screen);
        lv_obj_remove_style_all(timer_container_);
        lv_obj_set_size(timer_container_, width_, height_);
        lv_obj_center(timer_container_);
        lv_obj_clear_flag(timer_container_, LV_OBJ_FLAG_SCROLLABLE);
        lv_obj_add_flag(timer_container_, LV_OBJ_FLAG_HIDDEN);  // hidden by default

        // Circular progress arc
        timer_arc_ = lv_arc_create(timer_container_);
        lv_obj_set_size(timer_arc_, width_ - 20, height_ - 20);
        lv_obj_center(timer_arc_);
        lv_arc_set_rotation(timer_arc_, 270);  // start from top
        lv_arc_set_range(timer_arc_, 0, 360);
        lv_arc_set_value(timer_arc_, 360);
        lv_arc_set_bg_angles(timer_arc_, 0, 360);
        lv_obj_remove_style(timer_arc_, NULL, LV_PART_KNOB);  // hide knob
        lv_obj_set_style_arc_width(timer_arc_, 6, LV_PART_INDICATOR);
        lv_obj_set_style_arc_width(timer_arc_, 6, LV_PART_MAIN);
        lv_obj_set_style_arc_opa(timer_arc_, LV_OPA_30, LV_PART_MAIN);
        lv_obj_clear_flag(timer_arc_, LV_OBJ_FLAG_CLICKABLE);

        // Large countdown label
        timer_label_ = lv_label_create(timer_container_);
        lv_label_set_text(timer_label_, "0:00");
        lv_obj_set_style_text_font(timer_label_, &font_puhui_16_4, 0);  // use available font
        lv_obj_center(timer_label_);

        // "Timer" subtitle below the countdown
        timer_subtitle_ = lv_label_create(timer_container_);
        lv_label_set_text(timer_subtitle_, "Timer");
        lv_obj_align(timer_subtitle_, LV_ALIGN_CENTER, 0, 24);

        ApplyThemeToTimer();
    }

    void ApplyThemeToFace() {
        if (!robot_face_ || !current_theme_) return;
        bool is_dark = (current_theme_->name() == "dark");
        robot_face_->SetDarkMode(is_dark);
    }

    void ApplyThemeToTimer() {
        if (!timer_arc_ || !current_theme_) return;
        auto lvgl_theme = static_cast<LvglTheme*>(current_theme_);
        lv_color_t text_color = lvgl_theme->text_color();

        // Arc indicator = accent color (cyan for dark, blue for light)
        bool is_dark = (current_theme_->name() == "dark");
        lv_color_t accent = is_dark ? lv_color_hex(0x00E5FF) : lv_color_hex(0x1976D2);

        lv_obj_set_style_arc_color(timer_arc_, accent, LV_PART_INDICATOR);
        lv_obj_set_style_arc_color(timer_arc_, text_color, LV_PART_MAIN);
        lv_obj_set_style_text_color(timer_label_, text_color, 0);
        lv_obj_set_style_text_color(timer_subtitle_, text_color, 0);
    }
};

/**
 * @class Spotpear_ESP32_S3_1_28_BOX
 * @brief Main Board Definition class.
 *
 * This is the "Master Controller" for this specific board. It organizes
 * all the sub-components like the screen, speaker, and buttons.
 */
class Spotpear_ESP32_S3_1_28_BOX : public WifiBoard {
private:
    i2c_master_bus_handle_t codec_i2c_bus_ = nullptr;  // Communication for Audio
    i2c_master_bus_handle_t i2c_bus_ = nullptr;        // Communication for Touch
    Button boot_button_;                               // The physical button on the board
    Display* display_ = nullptr;                       // The screen
    esp_timer_handle_t touchpad_timer_ = nullptr;      // A "background loop" timer
    Cst816d* cst816d_ = nullptr;                       // The touch sensor
    PowerSaveTimer* power_save_timer_ = nullptr;       // The sleep/auto-off logic
    esp_lcd_panel_handle_t panel_ = nullptr;           // Low-level screen driver
    PowerManager* power_manager_ = nullptr;            // Battery tracker

    esp_timer_handle_t voice_timer_ = nullptr;  // Internal stopwatch handle
    int timer_seconds_ = 0;                     // Seconds remaining
    int timer_total_ = 0;                       // Total seconds (for progress calculation)

    esp_timer_handle_t click_timer_ = nullptr;           // Delays single click to detect double click
    static constexpr uint64_t kDoubleClickWindowUs = 400000;

    /**
     * @brief Sets up the "Sleep" logic to save battery.
     */
    void InitializePowerSaveTimer() {
        rtc_gpio_init(GPIO_NUM_3);  // Setup the power-control pin
        rtc_gpio_set_direction(GPIO_NUM_3, RTC_GPIO_MODE_OUTPUT_ONLY);
        rtc_gpio_set_level(GPIO_NUM_3, 1);  // Turn power ON

        // Set timers: Auto-sleep after 60s, Auto-shutdown after 290s
        power_save_timer_ = new PowerSaveTimer(-1, 60, 290);

        // Define what happens when entering sleep
        power_save_timer_->OnEnterSleepMode([this]() {
            GetDisplay()->SetPowerSaveMode(true);
            GetBacklight()->SetBrightness(1);  // Dim the screen
        });

        // Define what happens when waking up
        power_save_timer_->OnExitSleepMode([this]() {
            GetDisplay()->SetPowerSaveMode(false);
            GetBacklight()->RestoreBrightness();  // Brighten the screen
        });

        // Define what happens for full shutdown
        power_save_timer_->OnShutdownRequest([this]() {
            ESP_LOGI(TAG, "Shutting down");
            auto codec = GetAudioCodec();
            if (codec) {
                codec->EnableInput(false);
                codec->EnableOutput(false);
            }
            rtc_gpio_set_level(GPIO_NUM_3, 0);  // Cut physical power
            rtc_gpio_hold_en(GPIO_NUM_3);       // Keep it off even during sleep
            esp_lcd_panel_disp_on_off(panel_, false);
            esp_deep_sleep_start();  // Put chip into a "Coma"
        });
        power_save_timer_->SetEnabled(true);
    }

    /**
     * @brief Initializes the Battery and Charger monitoring.
     */
    void InitializePowerManager() {
        power_manager_ = new PowerManager(BATTERY_CHARGING_PIN, ADC_CHANNEL_0);
        // If we plug into USB (charging), don't auto-sleep
        power_manager_->OnChargingStatusChanged([this](bool is_charging) {
            if (is_charging) {
                power_save_timer_->SetEnabled(false);
            } else {
                power_save_timer_->SetEnabled(true);
            }
        });
    }

    /**
     * @brief Sets up I2C channel 0 (Audio chip line).
     */
    void InitializeCodecI2c() {
        i2c_master_bus_config_t i2c_bus_cfg = {
            .i2c_port = I2C_NUM_0,
            .sda_io_num = AUDIO_CODEC_I2C_SDA_PIN,
            .scl_io_num = AUDIO_CODEC_I2C_SCL_PIN,
            .clk_source = I2C_CLK_SRC_DEFAULT,
        };
        ESP_ERROR_CHECK(i2c_new_master_bus(&i2c_bus_cfg, &codec_i2c_bus_));
    }

    /**
     * @brief Sets up I2C channel 1 (Touch screen line).
     */
    void InitializeCodecI2c_Touch() {
        i2c_master_bus_config_t i2c_bus_cfg = {
            .i2c_port = I2C_NUM_1,
            .sda_io_num = TP_PIN_NUM_TP_SDA,
            .scl_io_num = TP_PIN_NUM_TP_SCL,
            .clk_source = I2C_CLK_SRC_DEFAULT,
            .glitch_ignore_cnt = 7,
            .intr_priority = 0,
            .trans_queue_depth = 0,
            .flags =
                {
                    .enable_internal_pullup = 1,
                },
        };
        esp_err_t ret = i2c_new_master_bus(&i2c_bus_cfg, &i2c_bus_);
        if (ret != ESP_OK) {
            ESP_LOGE(TAG, "i2c_new_master_bus failed: %s", esp_err_to_name(ret));
            i2c_bus_ = nullptr;
        }
    }

    /**
     * @brief The background loop function that runs every 10ms to check for touches.
     * This is like a "while True: delay(0.01)" loop in Python.
     */
    static void touchpad_timer_callback(void* arg) {
        auto* board = static_cast<Spotpear_ESP32_S3_1_28_BOX*>(arg);
        if (!board || !board->cst816d_)
            return;
        static bool was_touched = false;
        static int64_t touch_start_time = 0;
        const int64_t TOUCH_THRESHOLD_MS = 500;  // Anything over 0.5s is a "Long Press"

        board->cst816d_->UpdateTouchPoint();
        auto touch_point = board->cst816d_->GetTouchPoint();

        // If finger just touched the screen
        if (touch_point.num > 0 && !was_touched) {
            was_touched = true;
            touch_start_time = esp_timer_get_time() / 1000;
        }
        // If finger was just lifted from the screen
        else if (touch_point.num == 0 && was_touched) {
            was_touched = false;
            int64_t touch_duration = (esp_timer_get_time() / 1000) - touch_start_time;

            // Handle "Short Press"
            if (touch_duration < TOUCH_THRESHOLD_MS) {
                auto& app = Application::GetInstance();
                // Special case: Enter Wi-Fi config if we are just starting up
                if (app.GetDeviceState() == kDeviceStateStarting) {
                    board->EnterWifiConfigMode();
                    return;
                }
                // Normal case: Start/Stop talking
                app.ToggleChatState();
            }
        }
    }

    /**
     * @brief Powers up the touch panel and starts the background scanning.
     */
    void InitializeCst816DTouchPad() {
        ESP_LOGI(TAG, "Init Cst816D");

        // Set up the control pins for the touch chip
        gpio_config_t io_conf = {};
        io_conf.intr_type = GPIO_INTR_DISABLE;
        io_conf.mode = GPIO_MODE_OUTPUT;
        io_conf.pin_bit_mask = (1ULL << TP_PIN_NUM_TP_RST);  // Reset pin
        gpio_config(&io_conf);

        gpio_config_t int_conf = {};
        int_conf.intr_type = GPIO_INTR_DISABLE;
        int_conf.mode = GPIO_MODE_INPUT;
        int_conf.pin_bit_mask = (1ULL << TP_PIN_NUM_TP_INT);  // Interrupt pin (signals touch)
        int_conf.pull_up_en = GPIO_PULLUP_ENABLE;
        gpio_config(&int_conf);

        // Physical reset of the chip (Off then On)
        gpio_set_level(TP_PIN_NUM_TP_RST, 0);
        vTaskDelay(pdMS_TO_TICKS(5));
        gpio_set_level(TP_PIN_NUM_TP_RST, 1);
        vTaskDelay(pdMS_TO_TICKS(50));

        // Check if chip is actually there
        uint8_t chip_id = 0;
        if (!i2c_bus_) {
            ESP_LOGW(TAG, "Touch I2C bus not initialized, skip touch");
            return;
        }
        bool touch_available = Cst816d::Probe(i2c_bus_, 0x15, chip_id);
        if (!touch_available) {
            ESP_LOGW(TAG, "CST816D not found, running in non-touch mode");
            i2c_del_master_bus(i2c_bus_);
            i2c_bus_ = nullptr;
            return;
        }

        cst816d_ = new Cst816d(i2c_bus_, 0x15);

        // Setup the background timer to run the scanning function every 10ms
        esp_timer_create_args_t timer_args = {
            .callback = touchpad_timer_callback,
            .arg = this,
            .dispatch_method = ESP_TIMER_TASK,
            .name = "touchpad_timer",
            .skip_unhandled_events = true,
        };

        if (esp_timer_create(&timer_args, &touchpad_timer_) == ESP_OK) {
            esp_timer_start_periodic(touchpad_timer_, 10 * 1000);
        }
    }

    /**
     * @brief Setup the high-speed data line (SPI) for the screen.
     */
    void InitializeSpi() {
        ESP_LOGI(TAG, "Initialize SPI bus");
        spi_bus_config_t buscfg =
            GC9A01_PANEL_BUS_SPI_CONFIG(DISPLAY_SPI_SCLK_PIN, DISPLAY_SPI_MOSI_PIN,
                                        DISPLAY_WIDTH * DISPLAY_HEIGHT * sizeof(uint16_t));
        ESP_ERROR_CHECK(spi_bus_initialize(SPI3_HOST, &buscfg, SPI_DMA_CH_AUTO));
    }

    /**
     * @brief Specifically configures the GC9A01 LCD hardware controller.
     */
    void InitializeGc9a01Display() {
        ESP_LOGI(TAG, "Init GC9A01 display");
        ESP_LOGI(TAG, "Install panel IO");
        esp_lcd_panel_io_handle_t io_handle = NULL;
        esp_lcd_panel_io_spi_config_t io_config =
            GC9A01_PANEL_IO_SPI_CONFIG(DISPLAY_SPI_CS_PIN, DISPLAY_SPI_DC_PIN, 0, NULL);
        io_config.pclk_hz = DISPLAY_SPI_SCLK_HZ;
        ESP_ERROR_CHECK(esp_lcd_new_panel_io_spi(SPI3_HOST, &io_config, &io_handle));

        ESP_LOGI(TAG, "Install GC9A01 panel driver");
        esp_lcd_panel_handle_t panel_handle = NULL;
        esp_lcd_panel_dev_config_t panel_config = {};
        panel_config.reset_gpio_num = DISPLAY_SPI_RESET_PIN;
        panel_config.rgb_endian = LCD_RGB_ENDIAN_BGR;
        panel_config.bits_per_pixel = 16;

        // Create the low-level LCD driver
        ESP_ERROR_CHECK(esp_lcd_new_panel_gc9a01(io_handle, &panel_config, &panel_handle));
        panel_ = panel_handle;
        ESP_ERROR_CHECK(esp_lcd_panel_reset(panel_handle));
        ESP_ERROR_CHECK(esp_lcd_panel_init(panel_handle));
        ESP_ERROR_CHECK(esp_lcd_panel_invert_color(panel_handle, true));
        ESP_ERROR_CHECK(esp_lcd_panel_mirror(panel_handle, true, false));
        ESP_ERROR_CHECK(esp_lcd_panel_disp_on_off(panel_handle, true));

        // Send a set of "Magic Byte" codes to fine-tune the screen's colors and refresh
        uint8_t data_0x62[] = {0x18, 0x0D, 0x71, 0xED, 0x70, 0x70,
                               0x18, 0x0F, 0x71, 0xEF, 0x70, 0x70};
        esp_lcd_panel_io_tx_param(io_handle, 0x62, data_0x62, sizeof(data_0x62));

        uint8_t data_0x63[] = {0x18, 0x11, 0x71, 0xF1, 0x70, 0x70,
                               0x18, 0x13, 0x71, 0xF3, 0x70, 0x70};
        esp_lcd_panel_io_tx_param(io_handle, 0x63, data_0x63, sizeof(data_0x63));

        uint8_t data_0x36[] = {0x48};
        esp_lcd_panel_io_tx_param(io_handle, 0x36, data_0x36, sizeof(data_0x36));

        uint8_t data_0xC3[] = {0x1F};
        esp_lcd_panel_io_tx_param(io_handle, 0xC3, data_0xC3, sizeof(data_0xC3));

        uint8_t data_0xC4[] = {0x1F};
        esp_lcd_panel_io_tx_param(io_handle, 0xC4, data_0xC4, sizeof(data_0xC4));

        // Create the robot face display (Eilik/EMO-style animated eyes)
        display_ = new RobotFaceLcdDisplay(io_handle, panel_handle, DISPLAY_WIDTH, DISPLAY_HEIGHT,
                                           DISPLAY_OFFSET_X, DISPLAY_OFFSET_Y, DISPLAY_MIRROR_X,
                                           DISPLAY_MIRROR_Y, DISPLAY_SWAP_XY);
    }

    /**
     * @brief Setup the physical "Boot" button behavior.
     */
    void InitializeButtons() {
        // The button library fires a single click before a double click, so the
        // single-click action is delayed briefly and cancelled if a double click follows.
        const esp_timer_create_args_t click_timer_args = {
            .callback =
                [](void* arg) {
                    auto* board = static_cast<Spotpear_ESP32_S3_1_28_BOX*>(arg);
                    // In clock (standby) mode a single click leaves the clock and starts listening
                    if (static_cast<RobotFaceLcdDisplay*>(board->display_)->IsClockActive()) {
                        board->SetClockMode(false);
                    }
                    Application::GetInstance().ToggleChatState();
                },
            .arg = this,
            .dispatch_method = ESP_TIMER_TASK,
            .name = "click_timer",
            .skip_unhandled_events = true};
        esp_timer_create(&click_timer_args, &click_timer_);

        // When button is clicked:
        boot_button_.OnClick([this]() {
            auto& app = Application::GetInstance();
            // If starting up, button enters Wi-Fi config mode
            if (app.GetDeviceState() == kDeviceStateStarting) {
                EnterWifiConfigMode();
                return;
            }
            // Otherwise, button starts/stops the talking logic (unless a double click follows)
            esp_timer_stop(click_timer_);
            esp_timer_start_once(click_timer_, kDoubleClickWindowUs);
        });

        // Double click toggles clock mode
        boot_button_.OnDoubleClick([this]() {
            esp_timer_stop(click_timer_);
            SetClockMode(!static_cast<RobotFaceLcdDisplay*>(display_)->IsClockActive());
        });
    }

    /**
     * @brief Clock mode doubles as standby: no listening and no wake word until it is left.
     */
    void SetClockMode(bool enabled) {
        auto* robot_display = static_cast<RobotFaceLcdDisplay*>(display_);
        if (enabled) {
            robot_display->ShowClock();
        } else {
            robot_display->HideClock();
        }
        Application::GetInstance().SetStandbyMode(enabled);
    }

    // ggg-update: add timer function

    /**
     * @brief Logic for the voice-controlled countdown timer with fullscreen UI.
     */
    void StartTimer(int seconds) {
        timer_seconds_ = seconds;
        timer_total_ = seconds;

        // 1. If a timer is already running, stop it first
        StopTimer();

        // 2. Show the timer UI on the display (leaving clock/standby mode first)
        auto* robot_display = static_cast<RobotFaceLcdDisplay*>(display_);
        if (robot_display->IsClockActive()) {
            SetClockMode(false);
        }
        robot_display->ShowTimerCountdown(timer_total_, timer_seconds_);

        // 3. Setup what happens every 1 second
        const esp_timer_create_args_t timer_args = {
            .callback =
                [](void* arg) {
                    auto* board = static_cast<Spotpear_ESP32_S3_1_28_BOX*>(arg);
                    auto* disp = static_cast<RobotFaceLcdDisplay*>(board->display_);

                    if (board->timer_seconds_ > 0) {
                        board->timer_seconds_--;
                        disp->UpdateTimerDisplay(board->timer_seconds_);
                    } else {
                        // Time's up! Hide timer, play sound, show notification
                        disp->HideTimerCountdown();
                        board->GetDisplay()->ShowNotification("Time's Up!", 3000);
                        auto& app = Application::GetInstance();
                        app.Schedule([&app]() { app.PlaySound(Lang::Sounds::OGG_SUCCESS); });
                        esp_timer_stop(board->voice_timer_);
                    }
                },
            .arg = this,
            .dispatch_method = ESP_TIMER_TASK,
            .name = "voice_timer",
            .skip_unhandled_events = true};

        // 4. Start the counting
        esp_timer_create(&timer_args, &voice_timer_);
        esp_timer_start_periodic(voice_timer_, 1000000);
    }

    void StopTimer() {
        if (voice_timer_ != nullptr) {
            esp_timer_stop(voice_timer_);
            esp_timer_delete(voice_timer_);
            voice_timer_ = nullptr;
        }
        auto* robot_display = static_cast<RobotFaceLcdDisplay*>(display_);
        if (robot_display->IsTimerActive()) {
            robot_display->HideTimerCountdown();
        }
    }
public:
    /**
     * @brief CONSTRUCTOR - This is the "Main setup" for the whole board.
     * It runs automatically when the board object is created.
     */
    Spotpear_ESP32_S3_1_28_BOX() : boot_button_(BOOT_BUTTON_GPIO) {
        // 1. Setup Touch
        InitializeCodecI2c_Touch();
        InitializeCst816DTouchPad();

        // 2. Setup Audio
        InitializeCodecI2c();

        // 3. Setup Screen
        InitializeSpi();
        InitializeGc9a01Display();
        InitializeButtons();
        if (GetBacklight()) {
            GetBacklight()->RestoreBrightness();
        }

        // 4. Setup Battery monitoring
        InitializePowerSaveTimer();
        InitializePowerManager();

        // ggg-update: add function

        // Register device control tools for the AI
        auto& mcp_server = McpServer::GetInstance();

        mcp_server.AddTool(
            "self.timer.start",
            "Start a countdown timer. Shows a fullscreen timer UI with circular progress on the device screen. "
            "Duration is in seconds. Example: 60 for 1 minute, 300 for 5 minutes.",
            PropertyList({
                Property("duration", kPropertyTypeInteger, 1, 3600)
            }),
            [this](const PropertyList& args) -> ReturnValue {
                int duration = args["duration"].value<int>();
                this->StartTimer(duration);
                return std::string("Timer started for " + std::to_string(duration) + " seconds");
            });

        mcp_server.AddTool(
            "self.timer.stop",
            "Stop the currently running countdown timer and return to normal display.",
            PropertyList(),
            [this](const PropertyList& args) -> ReturnValue {
                this->StopTimer();
                return std::string("Timer stopped");
            });

        mcp_server.AddTool(
            "self.clock.show",
            "Switch the screen to clock mode (standby): a black screen showing only the current time. "
            "The conversation ends after this reply and the device stops listening until the button is pressed. "
            "Use when the user asks to show the clock or go to clock mode.",
            PropertyList(),
            [this](const PropertyList& args) -> ReturnValue {
                this->SetClockMode(true);
                return std::string("Clock mode on");
            });

        mcp_server.AddTool(
            "self.clock.hide",
            "Exit clock mode and return to the normal robot face screen. "
            "Use when the user asks to close the clock or go back to the face.",
            PropertyList(),
            [this](const PropertyList& args) -> ReturnValue {
                this->SetClockMode(false);
                return std::string("Clock mode off");
            });

        mcp_server.AddTool(
            "self.personal.get_info",
            "Personal knowledge base about the user and the people close to them "
            "(names, nicknames, birthdays, favorites, sizes for gifts). "
            "Call this whenever the user asks about themselves, someone they know, gift ideas, "
            "or anything personal you don't already know.",
            PropertyList(),
            [](const PropertyList& args) -> ReturnValue {
                return std::string(kPersonalInfo);
            });
    }

    /**
     * @brief DESTRUCTOR - Cleanup when shutting down.
     */
    ~Spotpear_ESP32_S3_1_28_BOX() {
        if (touchpad_timer_) {
            esp_timer_stop(touchpad_timer_);
            esp_timer_delete(touchpad_timer_);
        }
        if (click_timer_) {
            esp_timer_stop(click_timer_);
            esp_timer_delete(click_timer_);
        }
        if (cst816d_)
            delete cst816d_;
        if (power_save_timer_)
            delete power_save_timer_;
        if (power_manager_)
            delete power_manager_;
        if (display_)
            delete display_;
        if (i2c_bus_)
            i2c_del_master_bus(i2c_bus_);
        if (codec_i2c_bus_)
            i2c_del_master_bus(codec_i2c_bus_);
    }

    // Hardware accessors: These let the main app "Ask" for specific hardware components
    virtual Led* GetLed() override {
        static SingleLed led(BUILTIN_LED_GPIO);
        return &led;
    }

    virtual Display* GetDisplay() override { return display_; }

    virtual Backlight* GetBacklight() override {
        static PwmBacklight backlight(DISPLAY_BACKLIGHT_PIN, DISPLAY_BACKLIGHT_OUTPUT_INVERT);
        return &backlight;
    }

    virtual AudioCodec* GetAudioCodec() override {
        // Sets up the specific ES8311 audio chip using its pins and settings
        static Es8311AudioCodec audio_codec(
            codec_i2c_bus_, I2C_NUM_0, AUDIO_INPUT_SAMPLE_RATE, AUDIO_OUTPUT_SAMPLE_RATE,
            AUDIO_I2S_GPIO_MCLK, AUDIO_I2S_GPIO_BCLK, AUDIO_I2S_GPIO_WS, AUDIO_I2S_GPIO_DOUT,
            AUDIO_I2S_GPIO_DIN, AUDIO_CODEC_PA_PIN, AUDIO_CODEC_ES8311_ADDR);
        return &audio_codec;
    }

    Cst816d* GetTouchpad() { return cst816d_; }

    /**
     * @brief Logic to calculate and return Battery Level.
     */
    virtual bool GetBatteryLevel(int& level, bool& charging, bool& discharging) override {
        if (!power_manager_) {
            level = 0;
            charging = false;
            discharging = true;
            return false;
        }

        static bool last_discharging = false;
        charging = power_manager_->IsCharging();
        discharging = power_manager_->IsDischarging();
        // If we just unplugged, start the power-save timer
        if (discharging != last_discharging) {
            power_save_timer_->SetEnabled(discharging);
            last_discharging = discharging;
        }
        level = power_manager_->GetBatteryLevel();
        return true;
    }

    /**
     * @brief Switches the board between standard and "Low Power" modes.
     */
    virtual void SetPowerSaveLevel(PowerSaveLevel level) override {
        if (level != PowerSaveLevel::LOW_POWER) {
            power_save_timer_->WakeUp();
        }
        WifiBoard::SetPowerSaveLevel(level);
    }
};

// Register this board type so the application knows it's the one currently being used.
DECLARE_BOARD(Spotpear_ESP32_S3_1_28_BOX);
