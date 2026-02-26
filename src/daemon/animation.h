#pragma once

#include <windows.h>
#include "common/types.h"

namespace kspad {

// Animate a window from its current position to the target rect (slide).
void AnimateSlide(HWND hwnd, const Rect& target, int duration_ms);

// Fade a window in or out.
void AnimateFade(HWND hwnd, bool fade_in, int duration_ms);

// Apply show animation based on style. Window should already be at starting position.
void ApplyShowAnimation(HWND hwnd, const Rect& target, const AnimationSpec& anim);

// Apply hide animation based on style. Returns the offscreen rect for slide animations.
void ApplyHideAnimation(HWND hwnd, const Rect& current_pos, const AnimationSpec& anim);

} // namespace kspad
