// Shared demo: cycles through every state, 3 seconds each.
// Replace with your own state changes (button, mic level, cloud reply...).
#pragma once
#include "GrokFace.h"
inline grokface::State demoState(uint32_t nowMs) {
  using S = grokface::State;
  static const S seq[] = {S::Idle, S::Listening, S::Thinking, S::Speaking,
                          S::Happy, S::Surprised, S::Sad, S::Sleepy};
  return seq[(nowMs / 3000) % 8];
}
