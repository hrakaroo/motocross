#pragma once
#include "Course.h"
namespace red {
// Each 32 m tile has a 12.5 cm grid. Allocate only when a tire reaches it.
// The depth and last contact time drive compaction and the short water wake.
struct Track {
    struct Cell {
        uint8_t cut = 0, last = 0;
        uint16_t tick = 0;
    };
    static constexpr int stride = 256, rows = 256, count = rows * stride, tiles = 74;
    std::array<std::vector<Cell>, tiles> data;
    static int row(float z) { return int(z * 8.f) + rows; }
    static int col(float x, float z) { return int((x - center(z)) * 8 + 128); }
    void press(V p, float wet, float slip, int pass, float time) {
        int x = col(p.x, p.z), z = row(p.z);
        if (x < 3 || x >= stride - 3 || z < 2 || z >= tiles * rows - 2)
            return;
        int tick = int(time * 120.f + .5f);
        for (int j = -1; j <= 1; j++) {
            auto& tile = data[(z + j) / rows];
            if (tile.empty())
                tile.resize(count);
            Cell* start = &tile[((z + j) % rows) * stride + x];
            for (int i = -2; i <= 2; i++) {
                auto& c = start[i];
                float band = i == 0 ? 1.f : abs(i) == 1 ? .45f : .115f;
                float weight = band * (j ? .74f : 1.f);
                int depth = int((54 + 74 * wet + 63 * slip) * weight);
                // Repeated contact with a stationary tire must not dig a hole.
                if (c.last && c.last != pass && uint16_t(tick - c.tick) > 8)
                    depth = std::max(depth, std::min(int(244 * band), c.cut + int(weight * (17 + 31 * wet))));
                c.cut = std::max<int>(depth, c.cut);
                c.tick = tick;
                c.last = pass;
            }
        }
    }
    float depth(float x, float z) const {
        float rowf = z * 8.f + rows - .5f;
        if (rowf < 0 || rowf >= tiles * rows - 1)
            return 0;
        int j = int(rowf);
        if (data[j / rows].empty())
            return 0;
        float column = (x - center(z)) * 8.f + 127.5f;
        if (column < 0 || column >= stride - 1)
            return 0;
        int i = int(column);
        auto cut = [&](int r) {
            const auto& tile = data[r / rows];
            if (tile.empty())
                return 0.f;
            const Cell* cell = &tile[(r % rows) * stride + i];
            return cell[0].cut + (cell[1].cut - cell[0].cut) * (column - i);
        };
        float a = cut(j);
        return (a + (cut(j + 1) - a) * (rowf - j)) * .000052f;
    }
    // Wrap three consecutive tiles around the current bike. Include trail
    // offsets so static vegetation bends in exactly the same tracks.
    struct Window {
        float origin;
        float lane[3 * rows];
        Cell cells[3 * count];
    };
    void window(Window& w, float z) const {
        int base = std::clamp(row(z) / rows - 1, 0, tiles - 3);
        w.origin = base * 32.f - 32.f;
        for (int j = 0; j < 3 * rows; j++)
            w.lane[j] = center(w.origin + j * .125f);
        for (int i = 0; i < 3; i++) {
            const auto& src = data[base + i];
            if (src.empty())
                std::fill_n(w.cells + i * count, count, Cell{});
            else
                std::copy(src.begin(), src.end(), w.cells + i * count);
        }
    }
};
} // namespace red
