#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <random>

namespace mf {
struct Settings {
    int root = 0, scale = 0, bars = 4, octave = 4, density = 60;
    int variation = 55, swing = 0, seed = 42, style = 0;
};
struct Note { int pitch = 60, velocity = 100; double start = 0, length = 0.25; };
struct Pattern {
    std::array<Note, 512> notes{};
    int count = 0;
    double beats = 16;
};
inline constexpr int scales[6][8] = {
    {0,2,4,5,7,9,11,12}, {0,2,3,5,7,8,10,12}, {0,2,4,7,9,12,12,12},
    {0,3,5,7,10,12,12,12}, {0,2,3,5,7,9,10,12}, {0,2,3,5,7,8,11,12}};
inline constexpr int scaleSizes[6] = {7,7,5,5,7,7};
inline Pattern generate(Settings s) {
    Pattern p;
    s.root = std::clamp(s.root, 0, 11); s.scale = std::clamp(s.scale, 0, 5);
    s.bars = std::clamp(s.bars, 1, 8); s.octave = std::clamp(s.octave, 1, 7);
    s.density = std::clamp(s.density, 0, 100); s.variation = std::clamp(s.variation, 0, 100);
    s.swing = std::clamp(s.swing, 0, 75); s.style = std::clamp(s.style, 0, 2);
    p.beats = s.bars * 4.0;
    std::mt19937 rng(static_cast<uint32_t>(s.seed));
    auto chance = [&] { return std::uniform_real_distribution<double>(0, 100)(rng); };
    auto integer = [&](int a, int b) { return std::uniform_int_distribution<int>(a,b)(rng); };
    int degree = 0, motif[8]{};
    for (int step = 0; step < s.bars * 8; ++step) {
        int pos = step % 8;
        if (pos == 0) degree = (step == 0 ? 0 : integer(0, 2));
        else if (step < 8 || chance() < s.variation) {
            int delta = integer(-2, 2);
            if (s.style == 1 && chance() < 40) delta *= 2;
            if (s.style == 2 && chance() < 50) delta = (delta > 0 ? 1 : -1);
            degree = std::clamp(degree + delta, -2, scaleSizes[s.scale] + 2);
        } else degree = motif[pos];
        if (step < 8) motif[pos] = degree;
        if (pos != 0 && chance() >= s.density) continue;
        int size = scaleSizes[s.scale];
        int octave = static_cast<int>(std::floor(static_cast<double>(degree) / size));
        int index = degree - octave * size;
        int pitch = 12 * (s.octave + 1 + octave) + s.root + scales[s.scale][index];
        while (pitch > 127) pitch -= 12;
        while (pitch < 0) pitch += 12;
        double start = step * 0.5 + ((step % 2) ? 0.25 * s.swing / 100.0 : 0.0);
        double length = (s.style == 2 ? 0.43 : 0.34) * integer(75, 110) / 100.0;
        // Keep adjacent notes separate even at high swing settings.
        double nextStart = (step + 1) * 0.5 + (((step + 1) % 2) ? 0.25 * s.swing / 100.0 : 0.0);
        length = std::min(length, nextStart - start - 0.001);
        length = std::min(length, p.beats - start);
        if (p.count < 512) p.notes[p.count++] = {std::clamp(pitch, 0, 127),
            std::clamp((pos % 2 == 0 ? 100 : 87) + integer(-9, 9), 1, 127), start, length};
    }
    return p;
}
}
