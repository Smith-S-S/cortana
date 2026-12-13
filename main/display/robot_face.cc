#include "robot_face.h"
#include <esp_log.h>
#include <cstdlib>

#define TAG "RobotFace"

// ============================================================================
// Construction / Destruction
// ============================================================================

RobotFace::RobotFace(lv_obj_t* parent, int screen_width, int screen_height)
    : parent_(parent), screen_w_(screen_width), screen_h_(screen_height)
{
    // Default to dark mode colors
    SetDarkMode(true);
    CreateEyes();
    StartBlinkTimer();
    StartIdleLookTimer();
}

RobotFace::~RobotFace()
{
    StopAllAnims();
    if (face_container_) {
        lv_obj_del(face_container_);
    }
}

// ============================================================================
// Theme / Colors
// ============================================================================

void RobotFace::SetDarkMode(bool dark_mode)
{
    dark_mode_ = dark_mode;
    if (dark_mode) {
        eye_color_ = lv_color_white();
        pupil_color_ = lv_color_hex(0x1A1A1A);
        highlight_color_ = lv_color_hex(0xFFFFFF);
        lid_color_ = lv_color_black();
    } else {
        eye_color_ = lv_color_hex(0x2D2D2D);
        pupil_color_ = lv_color_white();
        highlight_color_ = lv_color_hex(0x555555);
        lid_color_ = lv_color_white();
    }
    UpdateColors();
}

void RobotFace::UpdateColors()
{
    if (!left_eye_) return;  // not created yet

    lv_obj_set_style_bg_color(left_eye_, eye_color_, 0);
    lv_obj_set_style_bg_color(right_eye_, eye_color_, 0);
    lv_obj_set_style_bg_color(left_pupil_, pupil_color_, 0);
    lv_obj_set_style_bg_color(right_pupil_, pupil_color_, 0);
    lv_obj_set_style_bg_color(left_highlight_, highlight_color_, 0);
    lv_obj_set_style_bg_color(right_highlight_, highlight_color_, 0);
    lv_obj_set_style_bg_color(left_lid_top_, lid_color_, 0);
    lv_obj_set_style_bg_color(right_lid_top_, lid_color_, 0);
    lv_obj_set_style_bg_color(left_lid_bottom_, lid_color_, 0);
    lv_obj_set_style_bg_color(right_lid_bottom_, lid_color_, 0);
}

// ============================================================================
// Eye Creation
// ============================================================================

void RobotFace::CreateEyes()
{
    // Container for both eyes — transparent, centered
    face_container_ = lv_obj_create(parent_);
    lv_obj_remove_style_all(face_container_);
    lv_obj_set_size(face_container_, screen_w_, screen_h_);
    lv_obj_center(face_container_);
    lv_obj_clear_flag(face_container_, LV_OBJ_FLAG_SCROLLABLE);

    int cx = screen_w_ / 2;
    int cy = screen_h_ / 2 + kEyeYOffset;

    // ---- Left eye ----
    left_eye_ = lv_obj_create(face_container_);
    lv_obj_remove_style_all(left_eye_);
    lv_obj_set_size(left_eye_, kEyeWidth, kEyeHeight);
    lv_obj_set_style_bg_color(left_eye_, eye_color_, 0);
    lv_obj_set_style_bg_opa(left_eye_, LV_OPA_COVER, 0);
    lv_obj_set_style_radius(left_eye_, kEyeRadius, 0);
    lv_obj_set_pos(left_eye_, cx - kEyeGap / 2 - kEyeWidth, cy - kEyeHeight / 2);
    lv_obj_clear_flag(left_eye_, LV_OBJ_FLAG_SCROLLABLE);

    // ---- Right eye ----
    right_eye_ = lv_obj_create(face_container_);
    lv_obj_remove_style_all(right_eye_);
    lv_obj_set_size(right_eye_, kEyeWidth, kEyeHeight);
    lv_obj_set_style_bg_color(right_eye_, eye_color_, 0);
    lv_obj_set_style_bg_opa(right_eye_, LV_OPA_COVER, 0);
    lv_obj_set_style_radius(right_eye_, kEyeRadius, 0);
    lv_obj_set_pos(right_eye_, cx + kEyeGap / 2, cy - kEyeHeight / 2);
    lv_obj_clear_flag(right_eye_, LV_OBJ_FLAG_SCROLLABLE);

    // ---- Left pupil ----
    left_pupil_ = lv_obj_create(left_eye_);
    lv_obj_remove_style_all(left_pupil_);
    lv_obj_set_size(left_pupil_, kPupilSize, kPupilSize);
    lv_obj_set_style_bg_color(left_pupil_, pupil_color_, 0);
    lv_obj_set_style_bg_opa(left_pupil_, LV_OPA_COVER, 0);
    lv_obj_set_style_radius(left_pupil_, kPupilRadius, 0);
    lv_obj_center(left_pupil_);

    // ---- Right pupil ----
    right_pupil_ = lv_obj_create(right_eye_);
    lv_obj_remove_style_all(right_pupil_);
    lv_obj_set_size(right_pupil_, kPupilSize, kPupilSize);
    lv_obj_set_style_bg_color(right_pupil_, pupil_color_, 0);
    lv_obj_set_style_bg_opa(right_pupil_, LV_OPA_COVER, 0);
    lv_obj_set_style_radius(right_pupil_, kPupilRadius, 0);
    lv_obj_center(right_pupil_);

    // ---- Highlight dots (small shine on upper-right of each eye) ----
    left_highlight_ = lv_obj_create(left_eye_);
    lv_obj_remove_style_all(left_highlight_);
    lv_obj_set_size(left_highlight_, kHighlightSize, kHighlightSize);
    lv_obj_set_style_bg_color(left_highlight_, highlight_color_, 0);
    lv_obj_set_style_bg_opa(left_highlight_, LV_OPA_60, 0);
    lv_obj_set_style_radius(left_highlight_, kHighlightSize / 2, 0);
    lv_obj_align(left_highlight_, LV_ALIGN_TOP_RIGHT, -6, 8);

    right_highlight_ = lv_obj_create(right_eye_);
    lv_obj_remove_style_all(right_highlight_);
    lv_obj_set_size(right_highlight_, kHighlightSize, kHighlightSize);
    lv_obj_set_style_bg_color(right_highlight_, highlight_color_, 0);
    lv_obj_set_style_bg_opa(right_highlight_, LV_OPA_60, 0);
    lv_obj_set_style_radius(right_highlight_, kHighlightSize / 2, 0);
    lv_obj_align(right_highlight_, LV_ALIGN_TOP_RIGHT, -6, 8);

    // ---- Eyelid overlays (used to create squint/happy expressions) ----
    // These sit ON TOP of the eye and are colored the same as the background
    // to "cover" parts of the eye, creating eyelid effects.

    // Top lids
    left_lid_top_ = lv_obj_create(face_container_);
    lv_obj_remove_style_all(left_lid_top_);
    lv_obj_set_size(left_lid_top_, kEyeWidth + 4, 0);  // start with 0 height = invisible
    lv_obj_set_style_bg_color(left_lid_top_, lid_color_, 0);
    lv_obj_set_style_bg_opa(left_lid_top_, LV_OPA_COVER, 0);
    lv_obj_set_style_radius(left_lid_top_, 0, 0);
    lv_obj_set_pos(left_lid_top_, cx - kEyeGap / 2 - kEyeWidth - 2, cy - kEyeHeight / 2 - 2);
    lv_obj_clear_flag(left_lid_top_, LV_OBJ_FLAG_SCROLLABLE);

    right_lid_top_ = lv_obj_create(face_container_);
    lv_obj_remove_style_all(right_lid_top_);
    lv_obj_set_size(right_lid_top_, kEyeWidth + 4, 0);
    lv_obj_set_style_bg_color(right_lid_top_, lid_color_, 0);
    lv_obj_set_style_bg_opa(right_lid_top_, LV_OPA_COVER, 0);
    lv_obj_set_style_radius(right_lid_top_, 0, 0);
    lv_obj_set_pos(right_lid_top_, cx + kEyeGap / 2 - 2, cy - kEyeHeight / 2 - 2);
    lv_obj_clear_flag(right_lid_top_, LV_OBJ_FLAG_SCROLLABLE);

    // Bottom lids
    left_lid_bottom_ = lv_obj_create(face_container_);
    lv_obj_remove_style_all(left_lid_bottom_);
    lv_obj_set_size(left_lid_bottom_, kEyeWidth + 4, 0);
    lv_obj_set_style_bg_color(left_lid_bottom_, lid_color_, 0);
    lv_obj_set_style_bg_opa(left_lid_bottom_, LV_OPA_COVER, 0);
    lv_obj_set_style_radius(left_lid_bottom_, 0, 0);
    // Position at bottom of eye (will be adjusted dynamically)
    lv_obj_set_pos(left_lid_bottom_, cx - kEyeGap / 2 - kEyeWidth - 2, cy + kEyeHeight / 2);
    lv_obj_clear_flag(left_lid_bottom_, LV_OBJ_FLAG_SCROLLABLE);

    right_lid_bottom_ = lv_obj_create(face_container_);
    lv_obj_remove_style_all(right_lid_bottom_);
    lv_obj_set_size(right_lid_bottom_, kEyeWidth + 4, 0);
    lv_obj_set_style_bg_color(right_lid_bottom_, lid_color_, 0);
    lv_obj_set_style_bg_opa(right_lid_bottom_, LV_OPA_COVER, 0);
    lv_obj_set_style_radius(right_lid_bottom_, 0, 0);
    lv_obj_set_pos(right_lid_bottom_, cx + kEyeGap / 2 - 2, cy + kEyeHeight / 2);
    lv_obj_clear_flag(right_lid_bottom_, LV_OBJ_FLAG_SCROLLABLE);
}

// ============================================================================
// Eye Shape / Position Manipulation
// ============================================================================

void RobotFace::SetEyeShape(int width, int height, int radius)
{
    int cx = screen_w_ / 2;
    int cy = screen_h_ / 2 + kEyeYOffset;

    lv_obj_set_size(left_eye_, width, height);
    lv_obj_set_style_radius(left_eye_, radius, 0);
    lv_obj_set_pos(left_eye_, cx - kEyeGap / 2 - width, cy - height / 2);

    lv_obj_set_size(right_eye_, width, height);
    lv_obj_set_style_radius(right_eye_, radius, 0);
    lv_obj_set_pos(right_eye_, cx + kEyeGap / 2, cy - height / 2);
}

void RobotFace::SetEyePosition(int y_offset)
{
    int cx = screen_w_ / 2;
    int cy = screen_h_ / 2 + kEyeYOffset + y_offset;
    int w = lv_obj_get_width(left_eye_);
    int h = lv_obj_get_height(left_eye_);

    lv_obj_set_pos(left_eye_, cx - kEyeGap / 2 - w, cy - h / 2);
    lv_obj_set_pos(right_eye_, cx + kEyeGap / 2, cy - h / 2);
}

void RobotFace::SetPupilOffset(int dx, int dy)
{
    pupil_offset_x_ = dx;
    pupil_offset_y_ = dy;
    lv_obj_align(left_pupil_, LV_ALIGN_CENTER, dx, dy);
    lv_obj_align(right_pupil_, LV_ALIGN_CENTER, dx, dy);
}

void RobotFace::SetLidOverlap(int top_overlap, int bottom_overlap)
{
    // top_overlap: how many pixels the top lid covers the eye from above
    // bottom_overlap: how many pixels the bottom lid covers from below
    int cx = screen_w_ / 2;
    int cy = screen_h_ / 2 + kEyeYOffset;
    int w = lv_obj_get_width(left_eye_);
    int h = lv_obj_get_height(left_eye_);
    int eye_top = cy - h / 2;
    int eye_bottom = cy + h / 2;

    // Top lids
    lv_obj_set_size(left_lid_top_, w + 4, top_overlap > 0 ? top_overlap : 0);
    lv_obj_set_pos(left_lid_top_, cx - kEyeGap / 2 - w - 2, eye_top - 2);
    lv_obj_set_size(right_lid_top_, w + 4, top_overlap > 0 ? top_overlap : 0);
    lv_obj_set_pos(right_lid_top_, cx + kEyeGap / 2 - 2, eye_top - 2);

    // Bottom lids
    lv_obj_set_size(left_lid_bottom_, w + 4, bottom_overlap > 0 ? bottom_overlap : 0);
    lv_obj_set_pos(left_lid_bottom_, cx - kEyeGap / 2 - w - 2, eye_bottom - bottom_overlap + 2);
    lv_obj_set_size(right_lid_bottom_, w + 4, bottom_overlap > 0 ? bottom_overlap : 0);
    lv_obj_set_pos(right_lid_bottom_, cx + kEyeGap / 2 - 2, eye_bottom - bottom_overlap + 2);
}

// ============================================================================
// Show / Hide
// ============================================================================

void RobotFace::Show()
{
    if (face_container_) {
        lv_obj_remove_flag(face_container_, LV_OBJ_FLAG_HIDDEN);
    }
}

void RobotFace::Hide()
{
    if (face_container_) {
        lv_obj_add_flag(face_container_, LV_OBJ_FLAG_HIDDEN);
    }
}

// ============================================================================
// State Machine
// ============================================================================

void RobotFace::SetState(FaceState state)
{
    if (state == current_state_) return;

    // Clean up all state-specific animations
    StopAllAnims();

    current_state_ = state;

    switch (state) {
        case FaceState::STANDBY:   TransitionToStandby();   break;
        case FaceState::LISTENING: TransitionToListening(); break;
        case FaceState::SPEAKING:  TransitionToSpeaking();  break;
        case FaceState::THINKING:  TransitionToThinking();  break;
    }

    ESP_LOGI(TAG, "Face state -> %d", (int)state);
}

// ---- STANDBY: Relaxed, normal eyes, random idle gaze ----
void RobotFace::TransitionToStandby()
{
    SetEyeShape(kEyeWidth, kEyeHeight, kEyeRadius);
    SetEyePosition(0);
    SetPupilOffset(0, 0);
    SetLidOverlap(0, 0);
    // Show highlights
    lv_obj_set_style_bg_opa(left_highlight_, LV_OPA_60, 0);
    lv_obj_set_style_bg_opa(right_highlight_, LV_OPA_60, 0);
    StartBlinkTimer();
    StartIdleLookTimer();
}

// ---- LISTENING: Wide open alert eyes, pupils slightly up, subtle pulse ----
void RobotFace::TransitionToListening()
{
    int h = kEyeHeight * 135 / 100;  // 35% taller
    int w = kEyeWidth * 115 / 100;   // 15% wider
    SetEyeShape(w, h, kEyeRadius + 4);
    SetEyePosition(-6);  // shift up
    SetPupilOffset(0, -3);  // pupils look slightly up (attentive)
    SetLidOverlap(0, 0);
    // Bright highlights for "alert" look
    lv_obj_set_style_bg_opa(left_highlight_, LV_OPA_90, 0);
    lv_obj_set_style_bg_opa(right_highlight_, LV_OPA_90, 0);
    // Larger pupils when listening
    lv_obj_set_size(left_pupil_, kPupilSize + 4, kPupilSize + 4);
    lv_obj_set_style_radius(left_pupil_, (kPupilSize + 4) / 2, 0);
    lv_obj_set_size(right_pupil_, kPupilSize + 4, kPupilSize + 4);
    lv_obj_set_style_radius(right_pupil_, (kPupilSize + 4) / 2, 0);
    StartBlinkTimer();
    StartListenAnim();
}

// ---- SPEAKING: Happy/content eyes (bottom lid up = smile), gentle bounce ----
void RobotFace::TransitionToSpeaking()
{
    SetEyeShape(kEyeWidth, kEyeHeight, kEyeRadius);
    SetEyePosition(0);
    SetPupilOffset(0, 0);
    // Bottom lids come up to create "happy/smiling eyes" effect
    SetLidOverlap(0, kEyeHeight * 25 / 100);
    // Normal pupils
    lv_obj_set_size(left_pupil_, kPupilSize, kPupilSize);
    lv_obj_set_style_radius(left_pupil_, kPupilRadius, 0);
    lv_obj_set_size(right_pupil_, kPupilSize, kPupilSize);
    lv_obj_set_style_radius(right_pupil_, kPupilRadius, 0);
    lv_obj_set_style_bg_opa(left_highlight_, LV_OPA_60, 0);
    lv_obj_set_style_bg_opa(right_highlight_, LV_OPA_60, 0);
    StartBlinkTimer();
    StartSpeakAnim();
}

// ---- THINKING: Squinted eyes, pupils drift side to side ----
void RobotFace::TransitionToThinking()
{
    int h = kEyeHeight * 60 / 100;  // 40% shorter (squint)
    SetEyeShape(kEyeWidth + 4, h, kEyeRadius - 2);
    SetEyePosition(4);  // shift down
    SetPupilOffset(8, -2);  // looking to the side
    SetLidOverlap(0, 0);
    // Normal pupils
    lv_obj_set_size(left_pupil_, kPupilSize, kPupilSize);
    lv_obj_set_style_radius(left_pupil_, kPupilRadius, 0);
    lv_obj_set_size(right_pupil_, kPupilSize, kPupilSize);
    lv_obj_set_style_radius(right_pupil_, kPupilRadius, 0);
    // Dim highlights for contemplative look
    lv_obj_set_style_bg_opa(left_highlight_, LV_OPA_30, 0);
    lv_obj_set_style_bg_opa(right_highlight_, LV_OPA_30, 0);
    StartBlinkTimer();
    StartThinkAnim();
}

// ============================================================================
// Stop All Animations
// ============================================================================

void RobotFace::StopAllAnims()
{
    StopBlinkTimer();
    StopSpeakAnim();
    StopIdleLookTimer();
    StopThinkAnim();
    StopListenAnim();
    // Reset lid overlaps
    SetLidOverlap(0, 0);
    // Reset pupil size to default
    if (left_pupil_) {
        lv_obj_set_size(left_pupil_, kPupilSize, kPupilSize);
        lv_obj_set_style_radius(left_pupil_, kPupilRadius, 0);
    }
    if (right_pupil_) {
        lv_obj_set_size(right_pupil_, kPupilSize, kPupilSize);
        lv_obj_set_style_radius(right_pupil_, kPupilRadius, 0);
    }
}

// ============================================================================
// Blink Animation
// ============================================================================

void RobotFace::BlinkTimerCb(lv_timer_t* timer)
{
    auto* self = static_cast<RobotFace*>(lv_timer_get_user_data(timer));
    if (self && !self->is_blinking_) {
        self->DoBlink();
    }
}

void RobotFace::DoBlink()
{
    if (is_blinking_) return;
    is_blinking_ = true;

    int cur_w = lv_obj_get_width(left_eye_);

    // Close eyes: shrink to thin line
    SetEyeShape(cur_w, 3, 2);

    // Determine target shape based on current state
    int target_w, target_h, target_r;
    switch (current_state_) {
        case FaceState::LISTENING:
            target_w = kEyeWidth * 115 / 100;
            target_h = kEyeHeight * 135 / 100;
            target_r = kEyeRadius + 4;
            break;
        case FaceState::THINKING:
            target_w = kEyeWidth + 4;
            target_h = kEyeHeight * 60 / 100;
            target_r = kEyeRadius - 2;
            break;
        default:
            target_w = kEyeWidth;
            target_h = kEyeHeight;
            target_r = kEyeRadius;
            break;
    }

    struct ReopenCtx {
        RobotFace* face;
        int w, h, r;
    };
    auto* rctx = new ReopenCtx{this, target_w, target_h, target_r};

    lv_timer_t* reopen = lv_timer_create([](lv_timer_t* t) {
        auto* c = static_cast<ReopenCtx*>(lv_timer_get_user_data(t));
        c->face->SetEyeShape(c->w, c->h, c->r);
        c->face->is_blinking_ = false;
        delete c;
        lv_timer_del(t);
    }, 120, rctx);
    lv_timer_set_repeat_count(reopen, 1);
}

void RobotFace::StartBlinkTimer()
{
    if (blink_timer_) return;
    blink_timer_ = lv_timer_create(BlinkTimerCb, 3500, this);
}

void RobotFace::StopBlinkTimer()
{
    if (blink_timer_) {
        lv_timer_del(blink_timer_);
        blink_timer_ = nullptr;
    }
}

// ============================================================================
// Speaking Animation (happy eyes with gentle bounce)
// ============================================================================

void RobotFace::SpeakTimerCb(lv_timer_t* timer)
{
    auto* self = static_cast<RobotFace*>(lv_timer_get_user_data(timer));
    if (!self || self->is_blinking_) return;

    self->speak_phase_ = (self->speak_phase_ + 1) % 12;

    // Gentle vertical oscillation + bottom lid bounce for lively speech
    static const int eye_offsets[] = {0, 1, 3, 4, 3, 1, 0, -1, -2, -2, -1, 0};
    static const int lid_offsets[] = {14, 13, 11, 10, 11, 13, 14, 15, 16, 16, 15, 14};
    int h = kEyeHeight + eye_offsets[self->speak_phase_];
    self->SetEyeShape(kEyeWidth, h, kEyeRadius);
    self->SetLidOverlap(0, lid_offsets[self->speak_phase_]);
}

void RobotFace::StartSpeakAnim()
{
    speak_phase_ = 0;
    if (speak_timer_) return;
    speak_timer_ = lv_timer_create(SpeakTimerCb, 120, this);
}

void RobotFace::StopSpeakAnim()
{
    if (speak_timer_) {
        lv_timer_del(speak_timer_);
        speak_timer_ = nullptr;
    }
    speak_phase_ = 0;
}

// ============================================================================
// Idle Look Animation (random gaze direction during standby)
// ============================================================================

void RobotFace::IdleLookTimerCb(lv_timer_t* timer)
{
    auto* self = static_cast<RobotFace*>(lv_timer_get_user_data(timer));
    if (self && self->current_state_ == FaceState::STANDBY && !self->is_blinking_) {
        self->DoIdleLook();
    }
}

void RobotFace::DoIdleLook()
{
    int dx = (rand() % 13) - 6;  // -6 to +6
    int dy = (rand() % 9) - 4;   // -4 to +4
    SetPupilOffset(dx, dy);
}

void RobotFace::StartIdleLookTimer()
{
    if (idle_look_timer_) return;
    idle_look_timer_ = lv_timer_create(IdleLookTimerCb, 4000, this);
}

void RobotFace::StopIdleLookTimer()
{
    if (idle_look_timer_) {
        lv_timer_del(idle_look_timer_);
        idle_look_timer_ = nullptr;
    }
}

// ============================================================================
// Thinking Animation (pupils drift side to side)
// ============================================================================

void RobotFace::ThinkTimerCb(lv_timer_t* timer)
{
    auto* self = static_cast<RobotFace*>(lv_timer_get_user_data(timer));
    if (!self || self->is_blinking_) return;

    self->think_phase_ = (self->think_phase_ + 1) % 16;

    // Slow side-to-side drift: right -> center -> left -> center
    static const int dx_pattern[] = {8, 9, 10, 10, 9, 8, 6, 3, 0, -3, -6, -8, -6, -3, 0, 3};
    static const int dy_pattern[] = {-2, -2, -1, 0, 0, -1, -2, -2, -2, -2, -1, 0, 0, -1, -2, -2};
    self->SetPupilOffset(dx_pattern[self->think_phase_], dy_pattern[self->think_phase_]);
}

void RobotFace::StartThinkAnim()
{
    think_phase_ = 0;
    if (think_timer_) return;
    think_timer_ = lv_timer_create(ThinkTimerCb, 200, this);
}

void RobotFace::StopThinkAnim()
{
    if (think_timer_) {
        lv_timer_del(think_timer_);
        think_timer_ = nullptr;
    }
    think_phase_ = 0;
}

// ============================================================================
// Listening Animation (subtle pulse — eyes grow/shrink slightly)
// ============================================================================

void RobotFace::ListenTimerCb(lv_timer_t* timer)
{
    auto* self = static_cast<RobotFace*>(lv_timer_get_user_data(timer));
    if (!self || self->is_blinking_) return;

    // Use speak_phase_ as a general-purpose counter
    self->speak_phase_ = (self->speak_phase_ + 1) % 20;

    // Subtle breathing pulse: eyes get slightly bigger then smaller
    static const int w_offsets[] = {0, 0, 1, 1, 2, 2, 2, 1, 1, 0, 0, 0, -1, -1, -1, -1, -1, 0, 0, 0};
    static const int h_offsets[] = {0, 1, 2, 3, 4, 4, 3, 2, 1, 0, 0, -1, -2, -2, -2, -2, -1, 0, 0, 0};

    int base_w = kEyeWidth * 115 / 100;
    int base_h = kEyeHeight * 135 / 100;
    int w = base_w + w_offsets[self->speak_phase_];
    int h = base_h + h_offsets[self->speak_phase_];
    self->SetEyeShape(w, h, kEyeRadius + 4);
}

void RobotFace::StartListenAnim()
{
    speak_phase_ = 0;
    if (listen_timer_) return;
    listen_timer_ = lv_timer_create(ListenTimerCb, 100, this);
}

void RobotFace::StopListenAnim()
{
    if (listen_timer_) {
        lv_timer_del(listen_timer_);
        listen_timer_ = nullptr;
    }
}
