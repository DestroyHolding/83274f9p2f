// 3B modeller (Gulyabani ve açık mezar): ağlar açılışta kodla üretilir, raycaster ile aynı izdüşümle çizilir.
#pragma once
#include "game.h"

// Mezar çukurunun ölçüleri (gölgelendiricideki değerlerle aynı olmalı).
static const float GRAVE_X = 10.5f, GRAVE_Y = 11.5f, HOLE_A = .24f, HOLE_B = .33f;
static float holeWobble(float t) { return 1 + .07f * sinf(3 * t + 1) + .045f * sinf(7 * t); }

enum Mat3 { MT_MATTE, MT_ROBE, MT_EYE, MT_HAIR, MT_SOIL, MT_STONE, MT_WET, MT_SLEEVE, MT_WOOD, MT_CLOTH, MT_PLANK, MT_METAL, MT_EMIT };
typedef Vector3 V3;
static V3 v3(float x, float y, float z) { return { x, y, z }; }

// ── İşaretli uzaklık yardımcıları ───────────────────────────────────────────
static float sdSphere(V3 p, V3 c, float r) { return Vector3Distance(p, c) - r; }
static float sdEll(V3 p, V3 c, V3 r) {
    V3 q = p - c; float k0 = Vector3Length({ q.x / r.x, q.y / r.y, q.z / r.z }), k1 = Vector3Length({ q.x / (r.x * r.x), q.y / (r.y * r.y), q.z / (r.z * r.z) });
    return k1 > 1e-6f ? k0 * (k0 - 1) / k1 : -std::min({ r.x, r.y, r.z });
}
static float sdCap(V3 p, V3 a, V3 b, float ra, float rb) { // uçları farklı kalınlıkta kapsül
    V3 pa = p - a, ba = b - a; float h = Clamp(Vector3DotProduct(pa, ba) / Vector3DotProduct(ba, ba), 0, 1);
    return Vector3Length(pa - ba * h) - Lerp(ra, rb, h);
}
static float smin(float a, float b, float k) { float h = Clamp(.5f + .5f * (b - a) / k, 0, 1); return Lerp(b, a, h) - k * h * (1 - h); }
static float vnoise(V3 p) {
    auto h = [](int x, int y, int z) { unsigned n = (unsigned)x * 73856093u ^ (unsigned)y * 19349663u ^ (unsigned)z * 83492791u; n = (n ^ (n >> 13)) * 1274126177u; return (n & 1023) / 1023.0f; };
    int x = (int)floorf(p.x), y = (int)floorf(p.y), z = (int)floorf(p.z); float fx = p.x - x, fy = p.y - y, fz = p.z - z;
    fx = fx * fx * (3 - 2 * fx); fy = fy * fy * (3 - 2 * fy); fz = fz * fz * (3 - 2 * fz);
    return Lerp(Lerp(Lerp(h(x, y, z), h(x + 1, y, z), fx), Lerp(h(x, y + 1, z), h(x + 1, y + 1, z), fx), fy),
                Lerp(Lerp(h(x, y, z + 1), h(x + 1, y, z + 1), fx), Lerp(h(x, y + 1, z + 1), h(x + 1, y + 1, z + 1), fx), fy), fz);
}
static Color mixc(Color a, Color b, float k) { k = Clamp(k, 0, 1); return { (unsigned char)Lerp(a.r, b.r, k), (unsigned char)Lerp(a.g, b.g, k), (unsigned char)Lerp(a.b, b.b, k), 255 }; }

// ── Ağ üretici ──────────────────────────────────────────────────────────────
struct MeshBuilder {
    vector<float> v, n; vector<unsigned char> c;
    void vert(V3 p, V3 nm, Color col, int mat) {
        v.insert(v.end(), { p.x, p.y, p.z }); n.insert(n.end(), { nm.x, nm.y, nm.z });
        c.insert(c.end(), { col.r, col.g, col.b, (unsigned char)(mat * 20) });
    }
    // Uzaklık alanından yüzey (surface nets).
    template <class F, class C> void sdf(V3 lo, V3 hi, float cell, F f, C color) {
        int nx = (int)((hi.x - lo.x) / cell) + 2, ny = (int)((hi.y - lo.y) / cell) + 2, nz = (int)((hi.z - lo.z) / cell) + 2;
        vector<float> g((size_t)nx * ny * nz); vector<int> idx((size_t)nx * ny * nz, -1); vector<V3> pts, nms;
        auto at = [&](int i, int j, int k) { return ((size_t)k * ny + j) * nx + i; };
        auto pos = [&](int i, int j, int k) { return v3(lo.x + i * cell, lo.y + j * cell, lo.z + k * cell); };
        for (int k = 0; k < nz; k++) for (int j = 0; j < ny; j++) for (int i = 0; i < nx; i++) g[at(i, j, k)] = f(pos(i, j, k));
        for (int k = 0; k < nz - 1; k++) for (int j = 0; j < ny - 1; j++) for (int i = 0; i < nx - 1; i++) {
            float d[8]; int inside = 0;
            for (int q = 0; q < 8; q++) { d[q] = g[at(i + (q & 1), j + ((q >> 1) & 1), k + ((q >> 2) & 1))]; inside += d[q] < 0; }
            if (!inside || inside == 8) continue;
            V3 s{ 0, 0, 0 }; int cnt = 0;
            for (int a = 0; a < 8; a++) for (int bit = 1; bit <= 4; bit <<= 1) {
                int b = a | bit; if (b == a || (d[a] < 0) == (d[b] < 0)) continue;
                float t = d[a] / (d[a] - d[b]);
                V3 pa = pos(i + (a & 1), j + ((a >> 1) & 1), k + ((a >> 2) & 1)), pb = pos(i + (b & 1), j + ((b >> 1) & 1), k + ((b >> 2) & 1));
                s = s + Vector3Lerp(pa, pb, t); cnt++;
            }
            V3 p = s * (1.0f / cnt); float e = cell * .5f;
            V3 nm = Vector3Normalize({ f(p + v3(e, 0, 0)) - f(p - v3(e, 0, 0)), f(p + v3(0, e, 0)) - f(p - v3(0, e, 0)), f(p + v3(0, 0, e)) - f(p - v3(0, 0, e)) });
            idx[at(i, j, k)] = (int)pts.size(); pts.push_back(p); nms.push_back(nm);
        }
        auto tri = [&](int a, int b, int d) {
            if (a < 0 || b < 0 || d < 0) return;
            V3 mid = (pts[a] + pts[b] + pts[d]) * (1.f / 3); int mat = color(mid).second;
            for (int q : { a, b, d }) vert(pts[q], nms[q], color(pts[q]).first, mat);
        };
        for (int k = 0; k < nz - 1; k++) for (int j = 0; j < ny - 1; j++) for (int i = 0; i < nx - 1; i++) {
            bool in = g[at(i, j, k)] < 0;
            for (int ax = 0; ax < 3; ax++) {
                int i2 = i + (ax == 0), j2 = j + (ax == 1), k2 = k + (ax == 2);
                if (in == (g[at(i2, j2, k2)] < 0)) continue;
                int u[3] = { ax == 0 ? 0 : 1, ax == 0 ? 1 : 0, 0 }, w[3] = { 0, ax == 2 ? 1 : 0, ax == 2 ? 0 : 1 };
                if (i - u[0] - w[0] < 0 || j - u[1] - w[1] < 0 || k - u[2] - w[2] < 0) continue;
                int a = idx[at(i, j, k)], b = idx[at(i - u[0], j - u[1], k - u[2])], cc = idx[at(i - u[0] - w[0], j - u[1] - w[1], k - u[2] - w[2])], d = idx[at(i - w[0], j - w[1], k - w[2])];
                tri(a, b, cc); tri(a, cc, d);
            }
        }
    }
    // İkinci dereceden eğri boyunca incelen boru (saç, sakal, parmak, diş, baston).
    void tube(V3 p0, V3 p1, V3 p2, float r0, float r1, Color col, int mat, int seg = 6, int sides = 3) {
        vector<V3> ring, rn; vector<V3> prev, prevN;
        for (int s = 0; s <= seg; s++) {
            float t = (float)s / seg, u = 1 - t;
            V3 p = p0 * (u * u) + p1 * (2 * u * t) + p2 * (t * t);
            V3 dir = Vector3Normalize((p1 - p0) * (2 * u) + (p2 - p1) * (2 * t));
            V3 a = Vector3Normalize(Vector3CrossProduct(dir, fabsf(dir.z) < .9f ? v3(0, 0, 1) : v3(1, 0, 0))), b = Vector3CrossProduct(dir, a);
            ring.clear(); rn.clear();
            for (int k = 0; k < sides; k++) { float an = 2 * PI * k / sides; V3 o = a * cosf(an) + b * sinf(an); rn.push_back(o); ring.push_back(p + o * Lerp(r0, r1, t)); }
            if (s) for (int k = 0; k < sides; k++) {
                int m = (k + 1) % sides;
                vert(prev[k], prevN[k], col, mat); vert(ring[k], rn[k], col, mat); vert(ring[m], rn[m], col, mat);
                vert(prev[k], prevN[k], col, mat); vert(ring[m], rn[m], col, mat); vert(prev[m], prevN[m], col, mat);
            }
            prev = ring; prevN = rn;
        }
    }
    void sphere(V3 c0, float r, Color col, int mat, int rings = 12, int sl = 18) {
        auto p = [&](int i, int j) { float a = PI * i / rings, b = 2 * PI * j / sl; return v3(sinf(a) * cosf(b), cosf(a), sinf(a) * sinf(b)); };
        for (int i = 0; i < rings; i++) for (int j = 0; j < sl; j++) {
            V3 q[4] = { p(i, j), p(i + 1, j), p(i + 1, j + 1), p(i, j + 1) };
            for (int k : { 0, 1, 2, 0, 2, 3 }) vert(c0 + q[k] * r, q[k], col, mat);
        }
    }
    void quad(V3 a, V3 b, V3 cc, V3 d, Color ca, Color cb, Color ccol, Color cd, int mat) {
        V3 nm = Vector3Normalize(Vector3CrossProduct(b - a, d - a));
        vert(a, nm, ca, mat); vert(b, nm, cb, mat); vert(cc, nm, ccol, mat); vert(a, nm, ca, mat); vert(cc, nm, ccol, mat); vert(d, nm, cd, mat);
    }
    void box(V3 c0, V3 ax, V3 ay, V3 az, Color col, int mat) { // yarı eksen vektörleri
        auto p = [&](int i) { return c0 + ax * (i & 1 ? 1.f : -1.f) + ay * (i & 2 ? 1.f : -1.f) + az * (i & 4 ? 1.f : -1.f); };
        const int F[6][4] = { {0,1,3,2},{4,6,7,5},{0,4,5,1},{2,3,7,6},{0,2,6,4},{1,5,7,3} };
        for (auto& f : F) { // normaller her zaman dışarı bakar
            V3 a = p(f[0]), b = p(f[1]), cc = p(f[2]), d = p(f[3]);
            if (Vector3DotProduct(Vector3CrossProduct(b - a, d - a), (a + cc) * .5f - c0) < 0) std::swap(b, d);
            quad(a, b, cc, d, col, col, col, col, mat);
        }
    }
    Mesh upload() {
        Mesh m{}; m.vertexCount = (int)(v.size() / 3); m.triangleCount = m.vertexCount / 3;
        m.vertices = (float*)MemAlloc((unsigned)(v.size() * sizeof(float))); memcpy(m.vertices, v.data(), v.size() * sizeof(float));
        m.normals = (float*)MemAlloc((unsigned)(n.size() * sizeof(float))); memcpy(m.normals, n.data(), n.size() * sizeof(float));
        m.colors = (unsigned char*)MemAlloc((unsigned)c.size()); memcpy(m.colors, c.data(), c.size());
        UploadMesh(&m, false); return m;
    }
};

typedef std::pair<Color, int> Paint;

// Karakter uzayı: x sağ, y yukarı, z ileri; boy yaklaşık 0.93 (duvar 1.0).
enum GulaPart { P_BODY, P_HEAD, P_JAW, P_EYES, P_HAIR, P_BEARD, P_TAIL, P_ARM_L, P_ARM_R, P_REACH_L, P_REACH_R, P_STAFF, P_FOOT_L, P_FOOT_R, P_COUNT };
static const V3 HEAD_C = { 0, .735f, .035f };

static void buildGulyabani(MeshBuilder (&m)[P_COUNT]) {
    const Color skin{ 148, 112, 88, 255 }, dark{ 62, 34, 30, 255 }, lip{ 152, 24, 18, 255 }, gum{ 28, 3, 3, 255 }, tooth{ 214, 192, 134, 255 }, nail{ 34, 22, 14, 255 };
    const V3 H = HEAD_C;
    int seed = 1234;
    auto rnd = [&seed](float a, float b) { seed = (int)((unsigned)seed * 1103515245u + 12345u); return a + (b - a) * (((seed >> 16) & 32767) / 32767.f); };
    auto grey = [&](float lo, float hi) { float g = rnd(lo, hi); return Color{ (unsigned char)g, (unsigned char)g, (unsigned char)(g * .96f), 255 }; };

    // Cübbe
    auto robe = [](V3 p) {
        V3 q = v3(p.x, p.y, p.z / .72f);
        float d = sdCap(q, v3(0, .07f, 0), v3(0, .52f, 0), .136f, .088f);
        d = smin(d, sdCap(q, v3(-.072f, .615f, -.005f), v3(.072f, .615f, -.005f), .052f, .052f), .06f);
        d = smin(d, sdSphere(p, v3(0, .61f, -.035f), .07f), .04f); // kambur
        d = smin(d, sdCap(p, v3(0, .62f, .0f), v3(0, .69f, .012f), .045f, .032f), .02f);
        float low = Clamp((.55f - p.y) / .5f, 0, 1), a = atan2f(p.x, p.z);
        d += (sinf(a * 13 + sinf(p.y * 9) * 1.5f) * .0055f + sinf(a * 7 - p.y * 23) * .002f) * low;
        float hem = .048f + .014f * sinf(a * 17) * sinf(a * 5 + 1); // yırtık etek
        return std::max(d, hem - p.y);
    };
    m[P_BODY].sdf(v3(-.19f, .02f, -.15f), v3(.19f, .73f, .15f), .0055f, robe, [](V3 p) {
        Color c{ 255, 255, 255, 255 }; int mat = MT_ROBE;
        if (p.z > 0 && fabsf(p.x - .012f * sinf(p.y * 20)) < .006f && p.y > .1f) { c = { 12, 8, 10, 255 }; mat = MT_MATTE; }
        return Paint(c, mat);
    });

    // Kafa
    auto mouthD = [H](V3 p) { return sdEll(p, H + v3(0, -.041f, .052f), v3(.031f, .019f, .028f)); };
    auto head = [=](V3 p) {
        float d = sdEll(p, H, v3(.056f, .070f, .056f));
        d = smin(d, sdCap(p, H + v3(-.037f, .026f, .043f), H + v3(0, .019f, .054f), .011f, .009f), .012f);
        d = smin(d, sdCap(p, H + v3(.037f, .026f, .043f), H + v3(0, .019f, .054f), .011f, .009f), .012f);
        d = smin(d, sdSphere(p, H + v3(-.037f, -.016f, .035f), .018f), .014f);
        d = smin(d, sdSphere(p, H + v3(.037f, -.016f, .035f), .018f), .014f);
        for (float s : { -1.f, 1.f }) d = std::max(d, -sdSphere(p, H + v3(s * .0245f, .002f, .062f), .0215f)); // göz çukurları
        d = smin(d, sdCap(p, H + v3(0, .008f, .054f), H + v3(.002f, -.018f, .077f), .006f, .0115f), .008f);     // kanca burun
        d = std::max(d, -mouthD(p));
        d += sinf(p.y * 620 + sinf(p.x * 140) * 2) * .00065f * Clamp((p.y - H.y - .02f) * 60, 0, 1); // alın kırışıkları
        d += (vnoise(p * 190) - .5f) * .0022f;
        return d;
    };
    auto headPaint = [=](V3 p) {
        float n = vnoise(p * 95); Color c = mixc(skin, { 96, 78, 70, 255 }, n * .9f);
        float eye = std::min(Vector3Distance(p, H + v3(-.0245f, .002f, .052f)), Vector3Distance(p, H + v3(.0245f, .002f, .052f)));
        c = mixc(c, dark, (.034f - eye) * 85);
        int mat = MT_MATTE; float md = mouthD(p);
        if (md < .0035f) { c = gum; mat = MT_WET; }
        else if (md < .0105f && p.z > H.z + .035f) { c = lip; mat = MT_WET; }
        return Paint(c, mat);
    };
    m[P_HEAD].sdf(H + v3(-.07f, -.052f, -.07f), H + v3(.07f, .08f, .095f), .0032f, [=](V3 p) { return std::max(head(p), (H.y - .046f) - p.y); }, headPaint);
    m[P_HEAD].sphere(H + v3(0, -.05f, .012f), .027f, { 12, 0, 0, 255 }, MT_MATTE); // ağız içi
    for (int i = 0; i < 9; i++) { // üst dişler: eğri büğrü, sivri
        float x = -.023f + i * .00575f, len = (i == 2 || i == 6) ? .019f : rnd(.006f, .012f), z = H.z + .0575f - x * x * 12;
        if (i == 4) len = .005f;
        m[P_HEAD].tube(v3(x, H.y - .0255f, z), v3(x, H.y - .03f, z + .002f), v3(x + rnd(-.002f, .002f), H.y - .0255f - len, z + .001f), .0031f, .0003f, mixc(tooth, { 120, 90, 40, 255 }, rnd(0, .8f)), MT_WET, 3, 4);
    }
    // Alt çene
    m[P_JAW].sdf(H + v3(-.05f, -.095f, -.01f), H + v3(.05f, -.03f, .085f), .0028f,
        [=](V3 p) {
            float d = sdEll(p, H + v3(0, -.063f, .036f), v3(.036f, .018f, .031f));
            d = smin(d, sdSphere(p, H + v3(0, -.072f, .048f), .014f), .01f);
            d = std::max(d, -sdEll(p, H + v3(0, -.041f, .052f), v3(.030f, .017f, .028f)));
            return std::max(d, p.y - (H.y - .0455f));
        },
        [=](V3 p) {
            bool l = p.y > H.y - .062f && p.z > H.z + .035f;
            return Paint(l ? lip : mixc(skin, dark, .35f), l ? MT_WET : MT_MATTE);
        });
    for (int i = 0; i < 7; i++) {
        float x = -.018f + i * .006f, len = (i == 1 || i == 5) ? .016f : rnd(.005f, .01f), z = H.z + .0545f - x * x * 12;
        m[P_JAW].tube(v3(x, H.y - .056f, z), v3(x, H.y - .05f, z + .002f), v3(x + rnd(-.002f, .002f), H.y - .056f + len, z + .001f), .0028f, .0003f, mixc(tooth, { 105, 78, 34, 255 }, rnd(.1f, 1)), MT_WET, 3, 4);
    }
    // Pörtlek gözler
    for (float s : { -1.f, 1.f }) {
        V3 c = H + v3(s * .0245f, .002f, .0445f);
        m[P_EYES].sphere(c, .0175f, { 240, 226, 168, 255 }, MT_EYE, 16, 24);
        m[P_EYES].sphere(c + v3(-s * .001f, -.001f, .0166f), .0038f, { 4, 0, 0, 255 }, MT_MATTE, 8, 10);
        for (int i = 0; i < 9; i++) { // kan damarları
            float a = rnd(0, 6.28f); auto on = [&](float r) { float x = cosf(a) * r, y = sinf(a) * r; return c + v3(x, y, sqrtf(std::max(0.f, .0179f * .0179f - x * x - y * y))); };
            m[P_EYES].tube(on(.016f), on(.0125f), on(rnd(.007f, .011f)), .0006f, .0001f, { 150, 20, 10, 255 }, MT_EYE, 4, 3);
        }
        for (int i = 0; i < 34; i++) { // gür kaşlar
            float t = rnd(0, 1); V3 root = H + v3(s * (.008f + t * .036f), .027f + rnd(-.003f, .004f), .057f - t * t * .016f);
            m[P_HEAD].tube(root, root + v3(s * .014f, .009f, .008f), root + v3(s * rnd(.02f, .036f), rnd(-.012f, .012f), rnd(-.004f, .008f)), .0014f, .0001f, grey(130, 215), MT_HAIR, 4);
        }
    }
    // Sarık
    auto turban = [H](V3 p) {
        V3 c = H + v3(0, .066f, -.006f); V3 q = p - c; float a = atan2f(q.x, q.z), rr = hypotf(q.x, q.z);
        float d = sdEll(p, c + v3(0, .032f, -.004f), v3(.052f, .052f, .052f));
        for (int i = 0; i < 3; i++) {
            float ty = -.01f + i * .019f + sinf(a + i * 2.1f) * .008f, R = .055f - i * .006f;
            d = smin(d, hypotf(rr - R, q.y - ty) - .0145f, .004f);
        }
        return d + .0017f * sinf(a * 11 + q.y * 330);
    };
    m[P_HEAD].sdf(H + v3(-.09f, .035f, -.09f), H + v3(.09f, .185f, .085f), .0036f, turban, [H](V3 p) {
        float a = atan2f(p.x, p.z - H.z), s = sinf(a * 11 + (p.y - H.y - .066f) * 330);
        Color c = mixc({ 42, 50, 52, 255 }, { 104, 112, 108, 255 }, s * .5f + .5f);
        return Paint(mixc(c, { 62, 46, 34, 255 }, (vnoise(p * 60) - .55f) * 2.2f), MT_CLOTH);
    });
    // Sarık düğümü ve kuyruğu (arkada)
    m[P_TAIL].sphere(H + v3(0, .052f, -.073f), .017f, { 88, 96, 94, 255 }, MT_CLOTH);
    for (int i = 0; i < 8; i++) {
        float t0 = i / 8.f, t1 = (i + 1) / 8.f;
        auto row = [&](float t, float side) { return v3(side * (.019f - t * .005f) + sinf(t * 5) * .006f, H.y + .045f - t * .15f - (t > .99f && side == 0 ? -.02f : 0), -.088f - .036f * sinf(std::min(1.f, t * 1.6f) * PI / 2)); };
        Color a = i % 2 ? Color{ 78, 86, 86, 255 } : Color{ 96, 104, 102, 255 };
        m[P_TAIL].quad(row(t0, -1), row(t1, -1), row(t1, 1), row(t0, 1), a, a, a, a, MT_CLOTH);
    }
    // Saç: arkaya ve omuzlara dökülen ak teller
    for (int i = 0; i < 780; i++) {
        float a = rnd(.95f, 2 * PI - .95f), sx = sinf(a), cz = cosf(a);
        V3 root = H + v3(sx * rnd(.045f, .058f), rnd(.015f, .055f), cz * rnd(.045f, .058f));
        float back = std::max(0.f, -cz), len = rnd(0, 1);
        V3 mid = v3(sx * rnd(.10f, .128f), rnd(.62f, .69f), cz * rnd(.085f, .118f) - back * .012f);
        V3 tip = v3(sx * rnd(.095f, .145f) * (1 - back * .25f), .54f - len * (.1f + back * .12f), cz * rnd(.085f, .125f) - back * .018f);
        m[P_HAIR].tube(root, mid, tip, rnd(.0018f, .0034f), .0002f, grey(105, 205), MT_HAIR, 7);
    }
    // Sakal ve bıyık
    for (int i = 0; i < 760; i++) {
        float x = rnd(-1, 1), side = fabsf(x);
        V3 root = H + v3(x * .05f, -.066f + side * side * .045f + rnd(-.008f, .006f), .062f - side * side * .028f);
        V3 mid = v3(x * rnd(.04f, .075f), rnd(.57f, .625f), rnd(.108f, .136f) - side * .025f);
        V3 tip = v3(x * rnd(.012f, .055f) + rnd(-.012f, .012f), .40f + rnd(0, .13f) + side * .05f, rnd(.09f, .132f) - side * .015f);
        m[P_BEARD].tube(root, mid, tip, rnd(.0017f, .0031f), .0002f, grey(135, 232), MT_HAIR, 7);
    }
    for (float s : { -1.f, 1.f }) for (int i = 0; i < 36; i++) {
        V3 root = H + v3(s * rnd(.002f, .014f), -.021f + rnd(-.002f, .003f), .067f);
        m[P_BEARD].tube(root, H + v3(s * rnd(.036f, .052f), -.022f, .062f), v3(s * rnd(.042f, .075f), rnd(.57f, .67f), rnd(.075f, .115f)), .0018f, .0001f, grey(150, 225), MT_HAIR, 6);
    }

    // Eller: kemikli parmaklar ve uzun tırnaklar
    auto finger = [&](MeshBuilder& b, V3 base, V3 knuckle, V3 tip, float r) {
        b.tube(base, Vector3Lerp(base, knuckle, .5f), knuckle, r * 1.05f, r * .95f, skin, MT_MATTE, 3, 6);
        b.sphere(knuckle, r * 1.2f, mixc(skin, dark, .25f), MT_MATTE, 6, 8);
        V3 d = tip - knuckle;
        b.tube(knuckle, knuckle + d * .55f, tip, r, r * .62f, skin, MT_MATTE, 4, 6);
        b.tube(tip, tip + d * .22f, tip + d * .42f + v3(0, -.01f, 0), r * .6f, .0002f, nail, MT_WET, 4, 4);
    };
    auto sleeve = [&](MeshBuilder& b, V3 sh, V3 el, V3 wr) {
        V3 lo = v3(std::min({ sh.x, el.x, wr.x }) - .07f, std::min({ sh.y, el.y, wr.y }) - .09f, std::min({ sh.z, el.z, wr.z }) - .07f);
        V3 hi = v3(std::max({ sh.x, el.x, wr.x }) + .07f, std::max({ sh.y, el.y, wr.y }) + .07f, std::max({ sh.z, el.z, wr.z }) + .07f);
        V3 cuff = Vector3Lerp(el, wr, .84f);
        b.sdf(lo, hi, .0045f, [=](V3 p) {
            float d = smin(sdCap(p, sh, el, .044f, .031f), sdCap(p, el, cuff, .029f, .037f), .018f);
            d = smin(d, sdCap(p, Vector3Lerp(el, cuff, .55f) + v3(0, -.016f, 0), cuff + v3(0, -.036f, 0), .016f, .006f), .02f); // sarkan yen
            return d + sinf(p.y * 190 + p.z * 120) * .0014f;
        }, [](V3) { return Paint({ 255, 255, 255, 255 }, MT_SLEEVE); });
        b.tube(Vector3Lerp(el, wr, .72f), Vector3Lerp(el, wr, .9f), wr, .017f, .0125f, skin, MT_MATTE, 4, 8);
    };
    for (int side = 0; side < 2; side++) {
        float s = side ? 1.f : -1.f, hy = side ? .485f : .525f; // iki el bastonun üstünde, biri aşağıda
        MeshBuilder& a = m[side ? P_ARM_R : P_ARM_L];
        V3 wr = v3(s * .042f, hy + .008f, .128f);
        sleeve(a, v3(s * .098f, .622f, 0), v3(s * .142f, .495f, .035f), wr);
        a.sphere(wr + v3(-s * .016f, 0, .012f), .019f, skin, MT_MATTE);
        for (int f = 0; f < 4; f++) {
            float y = hy + .017f - f * .0115f;
            finger(a, v3(s * .028f, y, .142f), v3(s * .004f, y - .003f, .167f), v3(-s * .024f, y - .012f, .153f), .0055f);
        }
        MeshBuilder& r = m[side ? P_REACH_R : P_REACH_L];
        V3 rw = v3(s * .105f, .565f, .215f);
        sleeve(r, v3(s * .098f, .622f, 0), v3(s * .162f, .545f, .095f), rw);
        r.sphere(rw + v3(0, 0, .016f), .0215f, skin, MT_MATTE);
        for (int f = 0; f < 4; f++) {
            float u = (f - 1.5f);
            V3 base = rw + v3(u * .011f - s * .002f, .006f - fabsf(u) * .003f, .024f), kn = base + v3(u * .013f, .02f - fabsf(u) * .006f, .033f);
            finger(r, base, kn, kn + v3(u * .008f - s * .006f, -.026f, .032f), .0056f);
        }
        finger(r, rw + v3(-s * .017f, -.006f, .014f), rw + v3(-s * .045f, -.012f, .036f), rw + v3(-s * .05f, -.03f, .062f), .0062f);
    }
    // Baston
    Color wood{ 96, 62, 30, 255 };
    m[P_STAFF].tube(v3(.002f, .56f, .146f), v3(.022f, .42f, .158f), v3(-.002f, .27f, .152f), .0085f, .0095f, wood, MT_WOOD, 8, 8);
    m[P_STAFF].tube(v3(-.002f, .27f, .152f), v3(-.024f, .13f, .146f), v3(.006f, .0f, .165f), .0095f, .0065f, wood, MT_WOOD, 8, 8);
    m[P_STAFF].sphere(v3(.002f, .565f, .146f), .015f, wood, MT_WOOD);
    // Çıplak ayaklar
    for (int side = 0; side < 2; side++) {
        float s = side ? 1.f : -1.f; MeshBuilder& f = m[side ? P_FOOT_R : P_FOOT_L]; V3 o = v3(s * .062f, 0, .05f);
        f.sdf(o + v3(-.045f, -.002f, -.075f), v3(o.x + .045f, .12f, o.z + .07f), .0035f, [=](V3 p) {
            float d = sdEll(p, o + v3(0, .016f, .008f), v3(.026f, .017f, .047f));
            d = smin(d, sdCap(p, o + v3(0, .022f, -.025f), o + v3(-s * .006f, .115f, -.042f), .019f, .017f), .02f);
            for (int t = 0; t < 5; t++) d = smin(d, sdSphere(p, o + v3((t - 2) * .0115f, .0095f, .054f - fabsf(t - 2 + s * 1.2f) * .004f), .0072f), .004f);
            return std::max(d, -p.y);
        }, [=](V3 p) { return Paint(mixc({ 140, 108, 82, 255 }, { 54, 38, 26, 255 }, vnoise(p * 80) + (.012f - p.y) * 40), MT_MATTE); });
        for (int t = 0; t < 5; t++) { V3 a = o + v3((t - 2) * .0115f, .012f, .058f - fabsf(t - 2 + s * 1.2f) * .004f); f.tube(a, a + v3(0, .001f, .007f), a + v3(0, -.007f, .012f), .0035f, .0002f, nail, MT_WET, 3, 4); }
    }
}

// Mezar uzayı: x enine, y yukarı, z boyuna (baş taşı -z ucunda).
enum GravePart { GR_PIT, GR_SOIL, GR_STONE, GR_DIRT, GR_COUNT };
static void buildGrave(MeshBuilder (&m)[GR_COUNT]) {
    int seed = 99;
    auto rnd = [&seed](float a, float b) { seed = (int)((unsigned)seed * 1103515245u + 12345u); return a + (b - a) * (((seed >> 16) & 32767) / 32767.f); };
    auto edge = [](float t, float k) { float w = holeWobble(t) * k; return v3(cosf(t) * HOLE_A * w, 0, sinf(t) * HOLE_B * w); };
    // Çukur: aşağı indikçe kararan toprak duvarlar
    const int N = 72, L = 9;
    for (int i = 0; i < N; i++) {
        float t0 = 2 * PI * i / N, t1 = 2 * PI * (i + 1) / N;
        for (int j = 0; j < L; j++) {
            auto pt = [&](float t, int l) { float d = l / (float)L; V3 p = edge(t, 1.04f - d * .16f + (l ? (vnoise(v3(t * 7, l * 3.f, 0)) - .5f) * .16f : 0)); p.y = -d * .55f + (l ? (vnoise(v3(t * 11, l * 5.f, 2)) - .5f) * .03f : .001f); return p; };
            auto col = [&](float t, int l) { float k = powf(1 - l / (float)L, 2.2f); Color c = mixc({ 70, 46, 28, 255 }, { 128, 92, 60, 255 }, vnoise(v3(t * 13, l * 2.1f, 5))); return mixc({ 0, 0, 0, 255 }, c, k); };
            m[GR_PIT].quad(pt(t0, j), pt(t1, j), pt(t1, j + 1), pt(t0, j + 1), col(t0, j), col(t1, j), col(t1, j + 1), col(t0, j + 1), MT_SOIL);
        }
        Color black{ 0, 0, 0, 255 };
        V3 a = edge(t0, .88f), b = edge(t1, .88f), c = v3(0, -.55f, 0); a.y = b.y = -.55f;
        m[GR_PIT].quad(a, b, c, c, black, black, black, black, MT_SOIL);
    }
    // Kenardaki toprak yığını
    auto soil = [](V3 p) {
        float t = atan2f(p.z / HOLE_B, p.x / HOLE_A), q = hypotf(p.x / HOLE_A, p.z / HOLE_B) / holeWobble(t);
        float ring = hypotf((q - 1.2f) * .24f, p.y * 1.55f) - .05f * (1 + .35f * sinf(t * 2 + 2));
        float heap = sdEll(p, v3(.40f, -.005f, .05f), v3(.15f, .12f, .24f));
        float d = smin(ring, heap, .05f) + (vnoise(p * 34) - .5f) * .030f + (vnoise(p * 90) - .5f) * .010f;
        return std::max({ d, -p.y, (1.0f - q) * .2f });
    };
    m[GR_SOIL].sdf(v3(-.46f, -.01f, -.54f), v3(.6f, .15f, .54f), .0085f, soil, [](V3 p) {
        return Paint(mixc({ 52, 34, 22, 255 }, { 124, 92, 62, 255 }, vnoise(p * 52) * 1.2f - .1f + p.y * 2), MT_SOIL);
    });
    for (int i = 0; i < 90; i++) { // saçılmış kesekler ve taşlar
        float t = rnd(0, 6.28f), k = rnd(1.15f, 2.05f), r = rnd(.006f, .022f); V3 p = edge(t, k); p.y = r * .35f;
        m[GR_SOIL].sphere(p, r, mixc({ 56, 38, 24, 255 }, { 116, 100, 82, 255 }, rnd(0, 1)), MT_SOIL, 3, 5);
    }
    // Kırık tabut tahtaları
    auto plank = [&](V3 c, V3 dir, float len, float w) {
        V3 a = Vector3Normalize(dir), s = Vector3Normalize(Vector3CrossProduct(a, v3(0, 1, .2f))), u = Vector3CrossProduct(s, a);
        m[GR_SOIL].box(c, a * len, s * w, u * .008f, { 82, 56, 34, 255 }, MT_WOOD);
        for (int i = -1; i <= 1; i++) m[GR_SOIL].tube(c + a * len + s * (i * w * .7f), c + a * (len + .015f) + s * (i * w * .6f), c + a * (len + rnd(.02f, .06f)) + s * (i * w * .5f), w * .3f, .0005f, { 112, 82, 50, 255 }, MT_WOOD, 2, 4);
    };
    plank(v3(-.15f, -.03f, -.07f), v3(.45f, .72f, .3f), .13f, .032f);
    plank(v3(.12f, -.05f, .17f), v3(-.7f, .5f, .2f), .10f, .028f);
    plank(v3(-.31f, .065f, .2f), v3(.1f, .08f, 1), .12f, .03f);
    // Eğik Osmanlı mezar taşı (kavuklu) ve ayak taşı
    auto stoneAt = [](V3 p) { // eğimi geri al
        V3 q = p - v3(0, 0, -.48f); float c = cosf(.17f), s = sinf(.17f); q = v3(q.x * c + q.y * s, -q.x * s + q.y * c, q.z);
        float c2 = cosf(-.12f), s2 = sinf(-.12f); return v3(q.x, q.y * c2 + q.z * s2, -q.y * s2 + q.z * c2);
    };
    auto stone = [stoneAt](V3 p) {
        V3 q = stoneAt(p); float w = .068f - q.y * .045f;
        V3 b = v3(fabsf(q.x) - w, fabsf(q.y - .17f) - .185f, fabsf(q.z) - .017f);
        float d = Vector3Length(v3(std::max(b.x, 0.f), std::max(b.y, 0.f), std::max(b.z, 0.f))) + std::min(std::max({ b.x, b.y, b.z }), 0.f) - .006f;
        d = smin(d, sdCap(q, v3(0, .35f, 0), v3(0, .40f, 0), .023f, .02f), .012f);
        float a = atan2f(q.x, q.z), rr = hypotf(q.x, q.z);
        float turb = smin(sdEll(q, v3(0, .455f, 0), v3(.036f, .05f, .036f)), hypotf(rr - .033f, q.y - .425f) - .017f, .01f) + .002f * sinf(a * 9 + q.y * 260);
        d = smin(d, turb, .006f);
        d += (vnoise(p * 70) - .5f) * .006f;
        float crack = fabsf(q.y - .2f - q.x * .9f + (vnoise(p * 55) - .5f) * .03f) - .003f;
        d = std::max(d, -std::max(crack, -q.x - .005f));
        for (int i = 0; i < 6; i++) { // oyma yazı satırları
            float ly = .09f + i * .035f;
            d = std::max(d, -std::max({ fabsf(q.y - ly - sinf(q.x * 260 + i * 2) * .0045f) - .0035f, fabsf(q.x) - .042f, -(q.z - .017f) }));
        }
        return std::max(d, -p.y);
    };
    m[GR_STONE].sdf(v3(-.17f, -.01f, -.6f), v3(.13f, .54f, -.36f), .0038f, stone, [](V3 p) {
        Color c = mixc({ 112, 116, 108, 255 }, { 168, 168, 156, 255 }, vnoise(p * 45));
        float moss = vnoise(p * 26) + vnoise(p * 80) * .4f - p.y * 1.7f;
        return Paint(mixc(c, { 46, 82, 34, 255 }, (moss - .5f) * 3), MT_STONE);
    });
    m[GR_STONE].sdf(v3(-.08f, -.01f, .4f), v3(.08f, .22f, .54f), .0045f, [](V3 p) {
        V3 q = p - v3(0, 0, .47f); float c = cosf(-.25f), s = sinf(-.25f); q = v3(q.x * c + q.y * s, -q.x * s + q.y * c, q.z);
        float d = smin(sdCap(q, v3(0, 0, 0), v3(0, .13f, 0), .036f, .03f), sdSphere(q, v3(0, .15f, 0), .028f), .015f);
        d = std::max(d, fabsf(q.z) - .015f) + (vnoise(p * 80) - .5f) * .006f;
        return std::max(d, -p.y);
    }, [](V3 p) { return Paint(mixc({ 108, 112, 104, 255 }, { 46, 78, 34, 255 }, (vnoise(p * 30) - .45f) * 3), MT_STONE); });
    // Havaya savrulan toprak parçası
    m[GR_DIRT].sphere(v3(0, 0, 0), 1, { 110, 80, 52, 255 }, MT_SOIL, 3, 4);
}
