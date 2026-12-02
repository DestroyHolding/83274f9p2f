// 3B eşyalar: gaz lambaları, mobilyalar, ağaçlar, köy ve in nesneleri, Robalien robotları.
// Hepsi açılışta kodla üretilir. Hücre uzayı: x sağ, y yukarı, z öne (nesnenin baktığı yön); duvar yüksekliği 1.
#pragma once
#include "model3d.h"

enum PropMesh {
    // mobilyalar
    M_DRW_BODY, M_DRW_BOX, M_CAB_BODY, M_CAB_DOOR_L, M_CAB_DOOR_R, M_WAR_BODY, M_WAR_DOOR_L, M_WAR_DOOR_R, M_LOC_BODY, M_LOC_DOOR,
    M_BUSH, M_CHEST_BODY, M_CHEST_LID, M_GOLDPILE,
    // eşyalar
    M_IT_KEY, M_IT_HALF, M_IT_OIL, M_IT_AMULET, M_IT_RING, M_IT_PAPER,
    // lambalar
    M_WL_BODY, M_WL_GLASS, M_HL_BODY, M_HL_GLASS, M_HL_HAND, M_FLAME,
    // dış mekân
    M_TREE0, M_TREE1, M_TREE2, M_TREE3, M_POST, M_POST_GLASS, M_BRAZIER, M_COALS, M_MAN, M_POD, M_CART, M_ROCK, M_WELL, M_COFFIN, M_CANDLES,
    // Robalien
    M_BOT, M_BOT_EYE, M_BOSS_EXTRA, M_ORB, M_GUN,
    M_COUNT
};

static const Color WOOD1{ 108, 66, 36, 255 }, WOOD2{ 134, 86, 46, 255 }, WOOD3{ 62, 36, 20, 255 }, WOODIN{ 40, 25, 16, 255 },
    BRASS{ 196, 150, 70, 255 }, BRASS2{ 132, 96, 44, 255 }, IRON{ 74, 72, 74, 255 }, IRON2{ 40, 38, 40, 255 };

static void bx(MeshBuilder& m, float x0, float y0, float z0, float x1, float y1, float z1, Color c, int mat = MT_PLANK) {
    m.box(v3((x0 + x1) / 2, (y0 + y1) / 2, (z0 + z1) / 2), v3((x1 - x0) / 2, 0, 0), v3(0, (y1 - y0) / 2, 0), v3(0, 0, (z1 - z0) / 2), c, mat);
}
// Dikey eksen çevresinde döndürülmüş profil (yarıçap, yükseklik).
static void lathe(MeshBuilder& m, V3 c, const vector<Vector2>& p, Color col, int mat, int sides = 18, float sx = 1, float sz = 1) {
    for (size_t i = 0; i + 1 < p.size(); i++) {
        Vector2 a = p[i], b = p[i + 1]; float dr = b.x - a.x, dy = b.y - a.y, l = std::max(1e-5f, hypotf(dr, dy)), nr = dy / l, ny = -dr / l;
        for (int k = 0; k < sides; k++) {
            float t0 = 2 * PI * k / sides, t1 = 2 * PI * (k + 1) / sides;
            auto pt = [&](Vector2 q, float t) { return c + v3(cosf(t) * q.x * sx, q.y, sinf(t) * q.x * sz); };
            auto nm = [&](float t) { return Vector3Normalize(v3(cosf(t) * nr / sx, ny, sinf(t) * nr / sz)); };
            V3 q[4] = { pt(a, t0), pt(b, t0), pt(b, t1), pt(a, t1) }, n[4] = { nm(t0), nm(t0), nm(t1), nm(t1) };
            for (int j : { 0, 1, 2, 0, 2, 3 }) m.vert(q[j], n[j], col, mat);
        }
    }
}
static void ring3(MeshBuilder& m, V3 c, V3 u, V3 w, float R, float r, Color col, int mat, int n = 16, int sides = 6) {
    for (int i = 0; i < n; i++) {
        float a = 2 * PI * i / n, b = 2 * PI * (i + 1) / n, mid = (a + b) / 2, k = R / cosf((b - a) / 2);
        m.tube(c + u * (cosf(a) * R) + w * (sinf(a) * R), c + u * (cosf(mid) * k) + w * (sinf(mid) * k), c + u * (cosf(b) * R) + w * (sinf(b) * R), r, r, col, mat, 2, sides);
    }
}
static void rod(MeshBuilder& m, V3 a, V3 b, float r, Color col, int mat, int sides = 6) { m.tube(a, (a + b) * .5f, b, r, r, col, mat, 1, sides); }
static void tri3(MeshBuilder& m, V3 a, V3 b, V3 c, Color ca, Color cb, Color cc, int mat) {
    V3 n = Vector3Normalize(Vector3CrossProduct(b - a, c - a)); m.vert(a, n, ca, mat); m.vert(b, n, cb, mat); m.vert(c, n, cc, mat);
}

static void buildFurniture(MeshBuilder* m) {
    auto knob = [](MeshBuilder& q, float x, float y, float z) { q.sphere(v3(x, y, z + .016f), .017f, BRASS, MT_METAL, 6, 10); lathe(q, v3(x, y - .001f, z), { {0, 0}, {.001f, .001f} }, BRASS2, MT_METAL, 4); rod(q, v3(x, y, z), v3(x, y, z + .016f), .006f, BRASS2, MT_METAL); };
    // kabartmalı pano çerçevesi (z yüzeyinde)
    auto panel = [](MeshBuilder& q, float x0, float y0, float x1, float y1, float z, Color c) {
        float w = .014f, d = .008f;
        bx(q, x0, y0, z, x1, y0 + w, z + d, c); bx(q, x0, y1 - w, z, x1, y1, z + d, c); bx(q, x0, y0 + w, z, x0 + w, y1 - w, z + d, c); bx(q, x1 - w, y0 + w, z, x1, y1 - w, z + d, c);
    };
    { // ── Çekmeceli konsol ──
        MeshBuilder& q = m[M_DRW_BODY];
        bx(q, -.42f, .06f, -.48f, -.385f, .50f, .10f, WOOD1); bx(q, .385f, .06f, -.48f, .42f, .50f, .10f, WOOD1); // yanlar
        bx(q, -.45f, .50f, -.49f, .45f, .535f, .15f, WOOD2); bx(q, -.43f, .487f, -.485f, .43f, .50f, .13f, WOOD3); // tabla
        bx(q, -.385f, .06f, -.48f, .385f, .50f, -.455f, WOODIN); bx(q, -.43f, .05f, -.485f, .43f, .095f, .13f, WOOD3);
        for (float y : { .220f, .355f }) bx(q, -.385f, y, -.455f, .385f, y + .014f, .10f, WOOD3);
        for (float x : { -.38f, .38f }) for (float z : { -.42f, .07f }) lathe(q, v3(x, 0, z), { {.018f, 0}, {.032f, .018f}, {.022f, .038f}, {.036f, .055f} }, WOOD3, MT_PLANK, 10);
        MeshBuilder& d = m[M_DRW_BOX]; // yerel y: 0 = çekmecenin altı
        bx(d, -.378f, .004f, .095f, .378f, .124f, .122f, WOOD2); panel(d, -.34f, .018f, .34f, .110f, .122f, WOOD1);
        knob(d, -.17f, .064f, .128f); knob(d, .17f, .064f, .128f);
        bx(d, -.022f, .052f, .122f, .022f, .082f, .128f, BRASS2, MT_METAL); bx(d, -.004f, .058f, .128f, .004f, .074f, .131f, IRON2, MT_MATTE);
        bx(d, -.36f, .008f, -.42f, .36f, .018f, .095f, WOODIN); bx(d, -.37f, .012f, -.42f, -.352f, .098f, .095f, WOOD1); bx(d, .352f, .012f, -.42f, .37f, .098f, .095f, WOOD1); bx(d, -.36f, .012f, -.42f, .36f, .098f, -.40f, WOOD1);
        bx(d, -.28f, .018f, -.30f, .05f, .026f, -.02f, { 150, 134, 108, 255 }, MT_CLOTH); // sararmış kumaş
    }
    { // ── Camsız kitaplık dolabı ──
        MeshBuilder& q = m[M_CAB_BODY];
        bx(q, -.42f, .07f, -.49f, -.385f, .84f, -.08f, WOOD1); bx(q, .385f, .07f, -.49f, .42f, .84f, -.08f, WOOD1); bx(q, -.385f, .07f, -.49f, .385f, .84f, -.465f, WOODIN);
        for (float y : { .085f, .32f, .56f, .82f }) bx(q, -.385f, y, -.465f, .385f, y + .022f, -.085f, WOOD3);
        bx(q, -.44f, .84f, -.495f, .44f, .865f, -.05f, WOOD3); bx(q, -.46f, .865f, -.50f, .46f, .895f, -.03f, WOOD2); bx(q, -.30f, .895f, -.40f, .30f, .925f, -.12f, WOOD1);
        bx(q, -.43f, .045f, -.49f, .43f, .085f, -.06f, WOOD3);
        for (float x : { -.39f, .39f }) for (float z : { -.45f, -.11f }) lathe(q, v3(x, 0, z), { {.02f, 0}, {.034f, .022f}, {.026f, .048f} }, WOOD3, MT_PLANK, 10);
        // raflarda kavanozlar, kitaplar, mum
        for (int i = 0; i < 3; i++) lathe(q, v3(-.30f + i * .11f, .342f, -.32f + (i % 2) * .08f), { {0, 0}, {.040f, 0}, {.044f, .07f}, {.022f, .095f}, {.026f, .11f}, {0, .112f} }, i == 1 ? Color{ 80, 96, 70, 255 } : Color{ 124, 100, 74, 255 }, MT_WET, 10);
        const Color BK[] = { { 96, 30, 26, 255 }, { 36, 56, 44, 255 }, { 100, 74, 38, 255 }, { 38, 38, 66, 255 } };
        for (int i = 0; i < 7; i++) bx(q, .02f + i * .047f, .582f, -.42f, .058f + i * .047f, .70f + ((i * 37) % 5) * .012f, -.24f, BK[i % 4], MT_CLOTH);
        bx(q, -.34f, .582f, -.38f, -.16f, .606f, -.22f, BK[0], MT_CLOTH); bx(q, -.32f, .606f, -.36f, -.18f, .628f, -.23f, BK[2], MT_CLOTH);
        lathe(q, v3(.24f, .107f, -.25f), { {0, 0}, {.05f, 0}, {.012f, .012f}, {.014f, .09f}, {0, .095f} }, { 214, 200, 160, 255 }, MT_MATTE, 10);
        for (int s = 0; s < 2; s++) {
            MeshBuilder& d = m[s ? M_CAB_DOOR_R : M_CAB_DOOR_L]; float x0 = s ? .004f : -.418f, x1 = s ? .418f : -.004f;
            bx(d, x0, .10f, -.075f, x1, .838f, -.045f, WOOD2); panel(d, x0 + .045f, .15f, x1 - .045f, .44f, -.045f, WOOD1); panel(d, x0 + .045f, .49f, x1 - .045f, .79f, -.045f, WOOD1);
            knob(d, s ? .055f : -.055f, .465f, -.045f);
            for (float y : { .18f, .74f }) bx(d, s ? .385f : -.425f, y, -.047f, s ? .425f : -.385f, y + .055f, -.038f, BRASS2, MT_METAL);
        }
    }
    { // ── Kafesli gardırop (saklanma) ──
        MeshBuilder& q = m[M_WAR_BODY];
        bx(q, -.49f, .05f, -.49f, -.45f, .95f, .06f, WOOD1); bx(q, .45f, .05f, -.49f, .49f, .95f, .06f, WOOD1); bx(q, -.45f, .05f, -.49f, .45f, .95f, -.465f, WOODIN);
        bx(q, -.45f, .05f, -.465f, .45f, .08f, .05f, WOOD3); bx(q, -.50f, .93f, -.50f, .50f, .965f, .10f, WOOD3); bx(q, -.52f, .965f, -.50f, .52f, .99f, .12f, WOOD2);
        bx(q, -.50f, 0, -.49f, .50f, .055f, .09f, WOOD3);
        rod(q, v3(-.45f, .86f, -.38f), v3(.45f, .86f, -.38f), .01f, BRASS2, MT_METAL);
        for (int i = 0; i < 5; i++) { // asılı eski giysiler
            float x = -.40f + (i < 3 ? i * .09f : .46f + (i - 3) * .14f);
            const Color CL[] = { { 70, 20, 22, 255 }, { 30, 34, 52, 255 }, { 88, 78, 60, 255 } };
            m[M_WAR_BODY].tube(v3(x, .85f, -.39f), v3(x + .02f, .55f, -.40f), v3(x - .01f, .22f + (i % 2) * .06f, -.40f), .02f, .065f, CL[i % 3], MT_CLOTH, 6, 6);
        }
        for (int s = 0; s < 2; s++) {
            MeshBuilder& d = m[s ? M_WAR_DOOR_R : M_WAR_DOOR_L]; float x0 = s ? .003f : -.448f, x1 = s ? .448f : -.003f;
            bx(d, x0, .085f, .035f, x0 + .045f, .925f, .065f, WOOD2); bx(d, x1 - .045f, .085f, .035f, x1, .925f, .065f, WOOD2);
            bx(d, x0 + .045f, .085f, .040f, x1 - .045f, .355f, .060f, WOOD1); panel(d, x0 + .075f, .12f, x1 - .075f, .32f, .060f, WOOD2);
            bx(d, x0 + .045f, .355f, .035f, x1 - .045f, .385f, .065f, WOOD2); bx(d, x0 + .045f, .645f, .035f, x1 - .045f, .675f, .065f, WOOD2);
            for (int i = 0; i < 7; i++) { float y = .398f + i * .036f; m[s ? M_WAR_DOOR_R : M_WAR_DOOR_L].box(v3((x0 + x1) / 2, y, .050f), v3((x1 - x0) / 2 - .045f, 0, 0), v3(0, .0042f, -.0042f), v3(0, .0075f, .0075f), WOOD2, MT_PLANK); } // kafes tahtaları
            bx(d, x0 + .045f, .675f, .040f, x1 - .045f, .925f, .060f, WOOD1); panel(d, x0 + .075f, .71f, x1 - .075f, .89f, .060f, WOOD2);
            knob(d, s ? .045f : -.045f, .37f, .065f);
        }
    }
    { // ── Demir kuşaklı dar dolap (saklanma) ──
        MeshBuilder& q = m[M_LOC_BODY]; Color oak{ 84, 62, 44, 255 };
        bx(q, -.36f, .03f, -.49f, -.32f, .95f, .06f, oak); bx(q, .32f, .03f, -.49f, .36f, .95f, .06f, oak); bx(q, -.32f, .03f, -.49f, .32f, .95f, -.465f, WOODIN);
        bx(q, -.37f, 0, -.495f, .37f, .05f, .08f, IRON2, MT_METAL); bx(q, -.38f, .945f, -.495f, .38f, .975f, .08f, IRON2, MT_METAL);
        for (float y : { .20f, .78f }) for (float s : { -1.f, 1.f }) bx(q, s * .362f - .004f, y, -.49f, s * .362f + .004f, y + .045f, .065f, IRON, MT_METAL);
        MeshBuilder& d = m[M_LOC_DOOR];
        bx(d, -.318f, .06f, .035f, -.25f, .94f, .062f, oak); bx(d, .25f, .06f, .035f, .318f, .94f, .062f, oak);
        bx(d, -.25f, .06f, .035f, .25f, .40f, .062f, oak); bx(d, -.25f, .63f, .035f, .25f, .94f, .062f, oak);
        for (int i = 0; i < 5; i++) { float x = -.20f + i * .10f; bx(d, x - .016f, .40f, .038f, x + .016f, .63f, .058f, oak); }
        bx(d, -.25f, .507f, .036f, .25f, .521f, .064f, IRON, MT_METAL);
        for (float y : { .15f, .34f, .70f, .86f }) { bx(d, -.318f, y, .062f, .318f, y + .035f, .070f, IRON, MT_METAL); for (int i = 0; i < 7; i++) d.sphere(v3(-.28f + i * .093f, y + .0175f, .070f), .008f, IRON, MT_METAL, 4, 6); }
        ring3(d, v3(.24f, .30f, .078f), v3(1, 0, 0), v3(0, 1, 0), .028f, .006f, BRASS2, MT_METAL, 10);
    }
    { // ── Çalı ──
        MeshBuilder& q = m[M_BUSH]; Rng r{ 31 };
        auto f = [&](float a, float b) { return a + (b - a) * r.next(1000) / 1000.f; };
        for (int i = 0; i < 900; i++) {
            float a = f(0, 2 * PI), rr = f(.20f, .46f), y = f(.01f, .80f) , k = 1 - powf(std::max(0.f, y - .45f) / .45f, 2) * .7f;
            V3 c = v3(cosf(a) * rr * k, y, sinf(a) * rr * k);
            if (c.z > .1f && y > .40f && y < .62f && fabsf(c.x) < .2f && r.next(10) < 8) continue; // bakış aralığı
            V3 d = v3(f(-1, 1), f(-.4f, .9f), f(-1, 1)); d = Vector3Normalize(d) * f(.045f, .085f);
            V3 s = Vector3Normalize(Vector3CrossProduct(d, v3(f(-1, 1), 1, f(-1, 1)))) * f(.018f, .032f);
            Color g = mixc({ 26, 54, 24, 255 }, { 66, 108, 48, 255 }, f(0, 1));
            tri3(q, c - d, c + s, c + d, mixc(g, BLACK, .4f), g, g, MT_CLOTH); tri3(q, c - d, c + d, c - s, mixc(g, BLACK, .4f), g, g, MT_CLOTH);
        }
        for (int i = 0; i < 14; i++) { float a = i * 2.4f; q.tube(v3(0, 0, 0), v3(cosf(a) * .15f, .3f, sinf(a) * .15f), v3(cosf(a) * .34f, f(.3f, .7f), sinf(a) * .34f), .014f, .002f, { 56, 40, 26, 255 }, MT_WOOD, 4, 4); }
    }
    { // ── Sandık ──
        MeshBuilder& q = m[M_CHEST_BODY];
        bx(q, -.32f, .02f, -.20f, .32f, .05f, .20f, WOOD3); bx(q, -.32f, .05f, .175f, .32f, .27f, .20f, WOOD1); bx(q, -.32f, .05f, -.20f, .32f, .27f, -.175f, WOOD1);
        bx(q, -.32f, .05f, -.175f, -.295f, .27f, .175f, WOOD1); bx(q, .295f, .05f, -.175f, .32f, .27f, .175f, WOOD1);
        for (float x : { -.24f, 0.f, .24f }) { bx(q, x - .018f, .018f, .20f, x + .018f, .272f, .208f, IRON, MT_METAL); bx(q, x - .018f, .018f, -.208f, x + .018f, .272f, -.20f, IRON, MT_METAL); }
        bx(q, -.04f, .17f, .208f, .04f, .25f, .216f, BRASS, MT_METAL); bx(q, -.006f, .19f, .216f, .006f, .215f, .219f, IRON2, MT_MATTE);
        for (float s : { -1.f, 1.f }) ring3(q, v3(s * .33f, .18f, 0), v3(0, 0, 1), v3(0, 1, 0), .035f, .007f, IRON, MT_METAL, 10);
        MeshBuilder& l = m[M_CHEST_LID]; // menteşe: y=.27, z=-.20
        const int N = 7;
        for (int i = 0; i < N; i++) { // bombeli kapak
            float a0 = PI * i / N, a1 = PI * (i + 1) / N;
            auto pt = [](float x, float a) { return v3(x, .272f + sinf(a) * .095f, -cosf(a) * .205f); };
            l.quad(pt(-.325f, a0), pt(.325f, a0), pt(.325f, a1), pt(-.325f, a1), WOOD2, WOOD2, WOOD2, WOOD2, MT_PLANK);
            for (float x : { -.24f, 0.f, .24f }) l.quad(pt(x - .018f, a0) * 1.0f + v3(0, .006f, 0), pt(x + .018f, a0) + v3(0, .006f, 0), pt(x + .018f, a1) + v3(0, .006f, 0), pt(x - .018f, a1) + v3(0, .006f, 0), IRON, IRON, IRON, IRON, MT_METAL);
            for (float x : { -.325f, .325f }) tri3(l, v3(x, .272f, 0), pt(x, a0), pt(x, a1), WOOD1, WOOD1, WOOD1, MT_PLANK);
        }
        MeshBuilder& g = m[M_GOLDPILE]; Rng r{ 5 };
        for (int i = 0; i < 230; i++) {
            float x = (r.next(1000) / 1000.f - .5f) * .54f, z = (r.next(1000) / 1000.f - .5f) * .30f, y = .15f + .11f * (1 - powf(x / .3f, 2)) * (1 - powf(z / .17f, 2)) + r.next(100) * .0002f;
            V3 u = Vector3Normalize(v3(1, (r.next(100) - 50) * .008f, (r.next(100) - 50) * .008f)), w = Vector3Normalize(Vector3CrossProduct(u, v3((r.next(100) - 50) * .004f, 1, 0)));
            lathe(g, v3(x, y, z), { {0, .004f}, {.022f, .002f}, {.022f, -.002f} }, mixc({ 214, 166, 52, 255 }, { 255, 222, 110, 255 }, r.next(100) / 100.f), MT_METAL, 7);
        }
        ring3(g, v3(.1f, .27f, .02f), v3(1, 0, 0), v3(0, .5f, .86f), .05f, .01f, { 240, 200, 80, 255 }, MT_METAL, 12);
        g.sphere(v3(-.12f, .27f, .03f), .024f, { 150, 12, 20, 255 }, MT_WET, 6, 8);
    }
    // ── Eşyalar (merkez 0,0,0; yaklaşık 0.16 boyunda) ──
    {
        MeshBuilder& k = m[M_IT_KEY]; ring3(k, v3(-.05f, 0, 0), v3(1, 0, 0), v3(0, 1, 0), .032f, .008f, BRASS, MT_METAL);
        rod(k, v3(-.018f, 0, 0), v3(.085f, 0, 0), .008f, BRASS, MT_METAL); bx(k, .05f, -.034f, -.006f, .062f, 0, .006f, BRASS, MT_METAL); bx(k, .072f, -.028f, -.006f, .085f, 0, .006f, BRASS, MT_METAL);
        MeshBuilder& h = m[M_IT_HALF]; ring3(h, v3(-.02f, 0, 0), v3(1, 0, 0), v3(0, 1, 0), .036f, .008f, IRON, MT_METAL); rod(h, v3(.016f, 0, 0), v3(.07f, 0, 0), .01f, IRON, MT_METAL); h.sphere(v3(.074f, .002f, 0), .012f, BRASS2, MT_METAL, 5, 7);
        MeshBuilder& o = m[M_IT_OIL]; lathe(o, v3(0, -.075f, 0), { {0, 0}, {.05f, 0}, {.056f, .01f}, {.056f, .09f}, {.035f, .115f}, {.014f, .122f}, {.014f, .14f}, {0, .14f} }, { 118, 52, 36, 255 }, MT_METAL, 14);
        o.tube(v3(.035f, .02f, 0), v3(.07f, .05f, 0), v3(.095f, .075f, 0), .01f, .005f, BRASS2, MT_METAL, 5, 6); ring3(o, v3(-.055f, -.005f, 0), v3(1, 0, 0), v3(0, 1, 0), .03f, .006f, IRON, MT_METAL, 10);
        MeshBuilder& a = m[M_IT_AMULET];
        for (int i = 0; i < 14; i++) { float t0 = .6f + 5.1f * i / 14, t1 = .6f + 5.1f * (i + 1) / 14; auto p = [](float t) { return v3(cosf(t) * .055f, sinf(t) * .055f, 0); }; a.tube(p(t0), p((t0 + t1) / 2) * 1.01f, p(t1), .004f + .014f * sinf(PI * i / 14), .004f + .014f * sinf(PI * (i + 1) / 14), BRASS, MT_METAL, 2, 6); }
        a.sphere(v3(0, 0, 0), .022f, { 24, 150, 130, 255 }, MT_EMIT, 8, 10); ring3(a, v3(.01f, .075f, 0), v3(1, 0, 0), v3(0, 1, 0), .014f, .003f, BRASS2, MT_METAL, 8);
        MeshBuilder& n = m[M_IT_PAPER]; n.box(v3(0, 0, 0), v3(.055f, .01f, 0), v3(-.012f, .068f, .006f), v3(0, 0, .004f), { 214, 194, 150, 255 }, MT_CLOTH);
        for (int i = 0; i < 5; i++) n.box(v3(-.002f * i + .004f, .036f - i * .019f, -.006f), v3(.036f - (i % 2) * .01f, .006f, 0), v3(0, .0028f, 0), v3(0, 0, .0012f), { 70, 50, 30, 255 }, MT_MATTE);
        MeshBuilder& r = m[M_IT_RING]; ring3(r, v3(0, 0, 0), v3(1, 0, 0), v3(0, .9f, .44f), .034f, .008f, { 232, 190, 80, 255 }, MT_METAL, 18); r.sphere(v3(0, .038f, .018f), .016f, { 190, 14, 18, 255 }, MT_EMIT, 8, 10);
    }
}

static void buildLamps(MeshBuilder* m) {
    // alev: damla biçimi, taban y=0, boy 1
    lathe(m[M_FLAME], v3(0, 0, 0), { {0, 0}, {.22f, .08f}, {.30f, .24f}, {.24f, .45f}, {.12f, .7f}, {0, 1.0f} }, { 255, 150, 40, 255 }, MT_EMIT, 10);
    lathe(m[M_FLAME], v3(0, .06f, 0), { {0, 0}, {.13f, .07f}, {.16f, .2f}, {.09f, .38f}, {0, .52f} }, { 255, 236, 170, 255 }, MT_EMIT, 8);
    { // ── Duvar lambası: z=0 duvar yüzeyi ──
        MeshBuilder& q = m[M_WL_BODY];
        lathe(q, v3(0, -.06f, .008f), { {0, 0}, {.03f, .01f}, {.042f, .06f}, {.03f, .11f}, {0, .12f} }, IRON, MT_METAL, 12, 1, .2f); // duvar plakası
        q.tube(v3(0, 0, .01f), v3(0, -.07f, .04f), v3(0, -.045f, .095f), .007f, .006f, IRON, MT_METAL, 8, 6);
        q.tube(v3(0, -.015f, .012f), v3(0, .01f, .045f), v3(0, -.035f, .06f), .004f, .003f, IRON, MT_METAL, 6, 5);
        V3 c = v3(0, -.05f, .095f);
        lathe(q, c, { {0, -.012f}, {.016f, -.004f}, {.012f, .004f}, {.040f, .014f}, {.043f, .030f}, {.026f, .045f}, {.016f, .050f}, {.024f, .056f}, {.020f, .064f}, {0, .064f} }, BRASS, MT_METAL, 16);
        lathe(q, c, { {.022f, .162f}, {.028f, .167f}, {.012f, .180f}, {.014f, .186f}, {0, .190f} }, BRASS2, MT_METAL, 14);
        lathe(m[M_WL_GLASS], c, { {.019f, .062f}, {.034f, .088f}, {.034f, .108f}, {.021f, .138f}, {.019f, .165f} }, { 255, 214, 150, 255 }, MT_MATTE, 16);
    }
    { // ── Elde taşınan gemici feneri (merkez: cam haznenin ortası) ──
        MeshBuilder& q = m[M_HL_BODY];
        lathe(q, v3(0, 0, 0), { {0, -.118f}, {.058f, -.116f}, {.064f, -.104f}, {.050f, -.096f}, {.066f, -.082f}, {.068f, -.064f}, {.044f, -.050f}, {.026f, -.046f}, {.032f, -.038f}, {.040f, -.030f}, {.030f, -.026f}, {0, -.026f} }, BRASS, MT_METAL, 22);
        lathe(q, v3(0, 0, 0), { {.040f, .062f}, {.050f, .068f}, {.046f, .076f}, {.028f, .084f}, {.034f, .094f}, {.018f, .104f}, {.008f, .106f}, {.008f, .114f}, {0, .116f} }, BRASS2, MT_METAL, 20);
        rod(q, v3(0, -.026f, 0), v3(0, -.016f, 0), .006f, IRON2, MT_METAL);
        for (float s : { -1.f, 1.f }) { // yan borular
            q.tube(v3(s * .058f, -.072f, 0), v3(s * .098f, -.062f, 0), v3(s * .086f, .0f, 0), .007f, .007f, BRASS2, MT_METAL, 8, 7);
            q.tube(v3(s * .086f, .0f, 0), v3(s * .072f, .075f, 0), v3(s * .035f, .078f, 0), .007f, .007f, BRASS2, MT_METAL, 8, 7);
        }
        ring3(q, v3(0, .018f, 0), v3(1, 0, 0), v3(0, 0, 1), .0535f, .0022f, BRASS2, MT_METAL, 18, 5);
        for (int i = 0; i < 4; i++) { float a = PI / 4 + PI / 2 * i; q.tube(v3(cosf(a) * .033f, -.034f, sinf(a) * .033f), v3(cosf(a) * .072f, .018f, sinf(a) * .072f), v3(cosf(a) * .040f, .066f, sinf(a) * .040f), .0021f, .0021f, BRASS2, MT_METAL, 8, 5); }
        // askı halkası
        q.tube(v3(-.040f, .082f, 0), v3(-.070f, .185f, 0), v3(0, .188f, 0), .0045f, .0045f, IRON, MT_METAL, 10, 7);
        q.tube(v3(0, .188f, 0), v3(.070f, .185f, 0), v3(.040f, .082f, 0), .0045f, .0045f, IRON, MT_METAL, 10, 7);
        lathe(m[M_HL_GLASS], v3(0, 0, 0), { {.030f, -.034f}, {.048f, -.012f}, {.052f, .010f}, {.043f, .040f}, {.034f, .064f} }, { 255, 220, 160, 255 }, MT_MATTE, 22);
        // Sapı üstten kavrayan sağ el: kol kameradan gelir; bize avucun arkası ve parmak eklemleri bakar,
        // parmaklar sapın arkasına dolanır, uçlar avucun içine gizlenir.
        MeshBuilder& h = m[M_HL_HAND];
        const float CY = .188f, R = .0145f; // sap ekseni (y,z=0) ve parmakların sardığı yarıçap
        auto arc = [=](float x, float deg, float extra = 0) { float a = deg * PI / 180; return v3(x, CY + (R + extra) * cosf(a), (R + extra) * sinf(a)); };
        const V3 KC = arc(.0f, -22, .003f);                              // eklem sırasının ortası
        const V3 fdir = Vector3Normalize(v3(.52f, -.34f, -.78f));          // ön kol yönü: kameraya, sağa ve aşağı
        const V3 WR = KC + Vector3Normalize(v3(.1f, -.45f, -.89f)) * .072f; // bilek
        const V3 EL = WR + fdir * .34f; const float alen = .34f;
        V3 ax = fdir, ux = Vector3Normalize(Vector3CrossProduct(ax, v3(0, 1, 0))), uy = Vector3CrossProduct(ax, ux);
        auto hand = [=](V3 p) {
            float d = 1e9f;
            static const float xs[4] = { -.0292f, -.0097f, .0097f, .0292f }, ls[4] = { 1.f, 1.07f, 1.f, .88f };
            for (int i = 0; i < 4; i++) { // parmaklar: eklem üstte, ilk boğum sapın üstünden uzağa, uçlar geri kıvrılır
                float x = xs[i], L = ls[i];
                V3 k0 = arc(x, -22, .003f), k1 = arc(x, 22), k2 = arc(x, 68), k3 = arc(x, 114 * L + 6), k4 = arc(x, 160 * L + 4);
                V3 mc = WR + v3(x * .55f, .0f, 0) + v3(0, .004f, .002f); // el sırtı (avuç içi kemiği)
                d = i ? smin(d, sdCap(p, k0, mc, .0100f, .0120f), .006f) : sdCap(p, k0, mc, .0100f, .0120f);
                d = smin(d, sdCap(p, k0, k1, .0092f, .0086f), .002f);
                d = smin(d, sdCap(p, k1, k2, .0086f, .0080f), .002f);
                d = smin(d, sdCap(p, k2, k3, .0080f, .0072f), .002f);
                d = smin(d, sdCap(p, k3, k4, .0072f, .0062f), .002f);
                d = smin(d, sdCap(p, k0, k0 + v3(0, .001f, 0), .0118f, .0118f), .001f);          // eklem yumrusu
                d = smin(d, sdCap(p, k1, k1 + v3(0, .001f, 0), .0102f, .0102f), .001f); // orta eklem
            }
            // el sırtını dolduran yassı kütle
            d = smin(d, sdCap(p, KC + v3(0, -.010f, -.004f), WR + v3(.004f, .004f, .004f), .022f, .024f), .014f);
            d = smin(d, sdCap(p, v3(-.034f, .160f, -.052f), v3(-.044f, .176f, -.027f), .0125f, .0115f), .01f); // başparmak: yakın yüzde sapa basar
            d = smin(d, sdCap(p, v3(-.044f, .176f, -.027f), v3(-.040f, .190f, -.0145f), .0115f, .0095f), .006f);
            d = smin(d, sdCap(p, v3(-.040f, .190f, -.0145f), v3(-.030f, .201f, -.0125f), .0095f, .0080f), .004f);
            d = smin(d, sdCap(p, WR - ax * .01f, WR + ax * alen * .60f, .028f, .036f), .022f);                // ön kol
            return d;
        };
        h.sdf(v3(-.075f, -.12f, -.46f), v3(.40f, .26f, .045f), .0040f, hand, [](V3 p) {
            float n = vnoise(p * 120), vein = vnoise(p * 34 + v3(5, 1, 3));
            Color c = mixc({ 190, 138, 106, 255 }, { 132, 86, 64, 255 }, n * .55f);
            c = mixc(c, { 124, 94, 116, 255 }, std::max(0.f, vein - .64f) * 1.5f);
            float seam = .5f - .5f * cosf((p.x + .0292f) / .0195f * 2 * PI); // parmak araları
            if (p.y > .19f && p.z < .02f) c = mixc(c, { 38, 20, 18, 255 }, powf(1 - seam, 1.6f) * .95f);
            float kn = expf(-powf((p.y - .207f) / .006f, 2)) * (p.z < -.004f ? 1.f : 0.f); // eklem sırası kızarık
            c = mixc(c, { 214, 128, 104, 255 }, kn * .7f);
            if (p.z > .004f) c = mixc(c, { 120, 76, 60, 255 }, .5f);
            return Paint(c, MT_MATTE); });
        auto sleeve = [=](V3 p) { // kıvrılmış gömlek kolu
            V3 q = p - WR; float t = Vector3DotProduct(q, ax), x = Vector3DotProduct(q, ux), y = Vector3DotProduct(q, uy);
            float tt = Clamp(t / alen, 0, 1), rad = sqrtf(x * x + y * y), ang = atan2f(y, x);
            float base = .0445f + .020f * tt + .0035f * sinf(ang * 7 + t * 55) * (.4f + tt) + .0025f * sinf(t * 90 + ang * 2);
            float cuff = .004f * expf(-fabsf(t - alen * .52f) * 120.f);
            return std::max(rad - base - cuff, std::max(.52f * alen - t, t - alen));
        };
        h.sdf(v3(-.075f, -.12f, -.46f), v3(.40f, .26f, .045f), .0045f, sleeve, [=](V3 p) {
            V3 q = p - WR; float t = Vector3DotProduct(q, ax);
            float fold = .5f + .5f * sinf(atan2f(Vector3DotProduct(q, uy), Vector3DotProduct(q, ux)) * 7 + t * 55);
            float weave = .5f + .5f * sinf(p.x * 900) * sinf(p.y * 900);
            Color c = mixc({ 96, 78, 60, 255 }, { 60, 46, 38, 255 }, fold * .7f);
            c = mixc(c, { 110, 92, 72, 255 }, weave * .12f);
            if (fabsf(t - alen * .535f) < .004f) c = { 150, 126, 96, 255 };
            return Paint(c, MT_CLOTH); });
    }
}

static void buildOutdoor(MeshBuilder* m) {
    // ── Ağaçlar: üç çam, bir kuru ağaç ──
    for (int v = 0; v < 4; v++) {
        MeshBuilder& q = m[M_TREE0 + v]; Rng r{ 91u + v * 17 };
        auto f = [&](float a, float b) { return a + (b - a) * r.next(1000) / 1000.f; };
        Color bark{ 74, 56, 42, 255 }, bark2{ 50, 38, 30, 255 };
        float h = v == 3 ? 1.8f : f(2.2f, 2.8f), lean = f(-.06f, .06f);
        q.tube(v3(0, 0, 0), v3(lean, h * .5f, -lean), v3(lean * .4f, h, lean * .3f), v == 3 ? .15f : .12f, .02f, bark, MT_WOOD, 12, 10);
        for (int i = 0; i < 6; i++) { float a = i * 1.05f + f(0, .5f); q.tube(v3(cosf(a) * .07f, .16f, sinf(a) * .07f), v3(cosf(a) * .16f, .03f, sinf(a) * .16f), v3(cosf(a) * .27f, -.01f, sinf(a) * .27f), .05f, .008f, bark2, MT_WOOD, 5, 6); }
        if (v == 3) {
            for (int i = 0; i < 13; i++) {
                float y = f(.55f, h - .1f), a = f(0, 6.28f), l = f(.28f, .65f);
                V3 s = v3(lean * y / h, y, 0), e = s + v3(cosf(a) * l, f(.05f, .45f), sinf(a) * l), mid = s + v3(cosf(a) * l * .5f, f(.2f, .35f), sinf(a) * l * .5f);
                q.tube(s, mid, e, .04f * (1 - y / h) + .014f, .003f, bark, MT_WOOD, 7, 6);
                for (int j = 0; j < 3; j++) { V3 b0 = Vector3Lerp(mid, e, j * .33f); q.tube(b0, b0 + v3(f(-.1f, .1f), f(0, .12f), f(-.1f, .1f)), b0 + v3(f(-.22f, .22f), f(-.05f, .22f), f(-.22f, .22f)), .008f, .001f, bark2, MT_WOOD, 4, 4); }
            }
            q.sphere(v3(.07f, .58f, .11f), .04f, { 10, 6, 4, 255 }, MT_MATTE, 6, 8); // kovuk
        } else {
            const int L = 11;
            for (int l = 0; l < L; l++) {
                float k = (float)l / (L - 1), y = .92f + k * (h - .85f), rad = (.70f - .58f * k) * f(.85f, 1.12f); int n = 13 - l / 2;
                for (int i = 0; i < n; i++) {
                    float a = 2 * PI * i / n + l * .7f + f(-.2f, .2f), rr = rad * f(.7f, 1.15f);
                    V3 base = v3(lean * .5f, y + .12f, 0), tip = v3(cosf(a) * rr, y - f(.04f, .17f), sinf(a) * rr), side = v3(-sinf(a), 0, cosf(a)) * (rr * .30f);
                    Color g = mixc({ 16, 38, 28, 255 }, { 40, 66, 40, 255 }, f(0, 1)), d = mixc(g, BLACK, .45f);
                    V3 mid = Vector3Lerp(base, tip, .55f) + v3(0, .02f, 0);
                    tri3(q, base, mid + side, tip, d, g, g, MT_CLOTH); tri3(q, base, tip, mid - side, d, g, g, MT_CLOTH);
                }
            }
            for (int i = 0; i < 5; i++) { float y = f(.35f, .9f), a = f(0, 6.28f); q.tube(v3(0, y, 0), v3(cosf(a) * .14f, y + .02f, sinf(a) * .14f), v3(cosf(a) * .26f, y - .04f, sinf(a) * .26f), .018f, .002f, bark2, MT_WOOD, 4, 5); }
        }
    }
    { // ── Yol feneri direği ──
        MeshBuilder& q = m[M_POST];
        q.tube(v3(0, 0, 0), v3(.012f, .42f, 0), v3(0, .86f, 0), .045f, .032f, { 84, 60, 40, 255 }, MT_WOOD, 8, 8);
        bx(q, -.02f, .78f, -.02f, .25f, .815f, .02f, WOOD3); rod(q, v3(0, .62f, 0), v3(.15f, .78f, 0), .012f, WOOD3, MT_WOOD);
        rod(q, v3(.21f, .78f, 0), v3(.21f, .735f, 0), .004f, IRON, MT_METAL);
        lathe(q, v3(.21f, 0, 0), { {0, .74f}, {.02f, .737f}, {.075f, .705f}, {.062f, .70f} }, IRON, MT_METAL, 8);
        lathe(q, v3(.21f, 0, 0), { {0, .535f}, {.05f, .54f}, {.062f, .555f}, {.05f, .565f}, {0, .565f} }, IRON, MT_METAL, 8);
        for (int i = 0; i < 4; i++) { float a = PI / 4 + PI / 2 * i; rod(q, v3(.21f + cosf(a) * .055f, .56f, sinf(a) * .055f), v3(.21f + cosf(a) * .06f, .70f, sinf(a) * .06f), .005f, IRON, MT_METAL); }
        for (int i = 0; i < 9; i++) { float a = i * .7f; q.sphere(v3(cosf(a) * .1f, .015f, sinf(a) * .1f), .035f, { 96, 96, 90, 255 }, MT_STONE, 4, 7); }
        lathe(m[M_POST_GLASS], v3(.21f, 0, 0), { {.048f, .562f}, {.054f, .63f}, {.050f, .70f} }, { 255, 214, 140, 255 }, MT_MATTE, 8);
    }
    { // ── Mangal ──
        MeshBuilder& q = m[M_BRAZIER];
        for (int i = 0; i < 3; i++) { float a = i * 2.094f; q.tube(v3(cosf(a) * .23f, 0, sinf(a) * .23f), v3(cosf(a) * .07f, .17f, sinf(a) * .07f), v3(cosf(a) * .17f, .32f, sinf(a) * .17f), .018f, .012f, IRON, MT_METAL, 8, 7); }
        lathe(q, v3(0, 0, 0), { {0, .24f}, {.10f, .25f}, {.20f, .30f}, {.235f, .37f}, {.255f, .385f}, {.225f, .39f}, {.19f, .34f}, {0, .31f} }, BRASS2, MT_METAL, 20);
        ring3(q, v3(0, .145f, 0), v3(1, 0, 0), v3(0, 0, 1), .095f, .007f, IRON, MT_METAL, 14);
        Rng r{ 3 };
        for (int i = 0; i < 40; i++) { float a = r.next(628) / 100.f, rr = r.next(170) / 1000.f; m[M_COALS].sphere(v3(cosf(a) * rr, .345f + r.next(30) / 1000.f, sinf(a) * rr), .028f, { 255, (unsigned char)(70 + r.next(90)), 14, 255 }, MT_EMIT, 4, 6); }
    }
    { // ── Yaralı adam: ağaca yaslanmış oturuyor, ayağı kapanda ──
        MeshBuilder& q = m[M_MAN];
        const V3 head = v3(.03f, .50f, -.13f);
        auto body = [head](V3 p) {
            float d = sdCap(p, v3(0, .11f, -.16f), v3(.01f, .36f, -.17f), .105f, .10f);
            d = smin(d, sdCap(p, v3(-.09f, .36f, -.17f), v3(.10f, .35f, -.16f), .055f, .055f), .05f);
            d = smin(d, sdCap(p, v3(-.06f, .09f, -.14f), v3(-.14f, .20f, .09f), .063f, .048f), .03f); // kıvrık bacak
            d = smin(d, sdCap(p, v3(-.14f, .20f, .09f), v3(-.10f, .035f, .20f), .046f, .035f), .02f);
            d = smin(d, sdCap(p, v3(.07f, .08f, -.12f), v3(.13f, .055f, .13f), .062f, .048f), .03f);   // uzanmış bacak
            d = smin(d, sdCap(p, v3(.13f, .055f, .13f), v3(.17f, .04f, .36f), .046f, .033f), .02f);
            d = smin(d, sdCap(p, v3(-.12f, .34f, -.16f), v3(-.17f, .19f, -.06f), .038f, .030f), .02f); // kollar
            d = smin(d, sdCap(p, v3(-.17f, .19f, -.06f), v3(-.07f, .14f, .03f), .030f, .023f), .015f);
            d = smin(d, sdCap(p, v3(.12f, .34f, -.16f), v3(.20f, .20f, -.07f), .038f, .030f), .02f);
            d = smin(d, sdCap(p, v3(.20f, .20f, -.07f), v3(.15f, .09f, .05f), .030f, .022f), .015f);
            d = smin(d, sdCap(p, v3(.012f, .39f, -.165f), head + v3(0, -.04f, 0), .033f, .032f), .015f);
            d = smin(d, sdEll(p, head, v3(.058f, .068f, .058f)), .008f);
            d = smin(d, sdCap(p, head + v3(0, .0f, .05f), head + v3(0, -.018f, .068f), .009f, .011f), .006f);
            d = std::min(d, sdSphere(p, v3(-.07f, .13f, .04f), .025f)); d = std::min(d, sdSphere(p, v3(.15f, .08f, .06f), .025f));
            return std::max(d, -p.y);
        };
        auto paint = [head](V3 p) {
            Color skin{ 186, 142, 112, 255 }, shirt{ 170, 156, 130, 255 }, vest{ 96, 40, 30, 255 }, pants{ 62, 62, 82, 255 }, boot{ 50, 32, 20, 255 };
            Color c = pants; float n = vnoise(p * 70);
            if (Vector3Distance(p, head) < .088f && p.y > .43f) { c = skin; if (p.y < head.y - .02f && p.z > head.z - .01f) c = { 70, 56, 44, 255 }; for (float s : { -1.f, 1.f }) if (Vector3Distance(p, head + v3(s * .022f, .008f, .056f)) < .012f) c = { 26, 16, 12, 255 }; }
            else if (p.y > .12f && p.z < -.06f) c = (fabsf(p.x) > .035f && p.y < .38f && p.z > -.30f && fabsf(p.x) < .115f) ? vest : shirt;
            else if ((p.z > .17f && p.y < .09f)) c = boot;
            else if (p.y > .12f && p.z < .06f && fabsf(p.x) > .1f) c = shirt;
            if (Vector3Distance(p, v3(-.07f, .13f, .04f)) < .033f || Vector3Distance(p, v3(.15f, .08f, .06f)) < .033f) c = skin;
            c = mixc(c, { 108, 12, 8, 255 }, (.1f - Vector3Distance(p, v3(.155f, .05f, .24f))) * 22 * (.5f + n)); // kanlı bacak
            return Paint(mixc(c, BLACK, n * .25f), MT_MATTE);
        };
        q.sdf(v3(-.26f, -.01f, -.30f), v3(.30f, .60f, .40f), .0065f, body, paint);
        lathe(q, head + v3(0, .045f, -.004f), { {.056f, 0}, {.046f, .062f}, {0, .064f} }, { 138, 22, 18, 255 }, MT_CLOTH, 14); // fes
        rod(q, head + v3(0, .108f, -.004f), head + v3(-.055f, .06f, -.03f), .004f, { 14, 12, 12, 255 }, MT_MATTE);
        for (int i = 0; i < 11; i++) { // kapan dişleri
            float a = i * .571f; V3 o = v3(.155f + cosf(a) * .09f, .008f, .25f + sinf(a) * .09f); q.tube(o, o + v3(0, .035f, 0), v3(.155f + cosf(a) * .055f, .065f, .25f + sinf(a) * .055f), .009f, .001f, { 92, 80, 70, 255 }, MT_METAL, 4, 5);
        }
        ring3(q, v3(.155f, .01f, .25f), v3(1, 0, 0), v3(0, 0, 1), .092f, .008f, IRON, MT_METAL, 16);
        q.tube(v3(.03f, .0f, -.40f), v3(0, .6f, -.38f), v3(.02f, 1.6f, -.40f), .13f, .08f, { 66, 50, 38, 255 }, MT_WOOD, 8, 12); // yaslandığı kütük
    }
    { // ── Düşen küre (Robalien) ──
        MeshBuilder& q = m[M_POD];
        auto shell = [](V3 p) { float d = sdSphere(p, v3(0, .17f, 0), .30f); d = std::max(d, -sdSphere(p, v3(.12f, .34f, .20f), .17f)); d += (vnoise(p * 26) - .5f) * .008f; float seam = std::min(fabsf(p.y - .17f - p.x * .35f), fabsf(p.x + p.z * .4f)); d = std::max(d, -(seam - .006f)); return std::max(d, -p.y); };
        q.sdf(v3(-.33f, -.01f, -.33f), v3(.33f, .5f, .33f), .009f, shell, [](V3 p) { return Paint(mixc({ 92, 102, 112, 255 }, { 40, 34, 30, 255 }, (vnoise(p * 14) - .35f) * 2 - p.y), MT_METAL); });
        q.sphere(v3(.06f, .26f, .12f), .09f, { 40, 220, 235, 255 }, MT_EMIT, 10, 14); q.sphere(v3(.085f, .285f, .19f), .035f, { 6, 20, 30, 255 }, MT_WET, 8, 10);
        for (int i = 0; i < 5; i++) { float a = i * 1.3f; q.tube(v3(cosf(a) * .22f, .3f, sinf(a) * .2f), v3(cosf(a) * .38f, .5f - i * .05f, sinf(a) * .36f), v3(cosf(a) * .46f, .12f, sinf(a) * .46f), .008f, .003f, IRON2, MT_METAL, 8, 5); }
        Rng r{ 11 };
        for (int i = 0; i < 40; i++) { float a = r.next(628) / 100.f, rr = .33f + r.next(150) / 1000.f; q.sphere(v3(cosf(a) * rr, .012f, sinf(a) * rr), .012f + r.next(20) / 1000.f, { 44, 34, 26, 255 }, MT_SOIL, 3, 5); }
    }
    { // ── Kırık at arabası ──
        MeshBuilder& q = m[M_CART];
        q.box(v3(0, .24f, 0), v3(.36f, .07f, 0), v3(-.004f, .018f, 0), v3(0, 0, .22f), WOOD1, MT_PLANK);
        for (float z : { -.215f, .215f }) for (int i = 0; i < 2; i++) q.box(v3(0, .30f + i * .075f, z), v3(.36f, .07f, 0), v3(-.005f, .026f, 0), v3(0, 0, .012f), i ? WOOD2 : WOOD1, MT_PLANK);
        auto wheel = [&](V3 c, V3 u, V3 w) { ring3(q, c, u, w, .19f, .022f, WOOD3, MT_WOOD, 20); for (int i = 0; i < 8; i++) { float a = i * .785f; rod(q, c, c + u * (cosf(a) * .19f) + w * (sinf(a) * .19f), .012f, WOOD1, MT_WOOD); } q.sphere(c, .035f, IRON, MT_METAL, 5, 8); };
        wheel(v3(.12f, .20f, .27f), v3(1, 0, 0), v3(0, 1, 0)); wheel(v3(-.24f, .035f, -.33f), v3(1, 0, 0), v3(0, .15f, 1));
        rod(q, v3(.34f, .27f, .1f), v3(.48f, .02f, .16f), .016f, WOOD3, MT_WOOD); rod(q, v3(.34f, .27f, -.1f), v3(.47f, .02f, -.22f), .016f, WOOD3, MT_WOOD);
    }
    { // ── Eski mezar taşları ──
        MeshBuilder& q = m[M_ROCK];
        auto st = [](V3 p) {
            auto slab = [](V3 q, float w, float h) { V3 b = v3(fabsf(q.x) - w, fabsf(q.y - h / 2) - h / 2, fabsf(q.z) - .028f); return Vector3Length(v3(std::max(b.x, 0.f), std::max(b.y, 0.f), std::max(b.z, 0.f))) + std::min(std::max({ b.x, b.y, b.z }), 0.f) - .008f; };
            V3 a = p - v3(-.17f, 0, 0), b = p - v3(.19f, 0, .06f); a.x += a.y * .22f; b.x -= b.y * .35f;
            float d = std::min(smin(slab(a, .09f, .40f), sdEll(a, v3(0, .46f, 0), v3(.05f, .065f, .035f)), .02f), slab(b, .075f, .24f));
            d = std::min(d, sdEll(p, v3(.02f, .02f, .2f), v3(.14f, .06f, .10f)));
            d += (vnoise(p * 48) - .5f) * .012f; return std::max(d, -p.y);
        };
        q.sdf(v3(-.34f, -.01f, -.07f), v3(.36f, .55f, .32f), .0085f, st, [](V3 p) { return Paint(mixc({ 126, 128, 118, 255 }, { 48, 76, 36, 255 }, (vnoise(p * 20) - .42f) * 2.6f - p.y * .4f), MT_STONE); });
    }
    { // ── Kuyu ──
        MeshBuilder& q = m[M_WELL];
        for (int row = 0; row < 4; row++) for (int i = 0; i < 12; i++) {
            float a = (i + (row % 2) * .5f) * 2 * PI / 12; V3 u = v3(cosf(a), 0, sinf(a)), w = v3(-sinf(a), 0, cosf(a));
            q.box(u * .33f + v3(0, .045f + row * .085f, 0), u * .062f, v3(0, .039f, 0), w * .081f, mixc({ 92, 94, 88, 255 }, { 134, 130, 118, 255 }, ((i * 7 + row * 3) % 5) / 5.f), MT_STONE);
        }
        lathe(q, v3(0, 0, 0), { {0, .20f}, {.27f, .20f} }, { 2, 3, 4, 255 }, MT_MATTE, 16);
        for (float s : { -1.f, 1.f }) bx(q, s * .37f - .025f, 0, -.025f, s * .37f + .025f, .95f, .025f, WOOD3);
        bx(q, -.42f, .93f, -.03f, .42f, .975f, .03f, WOOD1); rod(q, v3(-.37f, .74f, 0), v3(.37f, .74f, 0), .025f, WOOD2, MT_WOOD);
        rod(q, v3(.05f, .74f, 0), v3(.05f, .45f, 0), .004f, { 150, 130, 96, 255 }, MT_CLOTH);
        lathe(q, v3(.05f, .36f, 0), { {0, 0}, {.05f, 0}, {.065f, .09f}, {.055f, .09f}, {.045f, .012f} }, WOOD1, MT_PLANK, 10);
    }
    { // ── Taş tabut ──
        MeshBuilder& q = m[M_COFFIN]; Color s1{ 108, 104, 100, 255 }, s2{ 76, 72, 72, 255 };
        bx(q, -.46f, 0, -.34f, .46f, .07f, .34f, s2, MT_STONE); bx(q, -.40f, .07f, -.27f, .40f, .30f, .27f, s1, MT_STONE);
        bx(q, -.43f, .30f, -.30f, .43f, .35f, .30f, s2, MT_STONE); bx(q, -.36f, .35f, -.23f, .36f, .385f, .23f, s1, MT_STONE);
        for (float x : { -.38f, -.19f, 0.f, .19f, .38f }) for (float z : { -.275f, .275f }) bx(q, x - .016f, .08f, z - .008f, x + .016f, .29f, z + .008f, s2, MT_STONE);
        for (float x : { -.24f, .24f }) { for (int i = 0; i < 13; i++) { float a = PI * i / 12; ring3(q, v3(x, .05f + sinf(a) * .35f, -cosf(a) * .31f), v3(i % 2 ? 1.f : 0.f, 0, i % 2 ? 0.f : 1.f), v3(0, cosf(a), sinf(a)), .026f, .007f, IRON, MT_METAL, 8, 4); } }
        ring3(q, v3(0, .392f, 0), v3(1, 0, 0), v3(0, 0, 1), .09f, .007f, { 60, 230, 110, 255 }, MT_EMIT, 24, 4);
        for (int i = 0; i < 6; i++) { float a = i * 1.047f; rod(q, v3(0, .392f, 0), v3(cosf(a) * .15f, .388f, sinf(a) * .15f), .004f, { 40, 170, 80, 255 }, MT_EMIT, 4); }
    }
    { // ── Şamdan ──
        MeshBuilder& q = m[M_CANDLES];
        lathe(q, v3(0, 0, 0), { {0, 0}, {.12f, 0}, {.10f, .025f}, {.03f, .05f}, {.018f, .25f}, {.035f, .29f}, {.015f, .33f}, {.015f, .46f}, {0, .47f} }, BRASS2, MT_METAL, 14);
        for (float s : { -1.f, 1.f }) q.tube(v3(0, .36f, 0), v3(s * .15f, .33f, 0), v3(s * .15f, .45f, 0), .012f, .01f, BRASS2, MT_METAL, 10, 6);
        const float X[3] = { -.15f, 0, .15f };
        for (int i = 0; i < 3; i++) { float y = i == 1 ? .47f : .45f; lathe(q, v3(X[i], y, 0), { {0, 0}, {.03f, 0}, {.012f, .008f}, {.013f, .10f}, {0, .104f} }, { 222, 208, 170, 255 }, MT_MATTE, 9); }
    }
}

static void buildAliens(MeshBuilder* m) {
    { // ── Tek gözlü uçan robot (merkez 0,0,0; yarıçap .16) ──
        MeshBuilder& q = m[M_BOT];
        auto sh = [](V3 p) { float d = sdSphere(p, v3(0, 0, 0), .16f); d = std::max(d, -sdSphere(p, v3(0, 0, .175f), .082f)); d = std::max(d, -(std::min(fabsf(p.y + .045f), fabsf(p.x)) - .004f) ); return d; };
        q.sdf(v3(-.18f, -.18f, -.18f), v3(.18f, .18f, .18f), .0075f, sh, [](V3 p) { return Paint(p.y < -.045f ? Color{ 96, 102, 116, 255 } : Color{ 170, 178, 190, 255 }, MT_METAL); });
        ring3(q, v3(0, 0, .13f), v3(1, 0, 0), v3(0, 1, 0), .088f, .014f, IRON, MT_METAL, 20);
        rod(q, v3(0, .15f, -.02f), v3(0, .27f, -.05f), .006f, IRON, MT_METAL); q.sphere(v3(0, .275f, -.052f), .018f, { 90, 255, 230, 255 }, MT_EMIT, 6, 8);
        for (float s : { -1.f, 1.f }) { lathe(q, v3(s * .19f, -.03f, 0), { {0, -.05f}, {.028f, -.045f}, {.044f, .035f}, {.02f, .05f}, {0, .05f} }, IRON, MT_METAL, 10); rod(q, v3(s * .13f, 0, 0), v3(s * .19f, 0, 0), .014f, IRON2, MT_METAL); q.sphere(v3(s * .19f, -.085f, 0), .022f, { 80, 200, 255, 255 }, MT_EMIT, 5, 7); }
        m[M_BOT_EYE].sphere(v3(0, 0, .082f), .068f, { 255, 30, 20, 255 }, MT_EMIT, 12, 16); m[M_BOT_EYE].sphere(v3(0, 0, .142f), .022f, { 255, 230, 190, 255 }, MT_EMIT, 8, 10);
        MeshBuilder& b = m[M_BOSS_EXTRA];
        for (int i = 0; i < 10; i++) { float a = i * .628f; V3 d = v3(cosf(a), sinf(a), 0); b.tube(d * .15f + v3(0, 0, .02f), d * .22f, d * .30f + v3(0, 0, .09f), .03f, .001f, { 120, 30, 26, 255 }, MT_METAL, 6, 7); }
        ring3(b, v3(0, 0, -.03f), v3(1, 0, 0), v3(0, .25f, 1), .24f, .016f, BRASS2, MT_METAL, 28);
        lathe(m[M_ORB], v3(0, 0, 0), { {0, -1}, {.7f, -.7f}, {1, 0}, {.7f, .7f}, {0, 1} }, { 255, 255, 255, 255 }, MT_EMIT, 10);
    }
    { // ── Silah (ileri +z) ──
        MeshBuilder& q = m[M_GUN];
        bx(q, -.028f, -.025f, -.09f, .028f, .03f, .07f, { 96, 106, 122, 255 }, MT_METAL); bx(q, -.032f, .03f, -.07f, .032f, .042f, .04f, IRON, MT_METAL);
        rod(q, v3(0, .004f, .06f), v3(0, .004f, .17f), .017f, IRON, MT_METAL, 10);
        for (int i = 0; i < 3; i++) ring3(q, v3(0, .004f, .09f + i * .028f), v3(1, 0, 0), v3(0, 1, 0), .023f, .005f, { 70, 240, 220, 255 }, MT_EMIT, 14, 5);
        q.tube(v3(0, -.02f, -.05f), v3(.004f, -.07f, -.075f), v3(.006f, -.12f, -.095f), .022f, .024f, IRON2, MT_METAL, 5, 8);
        q.tube(v3(.008f, -.065f, -.07f), v3(.05f, -.10f, -.14f), v3(.16f, -.20f, -.24f), .036f, .062f, { 40, 52, 60, 255 }, MT_CLOTH, 8, 10);
        q.sphere(v3(.006f, -.065f, -.068f), .038f, { 176, 128, 96, 255 }, MT_MATTE, 8, 10);
    }
}

static void buildProps(MeshBuilder* m) { buildFurniture(m); buildLamps(m); buildOutdoor(m); buildAliens(m); }
