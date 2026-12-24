#pragma once
#include "Core.h"
namespace red {
struct Vertex {
    V p, n, color;
    float mat, mud = 0;
    simd_float2 branch = {};
};
struct Mesh {
    std::vector<Vertex> vertices;
    std::vector<unsigned> indices;
    unsigned point(V p, V n, V color, float mat = 0) {
        vertices.push_back({p, n, color, mat});
        return vertices.size() - 1;
    }
    void face(unsigned a, unsigned b, unsigned c) { indices.insert(indices.end(), {a, b, c}); }
    void tri(V a, V b, V c, V color, float mat = 0) {
        V normal = cross(b - a, c - a);
        if (dot(normal, normal) < 1e-20f)
            return; // sub-millimetre trim can collapse at course scale
        V n = normalize(normal);
        unsigned i = point(a, n, color, mat);
        point(b, n, color, mat);
        point(c, n, color, mat);
        face(i, i + 1, i + 2);
    }
    void quad(V a, V b, V c, V d, V color, float mat = 0) {
        tri(a, b, c, color, mat);
        tri(a, c, d, color, mat);
    }
    void tube(V a, V b, float ra, float rb, V color, float mat = 0, int sides = 8);
    void box(V center, V halfX, V halfY, V halfZ, V color, float mat = 0);
    void ellipsoid(V center, V axisX, V axisY, V axisZ, V color, float mat = 0, int sides = 12, int rings = 8);
};
} // namespace red
namespace red {
inline void Mesh::tube(V a, V b, float ra, float rb, V color, float mat, int sides) {
    if (length(b - a) < 1e-6f)
        return;
    V axis = normalize(b - a), x = normalize(cross(axis, fabsf(axis.y) < .9f ? up : V{1, 0, 0})),
      y = cross(axis, x);
    unsigned start = vertices.size();
    for (int i = 0; i < sides; i++) {
        float t = 2 * pi * i / sides;
        V r = x * cosf(t) + y * sinf(t);
        V n = normalize(r + axis * ((ra - rb) / length(b - a)));
        point(a + ra * r, n, color, mat);
        point(b + rb * r, n, color, mat);
        unsigned j = start + i * 2, k = start + ((i + 1) % sides) * 2;
        face(j, k, j + 1);
        face(j + 1, k, k + 1);
        if (i > 0 && i < sides - 1) {
            face(start, k, j);
            face(start + 1, j + 1, k + 1);
        }
    }
}
inline void Mesh::box(V c, V x, V y, V z, V color, float mat) {
    for (int i = 0; i < 3; i++) {
        for (float s : {-1.f, 1.f})
            quad(c + s * z - x - y, c + s * z + x - y, c + s * z + x + y, c + s * z - x + y, color, mat);
        V t = x;
        x = y;
        y = z;
        z = t;
    }
}
inline void Mesh::ellipsoid(V c, V x, V y, V z, V color, float mat, int sides, int rings) {
    V nx = x / dot(x, x), ny = y / dot(y, y), nz = z / dot(z, z);
    for (int j = 0; j <= rings; j++) {
        float a = pi * (float(j) / rings - .5f), v = sinf(a);
        unsigned start = vertices.size();
        for (int i = 0; i < sides; i++) {
            float t = 2 * pi * i / sides, u = cosf(a) * cosf(t), w = cosf(a) * sinf(t);
            point(c + x * u + y * v + z * w, normalize(nx * u + ny * v + nz * w), color, mat);
            if (j) {
                unsigned k = start + i, l = start + (i + 1) % sides;
                if (j > 1)
                    face(k - sides, l - sides, k);
                if (j < rings)
                    face(k, l - sides, l);
            }
        }
    }
}
} // namespace red
