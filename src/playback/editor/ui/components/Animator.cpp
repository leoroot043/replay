#include "Animator.h"

#include <algorithm>
#include <cmath>
#include <iterator>

namespace playback::editor::ui {

ImU32 lerpColor(ImU32 from, ImU32 to, float amount) {
    amount             = std::clamp(amount, 0.0f, 1.0f);
    auto const channel = [from, to, amount](int shift) {
        auto const start = static_cast<float>((from >> shift) & 0xffu);
        auto const end   = static_cast<float>((to >> shift) & 0xffu);
        return static_cast<int>(std::lround(start + (end - start) * amount));
    };
    return IM_COL32(channel(0), channel(8), channel(16), channel(24));
}

float advanceAnimation(float current, float target, float deltaTime) {
    float const dt = std::clamp(deltaTime, 0.0f, 0.1f);
    if (dt <= 0.0f || kAnimationDuration <= 0.0f) return target;
    float const alpha = 1.0f - std::exp(-dt * (3.6f / kAnimationDuration));
    current          += (target - current) * alpha;
    current           = std::clamp(current, 0.0f, 1.0f);
    return std::abs(target - current) < 0.001f ? target : current;
}

float Animator::animate(uint64_t key, float target, bool snapOnCreate) {
    auto [it, created] = mValues.try_emplace(key);
    auto& entry        = it->second;
    if (created && snapOnCreate) entry.value = target;
    if (entry.frame != mFrame) {
        entry.frame = mFrame;
        entry.value = advanceAnimation(entry.value, target, ImGui::GetIO().DeltaTime);
    }
    return entry.value;
}

void Animator::beginFrame() {
    ++mFrame;
    for (auto entry = mValues.begin(); entry != mValues.end();) {
        entry = entry->second.frame + 1 < mFrame ? mValues.erase(entry) : std::next(entry);
    }
}

void Animator::clear() {
    mValues.clear();
    mFrame = 1;
}

} // namespace playback::editor::ui
