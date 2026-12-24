#pragma once
#include "Track.h"
namespace red {
// Two 12 by 64 metre soil beds, 10 cm cells. A contact leaves a compacted
// trough with raised lips. Store depths in millimetres, positive down.
struct Ruts {
    Track track;
    static constexpr int width = 120, rows = 640, cells = 2 * width * rows;
    std::vector<int8_t> bed = std::vector<int8_t>(cells);
    // Rider and pass stamp. Consecutive samples of one wheel should leave
    // the same depth at 6 and at 26 m/s, even if the wheel stops in a pool.
    std::vector<uint8_t> visits = std::vector<uint8_t>(cells);
    static float row(float z) { return (z < 1000 ? z - 520 : z - 1836 + 64) * 10; }
    static float column(float x, float z) { return (x - center(z)) * 10 + 60; }
    float depth(float x, float z) const {
        float u = column(x, z), v = row(z);
        if (u < 0 || u >= width - 1 || v < 0 || v >= 2 * rows - 1 || (z < 1000 ? v >= rows - 1 : v < rows))
            return 0;
        int i = int(v) * width + int(u);
        float a = u - int(u), b = v - int(v);
        return .001f * ((1 - b) * ((1 - a) * bed[i] + a * bed[i + 1]) +
                        b * ((1 - a) * bed[i + width] + a * bed[i + width + 1]));
    }
    void press(V p, float wet, float power, int pass = 1) {
        if (wet <= .06f)
            return;
        float u = column(p.x, p.z), v = row(p.z);
        if (u < 3 || u >= width - 3 || v < 3 || v >= 2 * rows - 3 ||
            (p.z < 1000 ? v >= rows - 3 : v < rows + 3))
            return;
        for (int i = int(v) - 2; i <= int(v) + 2; i++)
            for (int j = int(u) - 2; j <= int(u) + 2; j++) {
                auto& cell = bed[i * width + j];
                float dx = u - j, dz = (v - i) * .71f;
                float dist = sqrtf(dx * dx + dz * dz);
                int cut = lroundf(power * wet * smooth(1.62f, .28f, dist));
                if (cut > 0) {
                    auto& previous = visits[i * width + j];
                    int packed = previous && previous != pass ? std::min(46, cell + cut / 3) : cell;
                    cell = std::max(cut, packed);
                    previous = pass;
                } else if (cell <= 0 && dist < 2.55f)
                    cell = std::min<int>(cell, -int(6 * wet * smooth(2.55f, 1.55f, dist)));
            }
    }
    void record(const Bike& b) {
        if (b.crashed)
            return;
        if (b.contacts & 1)
            track.press(b.frontPatch, std::max(b.wetness() * .55f, b.frontMud), b.brake * .28f, b.pass, b.time);
        if (b.contacts & 2)
            track.press(b.rearPatch, std::max(b.wetness() * .55f, b.rearMud), sat(b.driveSlip + b.brakeSlide),
                        b.pass, b.time);
        if (b.contacts & 1)
            press(b.frontPatch, b.frontMud, 11, b.pass);
        if (b.contacts & 2)
            press(b.rearPatch, b.rearMud, 20 + 9 * b.driveSlip, b.pass);
    }
};
} // namespace red
