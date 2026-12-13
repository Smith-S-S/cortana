#pragma once

#include <lvgl.h>
#include <esp_timer.h>

enum class FaceState {
    STANDBY,
    LISTENING,
    SPEAKING,
    THINKING
};

// Eilik/EMO-style animated robot face with two expressive eyes
// Drawn programmatically using LVGL rounded rectangles
// Supports both light and dark themes
class RobotFace {
public:
    // Create on an existing LVGL parent (typically the active screen)
    RobotFace(lv_obj_t* parent, int screen_width, int screen_height);
    ~RobotFace();

    void SetState(FaceState state);
    FaceState GetState() const { return current_state_; }

    // Theme: dark_mode=true means dark background with light eyes
    void SetDarkMode(bool dark_mode);

    // Show/hide the face (e.g., when preview image is displayed)
    void Show();
    void Hide();

private:
    // LVGL objects
    lv_obj_t* parent_ = nullptr;
    lv_obj_t* face_container_ = nullptr;
    lv_obj_t* left_eye_ = nullptr;
    lv_obj_t* right_eye_ = nullptr;
    lv_obj_t* left_pupil_ = nullptr;
    lv_obj_t* right_pupil_ = nullptr;

    // Extra objects for expressions
    lv_obj_t* left_highlight_ = nullptr;   // small shine dot on eye
    lv_obj_t* right_highlight_ = nullptr;
    lv_obj_t* left_lid_top_ = nullptr;     // eyelid overlays for squint/happy
    lv_obj_t* right_lid_top_ = nullptr;
    lv_obj_t* left_lid_bottom_ = nullptr;  // bottom eyelid for happy expression
    lv_obj_t* right_lid_bottom_ = nullptr;

    // Screen dimensions
    int screen_w_;
    int screen_h_;

    // Base eye parameters
    static constexpr int kEyeWidth = 44;
    static constexpr int kEyeHeight = 56;
    static constexpr int kEyeRadius = 16;
    static constexpr int kEyeGap = 28;
    static constexpr int kEyeYOffset = -10;  // above center
    static constexpr int kPupilSize = 12;
    static constexpr int kPupilRadius = 6;
    static constexpr int kHighlightSize = 6;

    // Theme colors
    bool dark_mode_ = true;
    lv_color_t eye_color_;
    lv_color_t pupil_color_;
    lv_color_t highlight_color_;
    lv_color_t lid_color_;  // same as background, used to mask eye edges

    // Current state
    FaceState current_state_ = FaceState::STANDBY;
    bool is_blinking_ = false;
    int speak_phase_ = 0;
    int think_phase_ = 0;

    // LVGL timer handles
    lv_timer_t* blink_timer_ = nullptr;
    lv_timer_t* speak_timer_ = nullptr;
    lv_timer_t* idle_look_timer_ = nullptr;
    lv_timer_t* think_timer_ = nullptr;
    lv_timer_t* listen_timer_ = nullptr;

    // Current pupil offsets
    int pupil_offset_x_ = 0;
    int pupil_offset_y_ = 0;

    // Methods
    void CreateEyes();
    void UpdateColors();
    void SetEyeShape(int width, int height, int radius);
    void SetEyePosition(int y_offset);
    void SetPupilOffset(int dx, int dy);
    void SetLidOverlap(int top_overlap, int bottom_overlap);

    // Animations
    void DoBlink();
    void StartBlinkTimer();
    void StopBlinkTimer();
    void StartSpeakAnim();
    void StopSpeakAnim();
    void StartIdleLookTimer();
    void StopIdleLookTimer();
    void DoIdleLook();
    void StartThinkAnim();
    void StopThinkAnim();
    void StartListenAnim();
    void StopListenAnim();

    void StopAllAnims();
    void TransitionToStandby();
    void TransitionToListening();
    void TransitionToSpeaking();
    void TransitionToThinking();

    // Static callbacks
    static void BlinkTimerCb(lv_timer_t* timer);
    static void SpeakTimerCb(lv_timer_t* timer);
    static void IdleLookTimerCb(lv_timer_t* timer);
    static void ThinkTimerCb(lv_timer_t* timer);
    static void ListenTimerCb(lv_timer_t* timer);
};
