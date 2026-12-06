#ifndef OLED_FACE_H
#define OLED_FACE_H

#include <lvgl.h>

#include <atomic>
#include <cstdint>
#include <memory>

#include "device_state.h"

/**
 * Small animated face for the 128x64 SSD1306 OLED.
 *
 * The face is drawn into a 32x48 alpha buffer and shown through an LVGL
 * canvas.  It reacts to Display::SetEmotion() and to the device state
 * (idle / listening / speaking).
 */
class OledFace {
public:
    OledFace(int width, int height);
    ~OledFace();

    lv_obj_t* Create(lv_obj_t* parent);
    void SetEmotion(const char* emotion);
    void SetDeviceState(DeviceState state);
    void Tick(uint32_t now_ms);

private:
    enum Expression : uint8_t {
        kNeutral = 0,
        kHappy,
        kLaughing,
        kWink,
        kHeart,
        kCool,
        kDizzy,
        kSad,
        kAngry,
        kSurprised,
        kThinking,
        kSleepy,
    };

    struct StateSignals {
        std::atomic<bool> speaking{false};
        std::atomic<bool> listening{false};
        std::atomic<bool> state_changed{false};
    };

    static Expression EmotionToExpression(const char* emotion);
    static void TimerCallback(lv_timer_t* timer);

    void Render(float blink, float mouth_open);
    void DrawEyes(float blink);
    void DrawOpenEye(int x, int y, int h, float blink);
    void DrawEyebrows();
    void DrawMouth(float mouth_open);

    void SetPixel(int x, int y, uint8_t value);
    void FillRect(int x, int y, int w, int h, uint8_t value = 255);
    void FillCircle(int cx, int cy, int r, uint8_t value = 255);
    void FillRoundRect(int x, int y, int w, int h, int r, uint8_t value = 255);
    void DrawLine(int x0, int y0, int x1, int y1, int thickness = 1, uint8_t value = 255);
    void DrawQuad(int x0, int y0, int cx, int cy, int x1, int y1, int thickness = 1, uint8_t value = 255);
    void DrawHeart(int cx, int cy, int r, uint8_t value = 255);
    void DrawSparkle(int cx, int cy, uint8_t value = 255);

    int width_ = 32;
    int height_ = 48;

    // 32 x 48 alpha mask (0 = transparent, 255 = ink)
    alignas(4) uint8_t buffer_[32 * 48] = {};

    lv_obj_t* canvas_ = nullptr;
    lv_timer_t* timer_ = nullptr;

    Expression expression_ = kNeutral;
    uint32_t state_callback_id_ = 0;
    uint32_t last_signature_ = 0xFFFFFFFFu;

    bool blinking_ = false;
    uint32_t blink_start_ms_ = 0;
    uint32_t next_blink_ms_ = 0;

    float pupil_x_ = 0.0f;
    float pupil_y_ = 0.0f;
    float target_pupil_x_ = 0.0f;
    float target_pupil_y_ = 0.0f;
    uint32_t next_gaze_ms_ = 0;
    uint32_t anim_ms_ = 0;

    // Shared with the state-change callback so an in-flight callback can never
    // dereference a destroyed OledFace.
    std::shared_ptr<StateSignals> state_signals_ = std::make_shared<StateSignals>();
};

#endif  // OLED_FACE_H
