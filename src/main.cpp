// GULYABANİ Remake — © Destroy Holding
#define PL_MPEG_IMPLEMENTATION
#include "ui.h"

// Penceresiz mantık testi: bölümler bitirilebiliyor mu, yapay zekâ takılıyor mu?
static int selftest() {
    snd.muted = true; profile.enabled = false; SetRandomSeed(1234); int fail = 0;
    for (int ch = 1; ch <= LAST_CHAPTER; ch++) for (int d = 0; d < 3; d++) {
        for (int i = 0; i < 100; i++) { Game g; g.load(ch, d); int un = 0; if (!g.completable(&un)) fail++; if (un) { printf("  unreachable objects: %d\n", un); fail++; } if (ch == 1 && !g.secretReachable()) fail++; if (i == 0) printf("chapter %d diff %d\n", ch, d); }
        Game g; g.load(ch, d); std::set<int> visited; int deaths = 0, checks = 0;
        for (int f = 0; f < 60 * 600; f++) { // 10 dakika
            if (f == 60 * 300) g.hunt = true;
            g.hidden = (f / 1800) % 2 ? 0 : -1; if (f % 3600 == 0) { Vector2 s = g.safeSpot(frand(2, 33), frand(3, 28)); g.px = s.x; g.py = s.y; } g.t += 1 / 60.f; g.updateEnemy(1 / 60.f); g.updateAmbience(1 / 60.f);
            visited.insert((int)g.ey * 100 + (int)g.ex); checks += g.mode == M_CHECK;
            for (auto e : g.events) if (e == E_DEATH) { deaths++; Vector2 s = g.safeSpot(30, 28); g.ex = s.x; g.ey = s.y; g.alert = 0; }
            g.events.clear();
            if (!std::isfinite(g.ex) || g.solid(g.ex, g.ey)) { printf("enemy in wall\n"); return 1; }
        }
        printf("  enemy visited %zu cells, deaths %d, check frames %d\n", visited.size(), deaths, checks);
        if (visited.size() < 40) fail++;
        g.hunt = true; g.keys.insert("kapi_a"); g.run.ring = true; g.run.notes = 7; g.run.amulet = 5; g.save(); Game h; if (!h.restore() || h.chapter != ch || !h.keys.count("kapi_a") || h.search.size() != g.search.size() || !h.run.ring || h.run.notes != 7 || h.run.amulet != 5) { printf("save/restore failed\n"); fail++; }
        remove(Game::saveFile().c_str());
    }
    printf("selftest: %s (%d)\n", fail ? "FAIL" : "OK", fail); return fail ? 1 : 0;
}

int main(int argc, char** argv) {
    string arg = argc > 1 ? argv[1] : "";
    if (arg == "--selftest") return selftest();
    string shots = arg == "--shots" && argc > 2 ? argv[2] : "";
    cfg.load();
    if (!shots.empty()) { cfg.fullscreen = false; cfg.vsync = false; }
    SetConfigFlags(FLAG_WINDOW_RESIZABLE | (cfg.vsync ? FLAG_VSYNC_HINT : 0));
    SetTraceLogLevel(LOG_WARNING);
    InitWindow(1280, 720, "GULYABANİ Remake");
    SetExitKey(KEY_NULL); InitAudioDevice(); snd.makeSynths(); Robalien::synths();
    if (shots.empty()) profile.load(); else profile.enabled = false;
    if (FileExists(asset("img/icon.png").c_str())) { Image ic = LoadImage(asset("img/icon.png").c_str()); ImageFormat(&ic, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8); SetWindowIcon(ic); UnloadImage(ic); }
    setLanguage(cfg.lang);
    {
        App app; app.r.init(); app.applyWindow();
        if (!app.video.open("logo", false)) app.go(S_DISCLAIMER); else app.go(S_LOGO);
        int frame = 0;
        while (!WindowShouldClose() && !app.quit) {
            float dt = std::min(GetFrameTime(), .05f);
            if (!shots.empty()) { // otomatik ekran görüntüsü turu
                dt = 1 / 30.f; int s = frame / 40, f = frame % 40;
                if (f == 0) {
                    app.video.close(); Game& g = app.g;
                    if (s == 0) app.go(S_MENU);
                    auto view = [&](float x, float y, float tx, float ty, bool lamp = true) { g.px = x; g.py = y; g.pa = atan2f(ty - y, tx - x); g.lamp = lamp; g.graveSeen = true; g.ex = 1.5f; g.ey = 1.5f; app.go(S_PLAY); };
                    auto front = [&](int cx, int cy) { // furniture'un önündeki boş hücre
                        const int d[4][2] = { {0,1},{1,0},{0,-1},{-1,0} };
                        for (auto& q : d) if (g.cellAt(cx + q[0], cy + q[1]) == C_EMPTY) { view(cx + .5f + q[0] * 1.15f, cy + .5f + q[1] * 1.15f, cx + .5f, cy + .5f); return; }
                        view(cx + .5f, cy + 1.5f, cx + .5f, cy + .5f); };
                    if (s == 1) { g.load(1, 0); g.lamp = true; g.ex = 1.5f; g.ey = 5.5f; app.go(S_PLAY); }
                    if (s == 2) { g.load(1, 0); g.px = 5.5f; g.py = 1.5f; g.pa = PI * .8f; g.lamp = true; app.go(S_PLAY); }
                    if (s == 3 || s == 4 || s == 5 || s == 6) { g.load(1, 0); int k = s - 3; if (k >= (int)g.search.size()) k = 0; front(g.search[k].x, g.search[k].y); if (s == 4) { g.search[k].opened = true; g.search[k].open = 1; } }
                    if (s == 7) { g.load(1, 0); g.hidden = 0; g.px = g.hides[0].x + .5f; g.py = g.hides[0].y + .5f; g.pa = PI / 2; app.go(S_PLAY); }
                    if (s == 8) { g.load(3, 0); g.lamp = true; app.go(S_PLAY); }
                    if (s == 9) { g.load(3, 0); view(8.5f, 8.6f, 8.5f, 11.5f); }
                    if (s == 10) { g.load(3, 0); view(34.5f, 30.6f, 34.5f, 33.5f); }
                    if (s == 11) { g.load(4, 0); g.lamp = true; app.go(S_PLAY); }
                    if (s == 12) { g.load(4, 0); view(33.5f, 29.4f, 33.5f, 32.5f); }
                    if (s == 13) { g.load(5, 0); g.lamp = true; app.go(S_PLAY); }
                    if (s == 14) { g.load(5, 0); view(16.5f, 18.5f, 16.5f, 15.5f); }
                    if (s == 15) { g.load(3, 0); g.choice = CH_MAN; g.choiceProp = 0; app.go(S_CHOICE); }
                    if (s == 16) { app.endCard = END_PEACE; app.go(S_ENDCARD); }
                    if (s == 17) { app.go(S_ENDINGS); }
                    if (s == 18) { app.go(S_ACH); }
                    if (s == 19) { app.go(S_CHAPTERS); }
                    if (s == 20 || s == 21) { app.startRobalien(true); }
                    if (s == 22) { g.load(2, 0); g.px = 9.3f; g.py = 10.6f; g.pa = atan2f(11.5f - g.py, 10.5f - g.px); g.lamp = true; g.pitch = -.2f; g.graveSeen = true; g.ex = 25.5f; g.ey = 25.5f; app.go(S_PLAY); }
                    if (s >= 23) break;
                }
                if (app.screen == S_PLAY) { app.st = 0; app.g.flicker = 1; app.g.lampAnim = app.g.lamp ? 1 : 0; }
                if (app.screen == S_DEATH) app.st = .5f;
                if (app.screen == S_DISCLAIMER) app.st = s == 19 ? 3.0f : 12.0f;
                if (app.screen == S_GRAVE) { app.g.lampAnim = s == 22 || s == 23 ? 1 : 0; app.g.flicker = 1; } if (app.screen == S_GRAVE) app.st = s == 22 ? 1.9f : s == 23 ? 3.0f : s == 24 ? 4.1f : 4.9f;
                BeginDrawing(); ClearBackground(BLACK); app.frame(dt); EndDrawing();
                if (f == 38) { Image im = LoadImageFromScreen(); ExportImage(im, (shots + "/shot" + std::to_string(s) + ".png").c_str()); UnloadImage(im); }
                frame++; continue;
            }
            snd.update(dt);
            BeginDrawing(); ClearBackground(BLACK); app.frame(dt); EndDrawing();
        }
        app.video.close(); cfg.save();
    }
    CloseAudioDevice(); CloseWindow();
    return 0;
}
