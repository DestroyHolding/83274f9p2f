// Robalien easter egg'i: uzaylılar kaçırdı, çip taktılar. Tek gözlü uçan robotları geç, boss'u öldür.
#pragma once
#include "render.h"

struct Robalien {
    struct Bot { float x, y, z, hp, maxHp, cool, phase, hurt; bool boss; };
    struct Orb { float x, y, z, vx, vy, vz, life; };
    Game g; vector<Bot> bots; vector<Orb> orbs; vector<std::pair<Vector3, float>> sparks;
    float hp = 100, st = 0, fireCool = 0, recoil = 0, flash = 0, hurtFlash = 0, deadT = 0, winT = 0, waveT = 0, spawnT = 0;
    int wave = 0; bool intro = true, dead = false, won = false, quit = false;

    static void synths() {
        snd.synth("laser", .22f, [](float t, float& s) { s += 2 * PI * (1500 - 5200 * t) / 22050; return (fmodf(s, 2 * PI) / PI - 1) * .35f * expf(-t * 16); });
        snd.synth("zap", .4f, [](float t, float& s) { s += 2 * PI * (260 + 90 * sinf(t * 80)) / 22050; return (sinf(s) > 0 ? .22f : -.22f) * expf(-t * 8); });
        snd.synth("boom", .8f, [](float t, float& s) { s += (frand(-1, 1) - s) * .18f; return (s * 2.2f + sinf(2 * PI * 55 * t) * .6f) * expf(-t * 6); });
        snd.synth("chip", .7f, [](float t, float&) { float f = t < .15f ? 880 : t < .3f ? 1320 : 1760; return sinf(2 * PI * f * t) * .22f * (fmodf(t, .15f) < .1f ? 1.f : 0.f); });
    }
    void start() {
        g = Game(); g.chapter = 6; g.W = 22; g.H = 22; g.map.assign(22, string(22, '0'));
        for (int i = 0; i < 22; i++) g.map[0][i] = g.map[21][i] = g.map[i][0] = g.map[i][21] = '1';
        for (int y = 5; y < 18; y += 6) for (int x = 5; x < 18; x += 6) { g.map[y][x] = g.map[y][x + 1] = '1'; }
        g.px = 11.5f; g.py = 2.5f; g.pa = PI / 2; g.ex = g.ey = -50; g.mapDirty = true;
        bots.clear(); orbs.clear(); sparks.clear(); hp = 100; st = 0; wave = 0; intro = true; dead = won = quit = false; fireCool = recoil = flash = hurtFlash = deadT = winT = 0; waveT = 1.5f;
        snd.play("chip");
    }
    void spawn(bool boss) {
        for (int tries = 0; tries < 200; tries++) {
            float x = frand(2.5f, 19.5f), y = frand(2.5f, 19.5f);
            if (!g.openSpot(x, y, .4f) || dist2d(x, y, g.px, g.py) < 7) continue;
            float h = boss ? 40.f : 3.f; bots.push_back({ x, y, boss ? .62f : frand(.4f, .72f), h, h, frand(1.2f, 2.8f), frand(0, 6), 0, boss }); return;
        }
        bots.push_back({ 11.5f, 19.5f, .55f, boss ? 40.f : 3.f, boss ? 40.f : 3.f, 2, 0, 0, boss });
    }
    void shootOrb(const Bot& b, float spread, float speed) {
        float dx = g.px - b.x, dy = g.py - b.y, dz = .45f - b.z, a = atan2f(dy, dx) + spread, d = std::max(.1f, hypotf(dx, dy));
        orbs.push_back({ b.x + cosf(a) * .25f, b.y + sinf(a) * .25f, b.z, cosf(a) * speed, sinf(a) * speed, dz / d * speed, 6 });
    }
    void fire() {
        fireCool = .24f; recoil = 1; flash = 1; snd.play("laser", .7f, frand(.95f, 1.05f));
        // ekranın ortasındaki ışın: en yakın robot küresi
        int mx, my; float wall = g.castRay(g.pa, mx, my); int best = -1; float bd = wall;
        float cs = cosf(g.pa), sn = sinf(g.pa);
        for (int i = 0; i < (int)bots.size(); i++) {
            Bot& b = bots[i]; float dx = b.x - g.px, dy = b.y - g.py, depth = dx * cs + dy * sn, side = -dx * sn + dy * cs; if (depth < .2f || depth > bd) continue;
            float focalH = .5f / tanf(cfg.fov * DEG2RAD / 2); // ekran genişliği birimiyle odak
            float vz = b.z - .5f - g.pitch * depth / (focalH * (float)GetScreenWidth() / std::max(1, GetScreenHeight()));
            if (hypotf(side, vz) < (b.boss ? .46f : .22f)) { best = i; bd = depth; }
        }
        float hx = g.px + cs * bd * .97f, hy = g.py + sn * bd * .97f;
        sparks.push_back({ { hx, hy, best >= 0 ? bots[best].z : .5f }, .25f });
        if (best >= 0) {
            Bot& b = bots[best]; b.hp -= 1; b.hurt = .18f;
            if (b.hp <= 0) { snd.play("boom", .9f, b.boss ? .6f : 1.1f); for (int i = 0; i < (b.boss ? 14 : 4); i++) sparks.push_back({ { b.x + frand(-.3f, .3f), b.y + frand(-.3f, .3f), b.z + frand(-.25f, .25f) }, frand(.3f, b.boss ? 1.4f : .6f) }); bool boss = b.boss; bots.erase(bots.begin() + best); if (boss) { won = true; orbs.clear(); bots.clear(); snd.play("chip", 1, .8f); } }
            else snd.play("click", .8f, .5f);
        }
    }
    void update(float dt) {
        st += dt;
        if (intro) { if (st > 1.2f && (uiAccept() || IsMouseButtonPressed(MOUSE_BUTTON_LEFT) || IsKeyPressed(cfg.keys[A_USE]))) { intro = false; st = 0; GetMouseDelta(); } return; }
        for (auto& s : sparks) s.second -= dt;
        sparks.erase(std::remove_if(sparks.begin(), sparks.end(), [](const std::pair<Vector3, float>& s) { return s.second <= 0; }), sparks.end());
        flash = std::max(0.f, flash - dt * 7); recoil = std::max(0.f, recoil - dt * 6); hurtFlash = std::max(0.f, hurtFlash - dt * 2.5f);
        if (won) { winT += dt; return; }
        if (dead) { deadT += dt; return; }
        // oyuncu
        g.pa += GetMouseDelta().x * .0023f * cfg.sens + padAxis(GAMEPAD_AXIS_RIGHT_X) * 2.8f * cfg.sens * dt;
        float ly = GetMouseDelta().y * .0016f * cfg.sens + padAxis(GAMEPAD_AXIS_RIGHT_Y) * 1.6f * cfg.sens * dt;
        g.pitch = Clamp(g.pitch - (cfg.invertY ? -ly : ly), -.32f, .32f);
        float f = (float)(IsKeyDown(cfg.keys[A_FWD]) || IsKeyDown(KEY_UP)) - (float)(IsKeyDown(cfg.keys[A_BACK]) || IsKeyDown(KEY_DOWN)) - padAxis(GAMEPAD_AXIS_LEFT_Y);
        float r = (float)(IsKeyDown(cfg.keys[A_RIGHT]) || IsKeyDown(KEY_RIGHT)) - (float)(IsKeyDown(cfg.keys[A_LEFT]) || IsKeyDown(KEY_LEFT)) + padAxis(GAMEPAD_AXIS_LEFT_X);
        float mx = cosf(g.pa) * f - sinf(g.pa) * r, my = sinf(g.pa) * f + cosf(g.pa) * r, len = hypotf(mx, my);
        if (len > .1f) {
            if (len > 1) { mx /= len; my /= len; }
            float spd = IsKeyDown(cfg.keys[A_RUN]) || padDown(GAMEPAD_BUTTON_RIGHT_TRIGGER_2) ? 4.2f : 3.0f;
            if (g.openSpot(g.px + mx * spd * dt, g.py, .22f)) g.px += mx * spd * dt;
            if (g.openSpot(g.px, g.py + my * spd * dt, .22f)) g.py += my * spd * dt;
            g.bob += dt * spd * 3;
        }
        g.t += dt;
        fireCool -= dt;
        if (fireCool <= 0 && (IsMouseButtonDown(MOUSE_BUTTON_LEFT) || IsKeyDown(KEY_SPACE) || padDown(GAMEPAD_BUTTON_RIGHT_TRIGGER_1) || padDown(GAMEPAD_BUTTON_RIGHT_FACE_DOWN))) fire();
        if (won) return;
        // dalgalar
        if (bots.empty() && wave < 3) {
            waveT -= dt;
            if (waveT <= 0) { wave++; waveT = 2.5f; if (wave == 1) for (int i = 0; i < 3; i++) spawn(false); else if (wave == 2) for (int i = 0; i < 5; i++) spawn(false); else { spawn(true); spawnT = 9; } if (wave > 1) hp = std::min(100.f, hp + 35); snd.play("chip", .8f, wave == 3 ? .6f : 1.2f); }
        }
        float mul = g.diff == D_INSANE ? 1.25f : 1.f;
        for (size_t i = 0; i < bots.size(); i++) {
            Bot& b = bots[i]; b.phase += dt; b.hurt -= dt; b.cool -= dt;
            float dx = g.px - b.x, dy = g.py - b.y, d = std::max(.1f, hypotf(dx, dy)); bool see = g.lineClear(b.x, b.y, g.px, g.py, .1f);
            float want = b.boss ? 5.f : 3.6f, sp = (b.boss ? .85f : 1.35f) * mul, toward = !see || d > want ? 1.f : d < want - 1.2f ? -1.f : 0.f, strafe = sinf(b.phase * .8f + (float)i);
            float vx = (dx / d * toward - dy / d * strafe * .8f) * sp, vy = (dy / d * toward + dx / d * strafe * .8f) * sp;
            if (g.openSpot(b.x + vx * dt, b.y, .24f)) b.x += vx * dt;
            if (g.openSpot(b.x, b.y + vy * dt, .24f)) b.y += vy * dt;
            if (see && b.cool <= 0 && d < 13) {
                if (b.boss) { for (int k = -2; k <= 2; k++) shootOrb(b, k * .17f, 3.6f * mul); b.cool = b.hp < b.maxHp / 2 ? 1.25f : 1.9f; }
                else { shootOrb(b, frand(-.05f, .05f), 3.4f * mul); b.cool = frand(1.7f, 3.0f) / mul; }
                snd.play("zap", Clamp(1 - d / 15, .2f, .8f), b.boss ? .7f : 1);
            }
        }
        for (auto& b : bots) if (b.boss) { spawnT -= dt; if (spawnT <= 0 && bots.size() < 4) { spawnT = 11; spawn(false); break; } break; }
        for (auto& o : orbs) {
            o.x += o.vx * dt; o.y += o.vy * dt; o.z += o.vz * dt; o.life -= dt;
            if (g.solid(o.x, o.y) || o.z < 0 || o.z > 1) { sparks.push_back({ { o.x - o.vx * dt, o.y - o.vy * dt, o.z }, .12f }); o.life = 0; }
            else if (dist2d(o.x, o.y, g.px, g.py) < .24f && fabsf(o.z - .45f) < .35f) { o.life = 0; hp -= g.diff == D_NORMAL ? 8 : 12; hurtFlash = 1; snd.play("knock", .7f, 1.6f); }
        }
        orbs.erase(std::remove_if(orbs.begin(), orbs.end(), [](const Orb& o) { return o.life <= 0; }), orbs.end());
        if (hp <= 0) { hp = 0; dead = true; snd.play("boom", 1, .5f); }
    }
    void draw3d(Renderer& r) {
        auto extra = [this, &r](vector<Renderer::Sprite>& sp, vector<Renderer::Halo>& halos) {
            auto add = [&](float x, float y, std::function<void()> fn) { Renderer::Sprite q{ x, y, 1, 0, 1, 0, 0, {}, false }; q.mesh = fn; sp.push_back(q); };
            float tm = (float)GetTime();
            for (auto& b : bots) {
                float z = b.z + sinf(b.phase * 2.3f) * .035f, ang = atan2f(g.py - b.y, g.px - b.x), sc = b.boss ? 2.3f : 1.f;
                add(b.x, b.y, [&r, &b, z, ang, sc, tm] {
                    r.place(b.x, b.y, z, ang, sc); r.meshBegin(); r.mset("emit", 1);
                    r.draw3(M_BOT); r.mset("emit", b.hurt > 0 ? 2.5f : b.cool < .45f ? 1.35f : .9f); r.draw3(M_BOT_EYE); r.mset("emit", 1);
                    if (b.boss) r.draw3(M_BOSS_EXTRA, MatrixRotateZ(tm * .8f));
                    r.meshEnd();
                });
                r.halo(g, halos, { b.x + cosf(ang) * .16f * sc, b.y + sinf(ang) * .16f * sc, z }, .2f * sc, { 255, 30, 20, (unsigned char)(b.hurt > 0 ? 200 : b.cool < .45f ? 150 : 80) });
            }
            for (auto& o : orbs) {
                add(o.x, o.y, [&r, &o] { r.place(o.x, o.y, o.z, 0, 1); r.meshBegin(); r.draw3(M_ORB, MatrixScale(.04f, .04f, .04f)); r.meshEnd(); });
                r.halo(g, halos, { o.x, o.y, o.z }, .2f, { 255, 60, 40, 230 });
            }
            for (auto& s : sparks) r.halo(g, halos, s.first, .1f + s.second * .35f, { 255, 180, 70, (unsigned char)Clamp(s.second * 600, 0, 220) });
        };
        r.renderWorld(g, extra, false);
        // silah
        int W = r.rt.texture.width, H = r.rt.texture.height; BeginTextureMode(r.rt);
        float F = (float)H, D = .42f, bobX = sinf(g.bob * .5f) * .012f, bobY = fabsf(cosf(g.bob * .5f)) * .012f;
        auto P = [&](float x, float y, float d) { return v3(d, (x * W - W * .5f) * d / F, .5f - (y * H - H * .5f) * d / F); };
        V3 at = P(.70f + bobX, .80f + bobY + recoil * .03f, D - recoil * .03f);
        r.mset2("camPos", 0, 0); r.mset2("camDir", 1, 0); r.mset("focal", F); r.mset("horizon", H * .5f); r.mset("eye", .5f); r.propMode(); r.mset("viewMode", 1);
        r.mset("lamp", .9f + flash); r.mset("flicker", 1); r.mset3("lightCol", .55f, .9f, 1.0f); r.mset3("ambient", .22f, .26f, .32f); r.mset3("flamePos", at.x + .05f, at.y - .12f, at.z + .25f);
        r.place(at.x, at.y, at.z, -.20f, .9f); r.meshBegin(); r.draw3(M_GUN, MatrixRotateX(-.08f - recoil * .18f)); r.meshEnd(); r.mset("viewMode", 0);
        if (flash > 0) { V3 m = P(.625f + bobX, .70f + bobY, D); Vector2 s{ W * .5f + m.y / m.x * F, H * .5f + (.5f - m.z) / m.x * F }; BeginBlendMode(BLEND_ADDITIVE); DrawCircleGradient((int)s.x, (int)s.y, H * .07f * flash, Fade({ 120, 255, 240, 255 }, flash), BLANK); DrawLineEx(s, { W * .5f, H * .5f }, H * .006f * flash, Fade({ 120, 255, 240, 255 }, flash * .8f)); EndBlendMode(); }
        EndTextureMode();
    }
};
