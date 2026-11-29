#pragma once
#include "native-actor-light.h"

namespace hp1native {

struct NativeActorLightBootWrite {
    std::uint32_t pc = 0, address = 0, value = 0;
    unsigned width = 0;
};

struct NativeActorLightBootPlan {
    NativeActorLightTable lights{};
    std::uint32_t count_7ba40 = 0;
    std::array<NativeActorLightBootWrite, 21> writes{};
};

struct NativeActorLightBootSnapshot {
    bool initialized = false;
    std::uint64_t process = 0, generation = 0, sequence = 0;
    std::uint32_t count_7ba40 = 0;
};

// Entire 1E070..1E0B0. This entry does not consume the previous undo count,
// position, radius, mode or per-light count. Preserve every unwritten field.
inline NativeActorLightBootPlan plan_native_actor_light_boot(
    const NativeActorLightTable& before) noexcept {
    NativeActorLightBootPlan plan;
    plan.lights = before;
    plan.writes[0] = {0x1e074, 0x7ba40, 0, 4};
    unsigned next = 1;
    for (unsigned i = 0; i < plan.lights.size(); ++i) {
        auto& light = plan.lights[i];
        const auto base = 0x7c6f4u + 36u * i;
        light.active = 0;
        light.owner = 0;
        light.coefficient = {1, 1, 1};
        plan.writes[next++] = {0x1e088, base + 0x1c, 0, 1};
        plan.writes[next++] = {0x1e08c, base + 0x18, 0, 4};
        for (unsigned channel = 0; channel < 3; ++channel)
            plan.writes[next++] = {0x1e090 + 4 * channel, base + 0x14 + channel, 1, 1};
    }
    return plan;
}

} // namespace hp1native
