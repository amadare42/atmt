// fnv1a.h - the hash that ties a precompiled shader to its source (tools/gen_shaders.py writes it).
#pragma once

#include <cstddef>
#include <cstdint>

namespace atmt {

inline uint32_t Fnv1a(const void* data, size_t size) {
    const auto* p = static_cast<const unsigned char*>(data);
    uint32_t h = 0x811c9dc5u;
    for (size_t i = 0; i < size; ++i) h = (h ^ p[i]) * 0x01000193u;
    return h;
}

}  // namespace atmt
