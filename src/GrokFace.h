// GrokFace — procedural avatar face engine for ESP32 and friends.
//
// Inspired by the GrokBot avatar animation anatomy
// (github.com/ArvinYin1/grokbot-animation-anatomy): every frame is computed
// from state + time, no bitmaps, no GIFs. This is an original, clean-room
// implementation written for microcontrollers — it does not contain the
// extracted GrokBot animation data.
//
// Hardware-agnostic: you provide a tiny draw callback (filled circle,
// filled rounded rect, line, clear). Adapters for TFT_eSPI / Adafruit_GFX
// are in the examples, so GC9A01 round, ILI9341, ST7789, SSD1306 and any
// other panel work the same way.
#pragma once
#include <math.h>
#include <stdint.h>
#include <string.h>

namespace grokface {

enum class State : uint8_t {
  Idle,       // calm, blinks, looks around slowly
  Listening,  // eyes wide, slight lean-in bob
  Thinking,   // eyes up, slow side-to-side scan, dots
  Speaking,   // mouth opens/closes with a simple envelope
  Happy,      // chevron eyes ^ ^, big smile bounce
  Sleepy,     // lids low, slow breathing, Zzz
  Surprised,  // eyes big, mouth O, quick pop
  Sad,        // lids angled, mouth arc down
};

struct Canvas {
  // All coordinates are in a virtual 240x240 space, origin centre.
  // Your adapter maps them to the real panel.
  void* ctx = nullptr;
  void (*clear)(void* ctx) = nullptr;
  void (*fillCircle)(void* ctx, int x, int y, int r) = nullptr;
  void (*fillRoundRect)(void* ctx, int x, int y, int w, int h, int r) = nullptr;
  void (*line)(void* ctx, int x0, int y0, int x1, int y1, int thickness) = nullptr;
  void (*arc)(void* ctx, int x, int y, int r, int startDeg, int endDeg, int thickness) = nullptr;
};

struct Spring {
  float x = 0, v = 0, target = 0;
  float stiffness = 90.0f;  // 1/s^2
  float damping = 14.0f;    // 1/s
  void update(float dt) {
    float a = stiffness * (target - x) - damping * v;
    v += a * dt;
    x += v * dt;
  }
  void snap(float value) { x = target = value; v = 0; }
};

class Face {
 public:
  explicit Face(Canvas canvas) : canvas_(canvas) {}

  void setState(State s) {
    if (s == state_) return;
    state_ = s;
    stateStartMs_ = lastMs_;
    // Pop on expressive states, like the spring trio in the original.
    squash_.v += (s == State::Happy || s == State::Surprised) ? 2.2f : 0.8f;
  }
  State state() const { return state_; }

  // Optional: feed microphone level 0..1 while Speaking/Listening.
  void setAudioLevel(float level) { audio_ = level < 0 ? 0 : (level > 1 ? 1 : level); }

  // Call every frame with millis(). 30-60 fps is plenty.
  void update(uint32_t nowMs) {
    float dt = lastMs_ ? (nowMs - lastMs_) / 1000.0f : 0.016f;
    if (dt > 0.05f) dt = 0.05f;
    lastMs_ = nowMs;
    float t = nowMs / 1000.0f;
    float ts = (nowMs - stateStartMs_) / 1000.0f;

    // --- targets per state ---------------------------------------------
    float eyeOpen = 1.0f, eyeScale = 1.0f, lookX = 0, lookY = 0;
    float mouthOpen = 0.08f, smile = 0.35f, bob = 0;
    switch (state_) {
      case State::Idle:
        lookX = sinf(t * 0.35f) * 10.0f;
        lookY = sinf(t * 0.23f + 1.0f) * 5.0f;
        bob = sinf(t * 1.4f) * 2.0f;
        break;
      case State::Listening:
        eyeScale = 1.15f; mouthOpen = 0.15f + audio_ * 0.2f;
        bob = sinf(t * 2.2f) * 2.5f;
        break;
      case State::Thinking:
        lookY = -12.0f; lookX = sinf(t * 0.9f) * 14.0f;
        mouthOpen = 0.05f; smile = 0.1f;
        break;
      case State::Speaking: {
        float env = audio_ > 0.02f ? audio_ : (0.35f + 0.3f * sinf(t * 9.0f));
        mouthOpen = 0.15f + env * 0.75f;
        bob = sinf(t * 3.0f) * 2.0f;
        break;
      }
      case State::Happy:
        eyeOpen = 0.25f; smile = 1.0f; mouthOpen = 0.45f;
        bob = fabsf(sinf(t * 4.5f)) * -6.0f;
        break;
      case State::Sleepy:
        eyeOpen = 0.18f; smile = 0.15f; mouthOpen = 0.12f;
        bob = sinf(t * 0.8f) * 3.0f;
        break;
      case State::Surprised:
        eyeScale = 1.45f; mouthOpen = 0.85f; smile = 0.0f;
        break;
      case State::Sad:
        eyeOpen = 0.55f; lookY = 8.0f; smile = -0.7f; mouthOpen = 0.05f;
        break;
    }

    // --- blinking: 0.26 s, closed at 45% (same feel as the original) ---
    float blink = 1.0f;
    float blinkPeriod = 3.4f;
    float bp = fmodf(t + blinkPhase_, blinkPeriod);
    if (bp < 0.26f && state_ != State::Happy && state_ != State::Sleepy) {
      float p = bp / 0.26f;
      blink = p < 0.45f ? 1.0f - (p / 0.45f) : (p - 0.45f) / 0.55f;
    }

    lookX_.target = lookX; lookY_.target = lookY;
    eyeOpen_.target = eyeOpen * blink;
    eyeScale_.target = eyeScale;
    mouth_.target = mouthOpen;
    smile_.target = smile;
    bob_.target = bob;
    squash_.target = 0;
    lookX_.update(dt); lookY_.update(dt); eyeOpen_.update(dt);
    eyeScale_.update(dt); mouth_.update(dt); smile_.update(dt);
    bob_.update(dt); squash_.update(dt);

    draw(ts);
  }

 private:
  void draw(float ts) {
    if (!canvas_.clear) return;
    canvas_.clear(canvas_.ctx);
    int cx = 0;
    int cy = (int)bob_.x;
    float squash = 1.0f + squash_.x * 0.04f;

    int eyeDX = 52;
    int eyeY = cy - 14 + (int)lookY_.x;
    int eyeR = (int)(27 * eyeScale_.x);
    int eyeH = (int)(eyeR * 2 * (eyeOpen_.x < 0.06f ? 0.06f : eyeOpen_.x) * squash);
    if (eyeH < 3) eyeH = 3;

    for (int side = -1; side <= 1; side += 2) {
      int ex = cx + side * eyeDX + (int)lookX_.x;
      if (state_ == State::Happy) {
        // chevron ^ ^
        canvas_.line(canvas_.ctx, ex - 20, eyeY + 8, ex, eyeY - 12, 7);
        canvas_.line(canvas_.ctx, ex, eyeY - 12, ex + 20, eyeY + 8, 7);
      } else {
        // Organic blob eye, not a perfect circle: slightly taller than
        // wide, left/right subtly different, with a soft bump on top —
        // the hand-drawn irregularity is what makes it feel alive.
        float asym = side < 0 ? 0.94f : 1.03f;
        int ew = (int)(eyeR * 2 * 0.92f * asym);
        int eh = (int)(eyeH * 1.06f);
        int ey = eyeY + (side < 0 ? 3 : -3);  // gentle tilt
        canvas_.fillRoundRect(canvas_.ctx, ex - ew / 2, ey - eh / 2, ew, eh, ew / 2);
        if (eyeOpen_.x > 0.5f)
          canvas_.fillCircle(canvas_.ctx, ex + side * ew / 6, ey - eh / 2 + ew / 6, ew / 3);
      }
    }

    // mouth: wavy cat-like double arc; opens into a blob when speaking
    int mouthY = cy + 52;
    int mouthW = (int)(30 + smile_.x * 14);
    int mouthH = (int)(6 + mouth_.x * 30);
    if (smile_.x < -0.2f) {
      canvas_.arc(canvas_.ctx, cx, mouthY + 30, 28, 205, 335, 7);  // frown
    } else if (mouth_.x < 0.35f) {
      // two small arcs side by side = the wavy mouth
      canvas_.arc(canvas_.ctx, cx - mouthW / 2, mouthY - 6, mouthW / 2 - 3, 15, 165, 7);
      canvas_.arc(canvas_.ctx, cx + mouthW / 2, mouthY - 11, mouthW / 2 + 3, 10, 170, 8);
    } else {
      canvas_.fillRoundRect(canvas_.ctx, cx - mouthW / 2, mouthY - mouthH / 2,
                            mouthW, mouthH, mouthH / 2);
    }

    // thinking dots
    if (state_ == State::Thinking) {
      for (int i = 0; i < 3; i++) {
        float ph = fmodf(ts * 1.6f + i * 0.33f, 1.0f);
        int r = 4 + (int)(5 * sinf(ph * 3.14159f));
        canvas_.fillCircle(canvas_.ctx, cx - 30 + i * 30, cy - 88, r);
      }
    }
    // sleepy Zzz (drawn as three shrinking arcs' worth of dots)
    if (state_ == State::Sleepy) {
      for (int i = 0; i < 3; i++) {
        float ph = fmodf(ts * 0.5f + i * 0.33f, 1.0f);
        canvas_.fillCircle(canvas_.ctx, cx + 62 + i * 16,
                           cy - 60 - (int)(ph * 26), 3 + i * 2);
      }
    }
  }

  Canvas canvas_;
  State state_ = State::Idle;
  uint32_t lastMs_ = 0, stateStartMs_ = 0;
  float audio_ = 0;
  float blinkPhase_ = 1.7f;
  Spring lookX_, lookY_, eyeOpen_, eyeScale_, mouth_, smile_, bob_, squash_;
};

}  // namespace grokface
