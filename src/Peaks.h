#pragma once
#include "Course.h"
#include "Mesh.h"
namespace red {
// Distant ranges rendered in eye-relative coordinates, beyond the forest.
constexpr int sectors = 24;
inline Mesh peaks() {
    Mesh m;
    constexpr int sides = 1536;
    auto relief = [](float x, float z) {
        float r = hypotf(x, z);
        float y = -290 + 330 * smooth(515, 910, r) - 160 * smooth(920, 1350, r) + 395 * smooth(1410, 1980, r) -
                  175 * smooth(2100, 2460, r) + 870 * smooth(2490, 3600, r);
        float sum = 0;
        for (float scale : {680, 327, 165, 80, 38, 18, 9}) {
            float k = 1 - fabsf(2 * noise((x + z * .31f) / scale, (z - x * .31f) / scale) - 1);
            sum += scale * (k - .63f) * .64f;
        }
        float flank = 1 - smooth(920, 2300, r);
        float spur = 158 * (noise(.0027f * x, .0037f * z) - .49f) + 53 * (noise(.013f * x, .013f * z) - .49f);
        return y + sum * (.31f + .69f * smooth(440, 3300, r)) + flank * spur +
               97 * (noise(x * .005, z * .005) - .51f);
    };
    constexpr int rows = 215;
    for (int j = 0; j <= rows; j++) {
        float r = 450 + 10 * j + .041f * j * j;
        for (int i = 0; i < sides; i++) {
            float a = 2 * pi * i / sides, x = r * cosf(a), z = r * sinf(a), h = relief(x, z);
            V n = normalize(V{relief(x - 7, z) - relief(x + 7, z), 14, relief(x, z - 7) - relief(x, z + 7)});
            float snow = smooth(565, 681, h + 148 * n.y + 148 * (noise(x * .04f, z * .04f) - .6f));
            V color = V{.105f, .205f, .172f};
            color += (V{.34f, .335f, .35f} - color) * smooth(75, 350, h + 105 * (1 - n.y));
            color += (V{.99f, .975f, .955f} - color) * snow;
            m.point({x, h, z}, n, color, 9);
        }
    }
    // Store each wedge contiguously so off-camera ranges can be skipped.
    for (int sector = 0; sector < sectors; sector++)
        for (int j = 1; j <= rows; j++)
            for (int i = sector * sides / sectors; i < (sector + 1) * sides / sectors; i++) {
                unsigned k = j * sides + i, l = j * sides + (i + 1) % sides;
                m.face(k - sides, l - sides, l);
                m.face(k - sides, l, k);
            }
    return m;
}
} // namespace red
