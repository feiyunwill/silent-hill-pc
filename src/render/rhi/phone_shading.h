// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 Vladislav Tislenko (keklick1337)

#pragma once

// Whether the scene is shaded the way a small GPU needs it (RENDER.md 7.14): the shadow filters and the map lights
// shared over 2x2 pixel quads. On for phones and for the integrated GPUs of PCs, where native Vulkan has the quad
// operations; a card shades every pixel on its own. SH_QUAD_SHADING in the environment overrides it, to compare: 0 off,
// 1 on, 2 on with the quads read by derivatives.

#include <cstdlib>

#include "render/rhi/rhi.h"

namespace sh::rhi {

struct PhoneShading {
    bool on = false;
    bool quad_ops = true;  // quad operations where the device has them in the fragment stage
};

inline PhoneShading phoneShading(const Caps& caps) {
    PhoneShading p;
    p.on = caps.integrated && caps.fragmentQuadOps;
#if defined(__ANDROID__)
    p.on = true;
#endif
    if (const char* env = std::getenv("SH_QUAD_SHADING"); env && *env) {
        p.on = env[0] != '0';
        p.quad_ops = env[0] != '2';
    }
    return p;
}

}  // namespace sh::rhi
