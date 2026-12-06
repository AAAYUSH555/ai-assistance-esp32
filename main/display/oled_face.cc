#include "oled_face.h"

#include <cctype>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <string>

#include <esp_random.h>

#include "device_state_event.h"

OledFace::OledFace(int width, int height) : width_(width), height_(height) {
    if (width_ > 32) {
        width_ = 32;
    }
    if (height_ > 48) {
        height_ = 48;
    }

    auto signals = state_signals_;
    state_callback_id_ = DeviceStateEventManager::GetInstance()
                             .RegisterStateChangeCallback(
                                 [signals](DeviceState, DeviceState current) {
                                     signals->speaking.store(current == kDeviceStateSpeaking);
                                     signals->listening.store(current == kDeviceStateListening);
                                     signals->state_changed.store(true);
                                 });
}

OledFace::~OledFace() {
    if (state_callback_id_ != 0) {
        DeviceStateEventManager::GetInstance()
            .UnregisterStateChangeCallback(state_callback_id_);
        state_callback_id_ = 0;
    }
    if (timer_ != nullptr) {
        lv_timer_delete(timer_);
        timer_ = nullptr;
    }
}

lv_obj_t* OledFace::Create(lv_obj_t* parent) {
    canvas_ = lv_canvas_create(parent);
    lv_canvas_set_buffer(canvas_, buffer_, width_, height_, LV_COLOR_FORMAT_A8);
    lv_obj_set_size(canvas_, width_, height_);
    lv_obj_remove_flag(canvas_, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_bg_opa(canvas_, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(canvas_, 0, 0);
    lv_obj_set_style_pad_all(canvas_, 0, 0);
    // The A8 buffer is an alpha mask: paint it with the same ink colour as
    // the rest of the OLED UI (black in LVGL terms).
    lv_obj_set_style_image_recolor(canvas_, lv_color_black(), 0);
    lv_obj_set_style_image_recolor_opa(canvas_, LV_OPA_COVER, 0);

    memset(buffer_, 0, sizeof(buffer_));

    uint32_t now = lv_tick_get();
    next_blink_ms_ = now + 1200 + (esp_random() % 1500);
    next_gaze_ms_ = now + 1000 + (esp_random() % 1200);
    timer_ = lv_timer_create(TimerCallback, 40, this);

    Render(0.0f, 0.0f);
    return canvas_;
}

void OledFace::SetEmotion(const char* emotion) {
    expression_ = EmotionToExpression(emotion);
}

void OledFace::SetDeviceState(DeviceState state) {
    state_signals_->speaking.store(state == kDeviceStateSpeaking);
    state_signals_->listening.store(state == kDeviceStateListening);
    state_signals_->state_changed.store(true);
}

OledFace::Expression OledFace::EmotionToExpression(const char* emotion) {
    if (emotion == nullptr || emotion[0] == '\0') {
        return kNeutral;
    }

    std::string text(emotion);
    for (char& c : text) {
        c = static_cast<char>(tolower(static_cast<unsigned char>(c)));
    }
    auto has = [&text](const char* needle) {
        return text.find(needle) != std::string::npos;
    };

    if (has("laugh")) {
        return kLaughing;
    }
    if (has("wink")) {
        return kWink;
    }
    if (has("lov") || has("kiss") || has("heart")) {
        return kHeart;
    }
    if (has("dizzy") || has("confus")) {
        return kDizzy;
    }
    if (has("cool") || has("confident")) {
        return kCool;
    }
    if (has("happy") || has("funny") || has("silly") || has("delicious") ||
        has("relax") || has("proud") || has("excited")) {
        return kHappy;
    }
    if (has("sad") || has("cry") || has("embarrass") || has("shy")) {
        return kSad;
    }
    if (has("angry") || has("annoy")) {
        return kAngry;
    }
    if (has("surpris") || has("shock") || has("wow")) {
        return kSurprised;
    }
    if (has("think")) {
        return kThinking;
    }
    if (has("sleep") || has("tired") || has("bored")) {
        return kSleepy;
    }
    return kNeutral;
}

void OledFace::TimerCallback(lv_timer_t* timer) {
    auto* face = static_cast<OledFace*>(lv_timer_get_user_data(timer));
    if (face != nullptr) {
        face->Tick(lv_tick_get());
    }
}

void OledFace::Tick(uint32_t now_ms) {
    anim_ms_ = now_ms;

    if (state_signals_->state_changed.exchange(false)) {
        if (state_signals_->listening.load()) {
            target_pupil_x_ = 0.0f;
            target_pupil_y_ = 0.7f;
        } else {
            target_pupil_x_ = 0.0f;
            target_pupil_y_ = 0.0f;
        }
        next_gaze_ms_ = now_ms + 700;
    }

    if (!blinking_ && static_cast<int32_t>(now_ms - next_blink_ms_) >= 0) {
        blinking_ = true;
        blink_start_ms_ = now_ms;
        next_blink_ms_ = now_ms + 2600 + (esp_random() % 3200);
    }

    float blink = 0.0f;
    if (blinking_) {
        uint32_t elapsed = now_ms - blink_start_ms_;
        if (elapsed < 80) {
            blink = static_cast<float>(elapsed) / 80.0f;
        } else if (elapsed < 150) {
            blink = 1.0f;
        } else if (elapsed < 250) {
            blink = 1.0f - static_cast<float>(elapsed - 150) / 100.0f;
        } else {
            blinking_ = false;
            blink = 0.0f;
        }
    }

    if (static_cast<int32_t>(now_ms - next_gaze_ms_) >= 0) {
        if (state_signals_->speaking.load() || state_signals_->listening.load()) {
            target_pupil_x_ = 0.0f;
            target_pupil_y_ = state_signals_->listening.load() ? 0.7f : 0.0f;
        } else if (expression_ == kThinking) {
            target_pupil_x_ = -1.0f;
            target_pupil_y_ = -1.4f;
        } else if (expression_ == kSad) {
            target_pupil_x_ = 0.0f;
            target_pupil_y_ = 1.2f;
        } else if (expression_ == kSurprised || expression_ == kAngry) {
            target_pupil_x_ = 0.0f;
            target_pupil_y_ = 0.0f;
        } else {
            int rx = static_cast<int>(esp_random() % 5) - 2;
            int ry = static_cast<int>(esp_random() % 5) - 2;
            target_pupil_x_ = rx * 0.55f;
            target_pupil_y_ = ry * 0.45f;
        }
        next_gaze_ms_ = now_ms + 900 + (esp_random() % 2400);
    }

    pupil_x_ += (target_pupil_x_ - pupil_x_) * 0.18f;
    pupil_y_ += (target_pupil_y_ - pupil_y_) * 0.18f;

    float mouth_open = 0.0f;
    if (state_signals_->speaking.load()) {
        float phase = now_ms * 0.013f;
        float wobble = 0.5f + 0.5f * sinf(phase * 2.7f);
        mouth_open = 0.2f + 0.8f * (0.5f + 0.5f * sinf(phase)) * wobble;
    }

    int blink_sig = static_cast<int>(lroundf(blink * 24.0f));
    int px_sig = static_cast<int>(lroundf(pupil_x_ * 4.0f)) + 8;
    int py_sig = static_cast<int>(lroundf(pupil_y_ * 4.0f)) + 8;
    int open_sig = static_cast<int>(lroundf(mouth_open * 24.0f));
    uint32_t anim_sig = 0;
    switch (expression_) {
        case kLaughing:
            anim_sig = (now_ms / 90u) & 0x1Fu;
            break;
        case kDizzy:
            anim_sig = (now_ms / 120u) & 0x1Fu;
            break;
        case kWink:
            anim_sig = (now_ms / 300u) & 0x1Fu;
            break;
        case kHeart:
            anim_sig = (now_ms / 250u) & 0x1Fu;
            break;
        default:
            break;
    }
    uint32_t signature = static_cast<uint32_t>(blink_sig) |
                         (static_cast<uint32_t>(px_sig & 0x1F) << 5) |
                         (static_cast<uint32_t>(py_sig & 0x1F) << 10) |
                         (static_cast<uint32_t>(open_sig & 0x1F) << 15) |
                         (static_cast<uint32_t>(expression_) << 20) |
                         (static_cast<uint32_t>(state_signals_->speaking.load() ? 1 : 0) << 24) |
                         (anim_sig << 25);
    if (signature == last_signature_) {
        return;
    }
    last_signature_ = signature;

    Render(blink, mouth_open);
}

void OledFace::Render(float blink, float mouth_open) {
    memset(buffer_, 0, sizeof(buffer_));
    DrawEyebrows();
    DrawEyes(blink);
    DrawMouth(mouth_open);
    if (canvas_ != nullptr) {
        lv_obj_invalidate(canvas_);
    }
}

void OledFace::DrawEyebrows() {
    switch (expression_) {
        case kAngry:
            DrawLine(6, 8, 12, 11, 2);
            DrawLine(20, 11, 26, 8, 2);
            break;
        case kSad:
            DrawLine(6, 11, 12, 8, 2);
            DrawLine(20, 8, 26, 11, 2);
            break;
        case kSurprised:
            DrawLine(6, 6, 12, 6, 1);
            DrawLine(20, 6, 26, 6, 1);
            break;
        case kThinking:
            DrawLine(20, 6, 26, 8, 1);
            break;
        case kLaughing:
            DrawLine(6, 6, 12, 6, 1);
            DrawLine(20, 6, 26, 6, 1);
            break;
        case kWink:
            DrawLine(20, 6, 26, 5, 1);
            break;
        case kCool:
            DrawLine(5, 7, 12, 7, 1);
            DrawLine(19, 7, 26, 7, 1);
            break;
        default:
            break;
    }
}

void OledFace::DrawOpenEye(int x, int y, int h, float blink) {
    int visible_h = static_cast<int>(lroundf(h * (1.0f - blink * 0.92f)));
    if (visible_h < 3) {
        visible_h = 3;
    }
    int top = y + (h - visible_h) / 2;

    FillRoundRect(x, top, 8, visible_h, 3);

    if (visible_h >= 10) {
        int dx = static_cast<int>(lroundf(pupil_x_));
        int dy = static_cast<int>(lroundf(pupil_y_));
        if (dx > 1) dx = 1;
        if (dx < -1) dx = -1;
        if (dy > 2) dy = 2;
        if (dy < -2) dy = -2;

        int pupil_y = top + visible_h / 2 + dy - 2;
        FillRoundRect(x + 4 + dx - 1, pupil_y, 3, 5, 1, 0);
    }
}

void OledFace::DrawEyes(float blink) {
    const int left_x = 5;
    const int right_x = 19;
    const int eye_y = 10;
    const int eye_h = 13;

    if (expression_ == kLaughing) {
        // Laughing eyes: two happy arches (^ ^).
        DrawQuad(left_x, eye_y + 10, left_x + 4, eye_y + 1, left_x + 8, eye_y + 10, 2);
        DrawQuad(right_x, eye_y + 10, right_x + 4, eye_y + 1, right_x + 8, eye_y + 10, 2);
        return;
    }

    if (expression_ == kHappy && blink < 0.45f) {
        // Happy eyes: two little arches (^ ^).
        DrawQuad(left_x, eye_y + 10, left_x + 4, eye_y + 1, left_x + 8, eye_y + 10, 2);
        DrawQuad(right_x, eye_y + 10, right_x + 4, eye_y + 1, right_x + 8, eye_y + 10, 2);
        return;
    }

    if (expression_ == kCool) {
        // Sunglasses with a bridge and two lens glints.
        FillRoundRect(4, 11, 11, 7, 2);
        FillRoundRect(17, 11, 11, 7, 2);
        FillRect(14, 13, 4, 2);
        FillRoundRect(6, 13, 3, 2, 1, 0);
        FillRoundRect(19, 13, 3, 2, 1, 0);
        return;
    }

    if (expression_ == kDizzy) {
        // X eyes plus a sparkle that hops around the corners.
        DrawLine(left_x + 1, 12, left_x + 7, 20, 2);
        DrawLine(left_x + 7, 12, left_x + 1, 20, 2);
        DrawLine(right_x + 1, 12, right_x + 7, 20, 2);
        DrawLine(right_x + 7, 12, right_x + 1, 20, 2);
        static const int kSparkX[4] = {2, 29, 2, 29};
        static const int kSparkY[4] = {7, 7, 29, 29};
        int step = (anim_ms_ / 180u) % 4u;
        DrawSparkle(kSparkX[step], kSparkY[step]);
        return;
    }

    if (blink > 0.45f || expression_ == kSleepy) {
        FillRoundRect(left_x + 1, 16, 7, 3, 1);
        FillRoundRect(right_x + 1, 16, 7, 3, 1);
        return;
    }

    if (expression_ == kHeart) {
        // Heart eyes gently bob up and down.
        int bob = ((anim_ms_ / 250u) % 2u == 0u) ? 0 : 1;
        DrawHeart(left_x + 4, 15 + bob, 4);
        DrawHeart(right_x + 4, 15 + bob, 4);
        return;
    }

    if (expression_ == kWink) {
        // Left eye stays open; right eye is a happy closed arch with a sparkle.
        DrawOpenEye(left_x, eye_y, eye_h, blink);
        DrawQuad(right_x, 17, right_x + 4, 12, right_x + 8, 17, 2);
        if ((anim_ms_ / 300u) % 2u == 0u) {
            DrawSparkle(28, 7);
        }
        return;
    }

    if (expression_ == kSurprised) {
        FillCircle(left_x + 4, 16, 5);
        FillCircle(right_x + 4, 16, 5);
        FillRoundRect(left_x + 3, 14, 3, 4, 1, 0);
        FillRoundRect(right_x + 3, 14, 3, 4, 1, 0);
        return;
    }

    int eh = eye_h;
    int ey = eye_y;
    if (expression_ == kAngry) {
        eh = 10;
        ey = 12;
    } else if (expression_ == kSad) {
        eh = 12;
        ey = 11;
    }

    DrawOpenEye(left_x, ey, eh, blink);
    DrawOpenEye(right_x, ey, eh, blink);
}

void OledFace::DrawMouth(float mouth_open) {
    if (mouth_open > 0.15f) {
        // Talking: open mouth whose height follows the voice.
        int h = 3 + static_cast<int>(lroundf(mouth_open * 6.0f));
        FillRoundRect(16 - 5, 35 - h / 2, 10, h, h / 2);
        return;
    }

    switch (expression_) {
        case kHappy:
            DrawQuad(9, 33, 16, 41, 23, 33, 2);
            break;
        case kLaughing: {
            int bounce = ((anim_ms_ / 120u) % 2u == 0u) ? 0 : 1;
            FillRoundRect(9, 31 + bounce, 14, 9, 4);
            DrawLine(7, 32 + bounce, 6, 34 + bounce, 1);
            DrawLine(25, 32 + bounce, 26, 34 + bounce, 1);
            break;
        }
        case kWink:
            DrawQuad(9, 35, 16, 40, 23, 32, 2);
            break;
        case kHeart:
            DrawQuad(10, 34, 16, 40, 22, 34, 2);
            break;
        case kCool:
            DrawQuad(10, 35, 17, 39, 23, 32, 2);
            break;
        case kDizzy: {
            for (int x = 10; x <= 22; x++) {
                int y = 36 + static_cast<int>(lroundf(
                    1.5f * sinf((x - 10) * 0.8f + anim_ms_ * 0.004f)));
                SetPixel(x, y, 255);
                SetPixel(x, y + 1, 255);
            }
            break;
        }
        case kSad:
            DrawQuad(10, 40, 16, 31, 22, 40, 2);
            break;
        case kAngry:
            DrawQuad(11, 38, 16, 34, 21, 38, 2);
            break;
        case kSurprised:
            FillCircle(16, 36, 3);
            break;
        case kThinking:
            FillRoundRect(14, 36, 6, 2, 1);
            break;
        case kSleepy:
            FillRoundRect(13, 36, 6, 2, 1);
            break;
        default:
            FillRoundRect(13, 34, 6, 2, 1);
            break;
    }
}

void OledFace::SetPixel(int x, int y, uint8_t value) {
    if (x < 0 || x >= width_ || y < 0 || y >= height_) {
        return;
    }
    buffer_[y * width_ + x] = value;
}

void OledFace::FillRect(int x, int y, int w, int h, uint8_t value) {
    for (int yy = y; yy < y + h; yy++) {
        for (int xx = x; xx < x + w; xx++) {
            SetPixel(xx, yy, value);
        }
    }
}

void OledFace::FillCircle(int cx, int cy, int r, uint8_t value) {
    if (r <= 0) {
        SetPixel(cx, cy, value);
        return;
    }
    for (int dy = -r; dy <= r; dy++) {
        for (int dx = -r; dx <= r; dx++) {
            if (dx * dx + dy * dy <= r * r) {
                SetPixel(cx + dx, cy + dy, value);
            }
        }
    }
}

void OledFace::FillRoundRect(int x, int y, int w, int h, int r, uint8_t value) {
    if (w <= 0 || h <= 0) {
        return;
    }
    if (r <= 0) {
        FillRect(x, y, w, h, value);
        return;
    }
    if (r > w / 2) {
        r = w / 2;
    }
    if (r > h / 2) {
        r = h / 2;
    }

    FillRect(x + r, y, w - 2 * r, h, value);
    FillRect(x, y + r, r, h - 2 * r, value);
    FillRect(x + w - r, y + r, r, h - 2 * r, value);
    FillCircle(x + r, y + r, r, value);
    FillCircle(x + w - r - 1, y + r, r, value);
    FillCircle(x + r, y + h - r - 1, r, value);
    FillCircle(x + w - r - 1, y + h - r - 1, r, value);
}

void OledFace::DrawLine(int x0, int y0, int x1, int y1, int thickness, uint8_t value) {
    int dx = std::abs(x1 - x0);
    int sx = x0 < x1 ? 1 : -1;
    int dy = -std::abs(y1 - y0);
    int sy = y0 < y1 ? 1 : -1;
    int err = dx + dy;

    while (true) {
        if (thickness <= 1) {
            SetPixel(x0, y0, value);
        } else {
            FillCircle(x0, y0, thickness / 2, value);
        }
        if (x0 == x1 && y0 == y1) {
            break;
        }
        int e2 = 2 * err;
        if (e2 >= dy) {
            err += dy;
            x0 += sx;
        }
        if (e2 <= dx) {
            err += dx;
            y0 += sy;
        }
    }
}

void OledFace::DrawQuad(int x0, int y0, int cx, int cy, int x1, int y1,
                        int thickness, uint8_t value) {
    constexpr int kSteps = 32;
    for (int i = 0; i <= kSteps; i++) {
        float t = static_cast<float>(i) / kSteps;
        float mt = 1.0f - t;
        int x = static_cast<int>(lroundf(mt * mt * x0 + 2.0f * mt * t * cx + t * t * x1));
        int y = static_cast<int>(lroundf(mt * mt * y0 + 2.0f * mt * t * cy + t * t * y1));
        if (thickness <= 1) {
            SetPixel(x, y, value);
        } else {
            FillCircle(x, y, thickness / 2, value);
        }
    }
}

void OledFace::DrawHeart(int cx, int cy, int r, uint8_t value) {
    // Two round lobes on top and a narrowing triangle below.
    int lobe = (r + 1) / 2;
    FillCircle(cx - lobe, cy - lobe, lobe, value);
    FillCircle(cx + lobe, cy - lobe, lobe, value);
    for (int i = 0; i <= r; i++) {
        int half = r - i;
        FillRect(cx - half, cy - lobe + i, half * 2 + 1, 1, value);
    }
}

void OledFace::DrawSparkle(int cx, int cy, uint8_t value) {
    SetPixel(cx, cy, value);
    SetPixel(cx - 1, cy, value);
    SetPixel(cx + 1, cy, value);
    SetPixel(cx, cy - 1, value);
    SetPixel(cx, cy + 1, value);
}
