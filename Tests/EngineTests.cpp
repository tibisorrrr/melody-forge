#include "Engine.h"
#include <iostream>
#include <cstdlib>
static void check(bool ok, const char* message) {
    if (!ok) { std::cerr << message << '\n'; std::exit(1); }
}
int main() {
    for (int scale = 0; scale < 6; ++scale) for (int root = 0; root < 12; ++root)
    for (int bars : {1,2,4,8}) for (int octave : {1,4,7}) {
        mf::Settings s; s.scale = scale; s.root = root; s.bars = bars;
        s.octave = octave; s.swing = 75;
        auto p = mf::generate(s), q = mf::generate(s);
        check(p.count > 0 && p.count <= 512 && p.count == q.count, "count");
        double previous = -1;
        for (int i = 0; i < p.count; ++i) {
            auto n = p.notes[i], m = q.notes[i];
            check(n.pitch == m.pitch && n.start == m.start && n.velocity == m.velocity, "determinism");
            check(n.pitch >= 0 && n.pitch <= 127 && n.velocity > 0 && n.velocity <= 127, "MIDI range");
            check(n.start > previous && n.length > 0 && n.start + n.length <= p.beats + 1e-8, "timing");
            int pc = (n.pitch - root + 120) % 12; bool member = false;
            for (int j = 0; j < mf::scaleSizes[scale]; ++j) member |= pc == mf::scales[scale][j];
            check(member, "scale membership"); previous = n.start;
        }
    }
    std::cout << "All engine tests passed\n";
}
