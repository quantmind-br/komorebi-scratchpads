#include "animation.h"
#include "common/logging.h"
#include <cmath>

namespace kspad {

static float EaseOutQuad(float t) {
    return t * (2.0f - t);
}

void AnimateSlide(HWND hwnd, const Rect& target, int duration_ms) {
    if (duration_ms <= 0) {
        SetWindowPos(hwnd, nullptr, target.x, target.y, 0, 0,
            SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
        return;
    }

    RECT current;
    GetWindowRect(hwnd, &current);

    int startX = current.left;
    int startY = current.top;
    int deltaX = target.x - startX;
    int deltaY = target.y - startY;

    const int fps = 60;
    const int frame_ms = 1000 / fps;
    const int frames = std::max(1, duration_ms / frame_ms);

    for (int i = 1; i <= frames; i++) {
        float t = static_cast<float>(i) / frames;
        float eased = EaseOutQuad(t);

        int x = startX + static_cast<int>(deltaX * eased);
        int y = startY + static_cast<int>(deltaY * eased);

        SetWindowPos(hwnd, nullptr, x, y, 0, 0,
            SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
        Sleep(frame_ms);
    }

    // Ensure final position is exact
    SetWindowPos(hwnd, nullptr, target.x, target.y, 0, 0,
        SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
}

void AnimateFade(HWND hwnd, bool fade_in, int duration_ms) {
    if (duration_ms <= 0) return;

    // Add WS_EX_LAYERED if not present
    LONG exStyle = GetWindowLongW(hwnd, GWL_EXSTYLE);
    if (!(exStyle & WS_EX_LAYERED)) {
        SetWindowLongW(hwnd, GWL_EXSTYLE, exStyle | WS_EX_LAYERED);
    }

    const int fps = 60;
    const int frame_ms = 1000 / fps;
    const int frames = std::max(1, duration_ms / frame_ms);

    for (int i = 1; i <= frames; i++) {
        float t = static_cast<float>(i) / frames;
        float eased = EaseOutQuad(t);

        BYTE alpha;
        if (fade_in) {
            alpha = static_cast<BYTE>(255 * eased);
        } else {
            alpha = static_cast<BYTE>(255 * (1.0f - eased));
        }

        SetLayeredWindowAttributes(hwnd, 0, alpha, LWA_ALPHA);
        Sleep(frame_ms);
    }

    if (fade_in) {
        // Restore full opacity and remove layered if we added it
        SetLayeredWindowAttributes(hwnd, 0, 255, LWA_ALPHA);
        // Only remove WS_EX_LAYERED if we added it
        if (!(exStyle & WS_EX_LAYERED)) {
            SetWindowLongW(hwnd, GWL_EXSTYLE, exStyle);
        }
    }
}

static Rect GetOffscreenRect(const Rect& pos, AnimationStyle style) {
    Rect offscreen = pos;
    switch (style) {
        case AnimationStyle::SlideDown:
            offscreen.y = pos.y - pos.height;
            break;
        case AnimationStyle::SlideUp:
            offscreen.y = pos.y + pos.height;
            break;
        case AnimationStyle::SlideLeft:
            offscreen.x = pos.x + pos.width;
            break;
        case AnimationStyle::SlideRight:
            offscreen.x = pos.x - pos.width;
            break;
        default:
            break;
    }
    return offscreen;
}

void ApplyShowAnimation(HWND hwnd, const Rect& target, const AnimationSpec& anim) {
    switch (anim.style) {
        case AnimationStyle::SlideDown:
        case AnimationStyle::SlideUp:
        case AnimationStyle::SlideLeft:
        case AnimationStyle::SlideRight: {
            // Start from offscreen position
            Rect offscreen = GetOffscreenRect(target, anim.style);
            SetWindowPos(hwnd, nullptr, offscreen.x, offscreen.y, target.width, target.height,
                SWP_NOZORDER | SWP_NOACTIVATE | SWP_SHOWWINDOW);
            AnimateSlide(hwnd, target, anim.duration_ms);
            break;
        }
        case AnimationStyle::Fade: {
            // Set to transparent first, then show, then fade in
            LONG exStyle = GetWindowLongW(hwnd, GWL_EXSTYLE);
            SetWindowLongW(hwnd, GWL_EXSTYLE, exStyle | WS_EX_LAYERED);
            SetLayeredWindowAttributes(hwnd, 0, 0, LWA_ALPHA);
            SetWindowPos(hwnd, nullptr, target.x, target.y, target.width, target.height,
                SWP_NOZORDER | SWP_NOACTIVATE | SWP_SHOWWINDOW);
            AnimateFade(hwnd, true, anim.duration_ms);
            break;
        }
        case AnimationStyle::None:
            SetWindowPos(hwnd, nullptr, target.x, target.y, target.width, target.height,
                SWP_NOZORDER | SWP_NOACTIVATE | SWP_SHOWWINDOW);
            break;
    }
}

void ApplyHideAnimation(HWND hwnd, const Rect& current_pos, const AnimationSpec& anim) {
    switch (anim.style) {
        case AnimationStyle::SlideDown:
        case AnimationStyle::SlideUp:
        case AnimationStyle::SlideLeft:
        case AnimationStyle::SlideRight: {
            Rect offscreen = GetOffscreenRect(current_pos, anim.style);
            AnimateSlide(hwnd, offscreen, anim.duration_ms);
            break;
        }
        case AnimationStyle::Fade:
            AnimateFade(hwnd, false, anim.duration_ms);
            break;
        case AnimationStyle::None:
            break;
    }
}

} // namespace kspad
