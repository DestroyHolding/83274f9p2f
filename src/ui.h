// Menüler, ara sahneler, ayarlar ve gizli Cold Files ekranı.
#pragma once
#include "robalien.h"

enum Screen { S_LOGO, S_DISCLAIMER, S_MENU, S_DIFF, S_SETTINGS, S_AUDIO, S_GFX, S_CONTROLS, S_LANG, S_STORY, S_VIDEO, S_LOADING, S_PLAY, S_PAUSE, S_CHOICE, S_LORE, S_JUMP, S_GRAVE, S_DEATH, S_END, S_CREDITS, S_SECRET,
    S_CHAPTERS, S_ENDINGS, S_ACH, S_ENDCARD, S_ROBALIEN };

struct MenuItem { string label; std::function<void()> act; std::function<void(int)> adj; };

struct App {
    Screen screen = S_LOGO, settingsReturn = S_MENU;
    Game g; Renderer r; Video video; Robalien robo;
    bool roboFromMenu = false; int endCard = 0, pickChapter = 2; float toastT = 0;
    int loadChapter = 1, sel = 0, page = 0, rebinding = -1, cfOpen = -1, cfSel = 0;
    float st = 0, saveT = 0; // ekranda geçen süre
    bool quit = false, hasSave = false;
    vector<string> pages; std::function<void()> next; string storyMusic;
    vector<Texture2D> slides; Vector2 cursor{ 640, 520 }, vm{ 0, 0 };
    float uiScale = 1;

    void go(Screen s) {
        screen = s; st = 0; sel = 0;
        if (s == S_PLAY || s == S_ROBALIEN) DisableCursor(); else EnableCursor();
        if (s == S_MENU) { hasSave = FileExists(Game::saveFile().c_str()); snd.silence(); if (!video.plm || !video.audio.empty()) video.open("mainmenu", true, false); }
    }
    void story(const vector<string>& p, const string& music, std::function<void()> then) { pages = p; page = 0; storyMusic = music; next = then; snd.silence(); go(S_STORY); }
    void toMenu() { video.close(); go(S_MENU); }
    void startChapter(int ch) {
        int d = g.diff; Run run = g.run; loadChapter = ch; video.close(); snd.silence();
        next = [this, ch, d, run] { g.run = run; g.load(ch, d); g.save(); g.save(Game::chapterFile(ch)); profile.reach(ch); saveT = 2; go(S_PLAY); };
        go(S_LOADING);
    }
    void newGame(int d) {
        g = Game(); g.diff = d; remove(Game::saveFile().c_str()); video.close();
        story(TList("oc"), "narration.mp3", [this] {
            snd.silence(); next = [this] { startChapter(1); };
            if (video.open("cutscene", false)) go(S_VIDEO); else next();
        });
    }
    // Bölüm seçimi: o bölüme ilk girildiği andaki tercihlerle devam eder.
    void playChapter(int ch) {
        video.close();
        if (g.restore(Game::chapterFile(ch))) { g.save(); snd.silence(); go(S_PLAY); }
        else { int d = g.diff; g = Game(); g.diff = d; startChapter(ch); }
    }
    void chapterDone() {
        int ch = g.chapter;
        const int A[] = { ACH_CH1, ACH_CH2, ACH_CH3, ACH_CH4 };
        if (ch >= 1 && ch <= 4) profile.unlock(A[ch - 1]);
        if (!g.usedHide) profile.unlock(ACH_NOHIDE);
        if (ch == 3 && g.run.metMan && !g.run.savedMan) g.run.leftMan = true;
        if (ch == 3 && g.run.leftMan) profile.unlock(ACH_LEAVEMAN);
        if (ch == 1) slides = { Renderer::tex("cutscene1.png", true), Renderer::tex("cutscene2.png", true), Renderer::tex("cutscene3.png", true), Renderer::tex("cutscene4.png", true), Renderer::tex("cutscene5.png", true) };
        auto pages_ = TList("ch" + std::to_string(ch) + "To" + std::to_string(ch + 1));
        if (ch == 3 && g.run.savedMan) for (auto& s : TList("ch3ToMan")) pages_.push_back(s);
        profile.reach(ch + 1);
        // sonraki bölümün başlangıcı hemen kaydedilir; ara sahnede çıkılsa da ilerleme kaybolmaz
        { Game n; n.run = g.run; n.load(ch + 1, g.diff); n.save(); n.save(Game::chapterFile(ch + 1)); }
        int nx = ch + 1;
        story(pages_, ch == 1 ? "" : "narration.mp3", [this, nx] { startChapter(nx); });
    }
    void finishGame() {
        int e = g.ending < 0 ? escapeEnding(g.run) : g.ending; endCard = e;
        remove(Game::saveFile().c_str()); snd.silence(); snd.play(e == END_PEACE || e == END_TWO || e == END_ESCAPE || e == END_ASH ? "escape.mp3" : "sting", 1);
        profile.ending(e); if (g.diff == D_INSANE) profile.unlock(ACH_INSANE);
        story(TList(string("end_") + END_ID[e]), "narration.mp3", [this] { go(S_ENDCARD); });
    }
    void startRobalien(bool fromMenu) { roboFromMenu = fromMenu; video.close(); snd.silence(); robo.start(); robo.g.diff = fromMenu ? D_NORMAL : g.diff; go(S_ROBALIEN); }

    // ── Ortak çizim ─────────────────────────────────────────────────────────
    void beginUi() {
        uiScale = std::min(GetScreenWidth() / 1280.f, GetScreenHeight() / 720.f);
        Camera2D c{}; c.zoom = uiScale; c.offset = { (GetScreenWidth() - 1280 * uiScale) / 2, (GetScreenHeight() - 720 * uiScale) / 2 };
        Vector2 m = GetMousePosition(); vm = { (m.x - c.offset.x) / uiScale, (m.y - c.offset.y) / uiScale };
        BeginMode2D(c);
    }
    static void dim(float a) { DrawRectangle(-2000, -2000, 5280, 4720, Fade(BLACK, a)); }
    void menu(const vector<MenuItem>& items, float y, float gap = 48, float size = 30, float width = 560) {
        int n = (int)items.size(); if (!n) return; sel = (sel + n) % n;
        if (IsKeyPressed(KEY_UP) || IsKeyPressed(KEY_W) || padHit(GAMEPAD_BUTTON_LEFT_FACE_UP) || gStickY < 0) { sel = (sel + n - 1) % n; snd.play("click", .5f); }
        if (IsKeyPressed(KEY_DOWN) || IsKeyPressed(KEY_S) || padHit(GAMEPAD_BUTTON_LEFT_FACE_DOWN) || gStickY > 0) { sel = (sel + 1) % n; snd.play("click", .5f); }
        bool moved = fabsf(GetMouseDelta().x) + fabsf(GetMouseDelta().y) > 0, click = IsMouseButtonPressed(MOUSE_BUTTON_LEFT), over = false;
        for (int i = 0; i < n; i++) {
            Rectangle rc{ 640 - width / 2, y + i * gap - 4, width, gap - 4 };
            if (CheckCollisionPointRec(vm, rc)) { if (moved || click) sel = i; over = over || sel == i; }
            bool on = i == sel;
            if (on) { DrawRectangleRec(rc, Fade({ 122, 0, 0, 255 }, .35f)); DrawRectangleLinesEx(rc, 1, Fade({ 200, 60, 40, 255 }, .8f)); }
            float fs = size; while (textW(items[i].label, fs) > width - 20 && fs > 14) fs -= 1;
            textC(items[i].label, 640, y + i * gap + (gap - 8 - fs) / 2 - 2, fs, on ? Color{ 255, 236, 200, 255 } : Color{ 175, 160, 140, 255 });
        }
        int dir = 0;
        if (IsKeyPressed(KEY_LEFT) || IsKeyPressed(KEY_A) || padHit(GAMEPAD_BUTTON_LEFT_FACE_LEFT) || gStickX < 0) dir = -1;
        if (IsKeyPressed(KEY_RIGHT) || IsKeyPressed(KEY_D) || padHit(GAMEPAD_BUTTON_LEFT_FACE_RIGHT) || gStickX > 0) dir = 1;
        MenuItem it = items[sel];
        if (it.adj && dir) { it.adj(dir); snd.play("click", .6f); cfg.save(); }
        else if (uiAccept() || (click && over)) {
            snd.play("click", .8f);
            if (it.adj) { it.adj(click && vm.x < 640 ? -1 : 1); cfg.save(); } else if (it.act) it.act();
        }
    }
    bool advance() { return st > .25f && (uiAccept() || IsMouseButtonPressed(MOUSE_BUTTON_LEFT) || IsKeyPressed(cfg.keys[A_USE])); }
    static string pct(float v) { return std::to_string((int)roundf(v * 100)) + "%"; }
    static string onoff(bool b) { return T(b ? "on" : "off"); }

    // ── Ekranlar ────────────────────────────────────────────────────────────
    void mainMenu() {
        video.draw(true); snd.loop("menu.mp3", .8f);
        beginUi(); dim(.35f);
        textC("GULYABANİ", 640, 34, 90, { 214, 190, 150, 255 });
        textC("R E M A K E", 640, 128, 24, { 190, 52, 36, 255 });
        vector<MenuItem> m;
        if (hasSave) m.push_back({ T("btnContinue"), [this] { video.close(); if (g.restore()) { snd.silence(); go(S_PLAY); } else { hasSave = false; remove(Game::saveFile().c_str()); go(S_MENU); } } });
        m.push_back({ T("btnGameMode"), [this] { go(S_DIFF); } });
        if (profile.chapters > 1) m.push_back({ T("m_chapters"), [this] { pickChapter = profile.chapters; go(S_CHAPTERS); } });
        m.push_back({ T("m_endings") + "  " + std::to_string(Profile::bits(profile.ends)) + "/" + std::to_string(END_COUNT), [this] { go(S_ENDINGS); } });
        m.push_back({ T("m_ach") + "  " + std::to_string(Profile::bits(profile.ach)) + "/" + std::to_string(ACH_COUNT), [this] { go(S_ACH); } });
        m.push_back({ T("btnLore"), [this] { story(TList("lorePrimer"), "menu.mp3", [this] { toMenu(); }); } });
        m.push_back({ T("btnSettings"), [this] { settingsReturn = S_MENU; go(S_SETTINGS); } });
        m.push_back({ T("btnCredits"), [this] { go(S_CREDITS); } });
        if (cfg.secretFound) m.push_back({ T("secretMenu"), [this] { settingsReturn = S_MENU; openSecret(); } });
        if (profile.robalien) m.push_back({ "ROBALIEN", [this] { startRobalien(true); } });
        m.push_back({ T("quit"), [this] { quit = true; } });
        float gap = std::min(48.f, 490.f / m.size());
        menu(m, 176, gap, std::min(28.f, gap - 16), 520);
        textC(T("mmfoot"), 640, 672, 20, { 150, 130, 110, 255 });
        EndMode2D();
    }
    void difficulty() {
        video.draw(true); snd.loop("menu.mp3", .8f); beginUi(); dim(.65f);
        textC(T("diffTitle"), 640, 130, 48, RAYWHITE);
        menu({ { T("diffNormal"), [this] { newGame(0); } }, { T("diffHard"), [this] { newGame(1); } }, { T("diffInsane"), [this] { newGame(2); } }, { T("btnGameModeBack"), [this] { go(S_MENU); } } }, 250, 62, 34);
        const char* desc[] = { "diffNormalDesc", "diffHardDesc", "diffInsaneDesc" };
        if (screen == S_DIFF && sel < 3) textBlock(T(desc[sel]), 640, 540, 24, 900, GRAY);
        if (screen == S_DIFF && uiBack()) go(S_MENU);
        EndMode2D();
    }
    void backdrop() { if (settingsReturn == S_PAUSE) { r.present(0); } else video.draw(true); }
    void applyWindow() {
        const int S[3][2] = { {1280,720},{1600,900},{1920,1080} };
        bool is = IsWindowState(FLAG_BORDERLESS_WINDOWED_MODE);
        if (cfg.fullscreen != is) ToggleBorderlessWindowed();
        if (!cfg.fullscreen) { int i = cfg.windowSize % 3; SetWindowSize(S[i][0], S[i][1]); int mon = GetCurrentMonitor(); Vector2 p = GetMonitorPosition(mon); SetWindowPosition((int)p.x + std::max(0, (GetMonitorWidth(mon) - S[i][0]) / 2), (int)p.y + std::max(30, (GetMonitorHeight(mon) - S[i][1]) / 2)); }
        if (cfg.vsync) SetWindowState(FLAG_VSYNC_HINT); else ClearWindowState(FLAG_VSYNC_HINT);
        SetTargetFPS(cfg.fpsLimit);
    }
    void settings() {
        backdrop(); beginUi(); dim(.75f);
        auto step = [](float& v, int d, float s, float lo, float hi) { v = Clamp(roundf((v + d * s) / s) * s, lo, hi); };
        vector<MenuItem> m; string title = T("settingsTitle"); Screen back = S_SETTINGS; float y = 160, gap = 48;
        if (screen == S_SETTINGS) {
            back = settingsReturn; y = 220; gap = 60;
            m = { { T("set_audio"), [this] { go(S_AUDIO); } }, { T("set_gfx"), [this] { go(S_GFX); } }, { T("set_ctrl"), [this] { go(S_CONTROLS); } }, { T("btnSettingsLang"), [this] { go(S_LANG); } } };
        } else if (screen == S_AUDIO) {
            title = T("set_audio"); y = 220; gap = 60;
            m = { { T("master") + ":  < " + pct(cfg.master) + " >", {}, [=](int d) { step(cfg.master, d, .05f, 0, 1); } },
                  { T("music") + ":  < " + pct(cfg.music) + " >", {}, [=](int d) { step(cfg.music, d, .05f, 0, 1); } },
                  { T("sfx") + ":  < " + pct(cfg.sfx) + " >", {}, [=](int d) { step(cfg.sfx, d, .05f, 0, 1); } },
                  { T("subtitles") + ":  " + onoff(cfg.subtitles), {}, [](int) { cfg.subtitles = !cfg.subtitles; } } };
        } else if (screen == S_GFX) {
            title = T("set_gfx"); y = 140;
            const char* sizes[] = { "1280×720", "1600×900", "1920×1080" };
            m = { { T("fullscreen") + ":  " + onoff(cfg.fullscreen), {}, [this](int) { cfg.fullscreen = !cfg.fullscreen; applyWindow(); } },
                  { T("winsize") + ":  < " + sizes[cfg.windowSize % 3] + " >", {}, [this](int d) { cfg.windowSize = (cfg.windowSize + d + 3) % 3; applyWindow(); } },
                  { T("vsync") + ":  " + onoff(cfg.vsync), {}, [this](int) { cfg.vsync = !cfg.vsync; applyWindow(); } },
                  { T("fps") + ":  < " + (cfg.fpsLimit ? std::to_string(cfg.fpsLimit) : T("unlimited")) + " >", {}, [this](int d) { const int F[] = { 0,30,60,120,144,240 }; int i = 0; for (int k = 0; k < 6; k++) if (F[k] == cfg.fpsLimit) i = k; cfg.fpsLimit = F[(i + d + 6) % 6]; applyWindow(); } },
                  { T("rscale") + ":  < " + pct(cfg.renderScale) + " >", {}, [=](int d) { step(cfg.renderScale, d, .25f, .5f, 2.f); } },
                  { T("fov") + ":  < " + std::to_string((int)cfg.fov) + "° >", {}, [=](int d) { step(cfg.fov, d, 2, 56, 100); } },
                  { T("brightness") + ":  < " + pct(cfg.brightness) + " >", {}, [=](int d) { step(cfg.brightness, d, .1f, .5f, 1.8f); } },
                  { T("grain") + ":  < " + pct(cfg.grain) + " >", {}, [=](int d) { step(cfg.grain, d, .25f, 0, 1.5f); } },
                  { T("flashes") + ":  " + onoff(cfg.flashes), {}, [](int) { cfg.flashes = !cfg.flashes; } },
                  { T("gulaModel") + ":  < " + (cfg.model3d ? string("3D") : T("gulaClassic")) + " >", {}, [](int) { cfg.model3d = !cfg.model3d; } } };
        } else if (screen == S_CONTROLS) {
            title = T("set_ctrl"); y = 100; gap = 39;
            for (int i = 0; i < A_COUNT; i++) m.push_back({ T("act_" + std::to_string(i)) + ":  " + keyName(cfg.keys[i]), [this, i] { rebinding = i; } });
            m.push_back({ T("sens") + ":  < " + pct(cfg.sens) + " >", {}, [=](int d) { step(cfg.sens, d, .1f, .2f, 3.f); } });
            m.push_back({ T("inverty") + ":  " + onoff(cfg.invertY), {}, [](int) { cfg.invertY = !cfg.invertY; } });
            m.push_back({ T("reset"), [] { Settings d; memcpy(cfg.keys, d.keys, sizeof d.keys); cfg.save(); } });
        } else {
            title = T("langTitle"); y = 110; gap = 44;
            for (int i = 0; i < 11; i++) m.push_back({ string(LANG_NAMES[i]) + (cfg.lang == LANGS[i] ? "  •" : ""), [i] { setLanguage(LANGS[i]); cfg.save(); } });
        }
        textC(title, 640, 40, 40, RAYWHITE);
        m.push_back({ T("btnGameModeBack"), [this, back] { go(back); } });
        Screen was = screen;
        if (rebinding >= 0) {
            textC(T("act_" + std::to_string(rebinding)), 640, 300, 36, GOLD); textC(T("presskey"), 640, 370, 26, GRAY);
            int k = GetKeyPressed();
            if (k == KEY_ESCAPE || padHit(GAMEPAD_BUTTON_RIGHT_FACE_RIGHT)) rebinding = -1;
            else if (k && k != KEY_ENTER) { for (int i = 0; i < A_COUNT; i++) if (cfg.keys[i] == k) cfg.keys[i] = cfg.keys[rebinding]; cfg.keys[rebinding] = k; rebinding = -1; cfg.save(); }
        } else {
            menu(m, y, gap, screen == S_CONTROLS ? 24 : 28, 720);
            if (screen == was && uiBack()) go(back);
        }
        if (screen == S_CONTROLS) textBlock(T("padhelp"), 640, 652, 17, 1180, GRAY);
        EndMode2D();
    }
    void storyScreen() {
        if (!storyMusic.empty()) snd.loop(storyMusic, .8f, false);
        if (!slides.empty()) { Texture2D t = slides[page % slides.size()]; if (t.id) DrawTexturePro(t, { 0, 0, (float)t.width, (float)t.height }, { 0, 0, (float)GetScreenWidth(), (float)GetScreenHeight() }, { 0, 0 }, 0, Fade(WHITE, std::min(st, .5f))); }
        beginUi(); if (!slides.empty()) DrawRectangle(-2000, 440, 5280, 2000, Fade(BLACK, .75f));
        if (page >= (int)pages.size()) { EndMode2D(); finishStory(); return; }
        int chars = (int)(st * 45);
        float size = slides.empty() ? 30 : 26;
        float h = wrapText(pages[page], size, 1000).size() * size * 1.32f;
        textBlock(pages[page], 640, slides.empty() ? 360 - h / 2 : 465, size, 1000, { 222, 208, 184, 255 }, chars);
        textC(std::to_string(page + 1) + " / " + std::to_string(pages.size()) + "     " + T("continue_hint"), 640, 678, 18, GRAY);
        EndMode2D();
        if (uiBack()) finishStory();
        else if (advance()) { if (chars < GetCodepointCount(pages[page].c_str())) st = 1000; else { page++; st = 0; } }
    }
    void finishStory() {
        snd.silence(); snd.restart("narration.mp3");
        rlDrawRenderBatchActive(); for (auto& t : slides) if (t.id) UnloadTexture(t);
        slides.clear(); auto n = next; if (n) n();
    }
    void videoScreen(float dt) {
        video.update(dt); video.draw(); beginUi();
        if (screen == S_VIDEO && cfg.subtitles) {
            for (auto& s : TList("sub")) {
                auto p = split(s, '|'); if (p.size() < 4) continue;
                if (video.time >= atof(p[0].c_str()) && video.time <= atof(p[1].c_str())) {
                    DrawRectangle(90, 560, 1100, 130, Fade(BLACK, .6f)); textC(p[2], 640, 568, 22, GOLD); textBlock(p[3], 640, 600, 22, 1050, RAYWHITE);
                }
            }
        }
        textC(T("skip_hint"), 1140, 14, 16, Fade(GRAY, .7f)); EndMode2D();
        bool skip = st > .5f && (uiAccept() || uiBack() || IsMouseButtonPressed(MOUSE_BUTTON_LEFT));
        if (video.done || skip) {
            video.close();
            if (screen == S_LOGO) go(S_DISCLAIMER);
            else next();
        }
    }
    void loadingScreen() {
        beginUi();
        textC(T("loadChapterPrefix") + " " + std::to_string(loadChapter), 640, 240, 40, { 170, 50, 36, 255 });
        textC(T("loadSubCh" + std::to_string(loadChapter)), 640, 300, 26, GRAY);
        textBlock(T(loadChapter <= 2 ? "loadHint" : "loadHint" + std::to_string(loadChapter)), 640, 390, 24, 900, { 210, 190, 160, 255 });
        DrawRectangle(440, 540, 400, 6, Fade(GRAY, .3f)); DrawRectangle(440, 540, (int)(400 * std::min(1.f, st / 2.2f)), 6, MAROON);
        EndMode2D();
        if (st > 2.2f) { auto n = next; n(); }
    }
    string objective() const {
        if (g.chapter <= 2) return T("hudKey") + ": " + T(g.hunt && (g.keys.count("main_key") || g.keys.count("gate_key")) ? "keyFound" : "keyNeeded");
        if (g.chapter == 3) { int n = g.litCount(PR_LANTERN); return n < 3 ? T("obj_lanterns") + ": " + std::to_string(n) + "/3" : T("obj_gate"); }
        if (g.chapter == 4) return g.halves() < 2 ? T("obj_halves") + ": " + std::to_string(g.halves()) + "/2" : T("obj_crypt");
        int n = g.litCount(PR_BRAZIER); return n < 3 ? T("obj_braziers") + ": " + std::to_string(n) + "/3" : T("obj_final");
    }
    void hud() {
        beginUi();
        text(T("hudNotes") + ": " + std::to_string(g.notesGot) + "/" + std::to_string(g.notes.size()), 24, 18, 22, { 200, 185, 160, 220 });
        text(objective(), 24, 46, 22, g.hunt ? GOLD : Color{ 200, 185, 160, 220 });
        text(T("hudBattery") + ": " + std::to_string((int)g.battery) + "%  [" + std::to_string(g.batteries) + "]", 24, 74, 22, g.battery > 50 ? Color{ 120, 220, 120, 220 } : g.battery > 20 ? Color{ 235, 190, 60, 230 } : Color{ 240, 70, 60, 240 });
        if (g.run.amulet) text(T("hudAmulet") + ": " + std::to_string(g.run.amuletCount()) + "/3", 24, 102, 22, { 90, 210, 190, 230 });
        if (g.hidden < 0 && g.hideAnim <= 0) { // nişan noktası: bakılan şey etkileşime açıksa büyür
            bool on = g.look().kind != T_NONE;
            DrawCircle(640, 360, on ? 3.5f : 2.f, Fade(on ? Color{ 255, 214, 130, 255 } : RAYWHITE, on ? .95f : .4f));
            if (on) DrawRing({ 640, 360 }, 9, 11, 0, 360, 32, Fade({ 255, 214, 130, 255 }, .6f));
        }
        if (g.capT > 0 && !g.capTitle.empty()) { // bulunan eşya: ekran açılmadan altta
            float a = std::min(1.f, g.capT);
            float h1 = wrapText(g.capTitle, 26, 860).size() * 26 * 1.32f, h2 = wrapText(g.capBody, 20, 860).size() * 20 * 1.32f, top = 600 - h1 - h2 - 12;
            DrawRectangle(190, (int)top - 10, 900, (int)(h1 + h2 + 24), Fade(BLACK, .66f * a)); DrawRectangle(190, (int)top - 10, 4, (int)(h1 + h2 + 24), Fade({ 190, 60, 36, 255 }, a));
            textBlock(g.capTitle, 640, top, 26, 860, Fade({ 240, 200, 110, 255 }, a));
            textBlock(g.capBody, 640, top + h1 + 4, 20, 860, Fade({ 226, 212, 190, 255 }, a));
        }
        if (g.stam < 99) { DrawRectangle(490, 690, 300, 6, Fade(BLACK, .6f)); DrawRectangle(490, 690, (int)(3 * g.stam), 6, g.exhausted ? MAROON : Color{ 190, 160, 110, 255 }); }
        if (g.hidden >= 0) {
            string h = T("holdbreath"); size_t p = h.find("{k}"); if (p != string::npos) h.replace(p, 3, keyName(cfg.keys[A_RUN]));
            if (g.mode == M_CHECK && dist2d(g.ex, g.ey, g.px, g.py) < 3.5f) textC(h, 640, 560, 30, Fade({ 255, 90, 70, 255 }, .7f + .3f * sinf(st * 9)));
            DrawRectangle(540, 672, (int)(2 * g.breath), 5, SKYBLUE);
        }
        string p = g.prompt(); if (!p.empty()) textC(p, 640, 626, 26, { 240, 220, 180, 255 });
        if (g.msgT > 0) textBlock(g.msg, 640, 120, 24, 1000, Fade({ 240, 200, 170, 255 }, std::min(1.f, g.msgT)));
        if (g.mode == M_CHASE && g.alert > .8f && fmodf((float)GetTime(), 3.f) < .45f) {
            auto w = TList("horrorWatch"); if (!w.empty()) { int i = (int)(GetTime() / 3) % (int)w.size(); textC(w[i], 640 + frand(-4, 4), 220 + frand(-4, 4), 44, Fade({ 170, 10, 10, 255 }, .8f)); }
        }
        if (saveT > 0) text(T("savingText"), 1100, 680, 20, Fade(GRAY, std::min(1.f, saveT)));
        EndMode2D();
    }
    void handleEvents() {
        vector<Event> ev; ev.swap(g.events);
        for (Event e : ev) {
            if (screen != S_PLAY && screen != S_CHOICE && screen != S_LORE) break;
            if (e == E_SAVE) { g.save(); saveT = 2.5f; }
            else if (e == E_DEATH) { snd.silence(); snd.stop("lamp.mp3"); snd.play("death.mp3"); snd.play("jumpscare1.mp3"); snd.play("jumpscare4.mp3", 1, .8f); snd.play("scream", 1); go(S_DEATH); return; }
            else if (e == E_CHAPTER_END) { chapterDone(); return; }
            else if (e == E_ESCAPE) { finishGame(); return; }
            else if (e == E_CHOICE) go(S_CHOICE);
            else if (e == E_LORE) go(S_LORE);
            else if (e == E_JUMPSCARE) { snd.play("jumpscare" + std::to_string(GetRandomValue(1, 4)) + ".mp3"); go(S_JUMP); }
            else if (e == E_GRAVE) { profile.unlock(ACH_GRAVE); go(S_GRAVE); }
            else if (e == E_SECRET) { cfg.secretFound = true; cfg.save(); profile.unlock(ACH_COLD); settingsReturn = S_PLAY; openSecret(); return; }
            else if (e == E_ROBALIEN) { startRobalien(false); return; }
        }
    }
    void play(float dt) {
        if (st > .15f) g.update(dt); else GetMouseDelta();
        saveT -= dt;
        r.renderWorld(g); r.present(g.fear); r.drawOverlay(g); hud();
        if (IsKeyPressed(KEY_ESCAPE) || IsKeyPressed(KEY_P) || padHit(GAMEPAD_BUTTON_MIDDLE_RIGHT) || (!IsWindowFocused() && st > 1)) { go(S_PAUSE); return; }
        handleEvents();
    }
    void frozen() { r.renderWorld(g); r.present(g.fear * .5f); }
    void pause() {
        frozen(); beginUi(); dim(.7f); textC(T("pauseTitle"), 640, 170, 52, RAYWHITE);
        textC(objective(), 640, 240, 22, GOLD);
        menu({ { T("btnPauseResume"), [this] { go(S_PLAY); } }, { T("btnPauseSettings"), [this] { settingsReturn = S_PAUSE; go(S_SETTINGS); } }, { T("btnPauseMenu"), [this] { toMenu(); } } }, 300, 62, 32);
        if (screen == S_PAUSE && (IsKeyPressed(KEY_ESCAPE) || padHit(GAMEPAD_BUTTON_MIDDLE_RIGHT))) go(S_PLAY);
        EndMode2D();
    }
    // Oyun içi tercih: dünya görünür kalır, altta seçenekler.
    void choiceScreen() {
        frozen(); r.drawOverlay(g); beginUi();
        auto opts = g.options(); if (opts.empty()) { EndMode2D(); go(S_PLAY); return; }
        const char* K[] = { "", "c_man", "c_gold", "c_ring", "c_coffin", "c_exit" };
        string title = K[g.choice];
        float n = (float)opts.size(), y0 = 690 - n * 50 - 12;
        DrawRectangleGradientV(-2000, (int)y0 - 190, 5280, 190, BLANK, Fade(BLACK, .85f)); DrawRectangle(-2000, (int)y0, 5280, 2000, Fade(BLACK, .85f));
        float h = wrapText(T(title), 24, 980).size() * 24 * 1.32f;
        textBlock(T(title), 640, y0 - h - 12, 24, 980, { 232, 214, 184, 255 });
        vector<MenuItem> m; int kind = g.choice;
        for (int i = 0; i < (int)opts.size(); i++) {
            string label = opts[i].label; if (!opts[i].ok) label += "   — " + T(kind == CH_COFFIN ? "o_need" + std::to_string(i) : "o_need_oil");
            bool ok = opts[i].ok;
            m.push_back({ label, [this, i, ok] { if (!ok) { snd.play("lockeddoor.mp3", .6f); return; } g.choose(i); go(S_PLAY); handleEvents(); } });
        }
        if (st < .35f) sel = std::min(sel, (int)opts.size() - 1);
        if (st > .35f) menu(m, y0 + 14, 50, 26, 900);
        if (screen == S_CHOICE && st > .35f && uiBack() && kind != CH_EXIT) { g.choice = CH_NONE; go(S_PLAY); }
        EndMode2D();
    }
    void loreScreen() {
        frozen(); beginUi(); dim(.6f);
        if (g.lore.empty()) { EndMode2D(); go(S_PLAY); return; }
        auto& l = g.lore.front();
        DrawRectangle(240, 90, 800, 540, { 218, 204, 172, 250 }); DrawRectangleLines(254, 104, 772, 512, { 110, 84, 50, 255 });
        float y = 130;
        auto ink = [&](const string& s, float size) { for (auto& ln : wrapText(s, size, 700)) { string v = visual(ln); DrawTextEx(gFont, v.c_str(), { 640 - textW(ln, size) / 2, y }, size, size * .03f, { 40, 26, 14, 255 }); y += size * 1.3f; } };
        if (!l.first.empty()) { ink(l.first, 30); y += 20; }
        float size = 25; while (wrapText(l.second, size, 700).size() * size * 1.3f > 600 - y && size > 15) size -= 1;
        ink(l.second, size);
        textC(T("continue_hint"), 640, 660, 20, GRAY); EndMode2D();
        if (advance() || uiBack()) { g.lore.erase(g.lore.begin()); st = 0; if (g.lore.empty()) go(S_PLAY); }
    }
    void jumpScreen() {
        frozen(); float W = (float)GetScreenWidth(), H = (float)GetScreenHeight();
        Texture2D t = r.jumps[(int)(st * 14) % 2];
        if (t.id) { float h = H * (1.5f + st * 1.6f), w = h * t.width / t.height; DrawTexturePro(t, { 0, 0, (float)t.width, (float)t.height }, { W / 2 - w / 2 + frand(-25, 25), H * .5f - h * .17f + frand(-25, 25), w, h }, { 0, 0 }, 0, WHITE); }
    }
    void graveScreen() {
        float dt = GetFrameTime(), da = angDiff(atan2f(11.5f - g.py, 10.5f - g.px), g.pa); g.pa += da * std::min(1.f, dt * 3);
        auto at = [&](float k) { return st >= k && st - dt < k; };
        if (at(.15f)) snd.play("knock", .8f, .55f);
        if (at(1.1f)) { snd.play("creak", .9f, .5f); snd.play("growl", .5f, .65f); }
        if (at(2.0f)) snd.play("knock", .9f, .45f);
        if (at(2.8f)) snd.play("growl", .85f, .8f);
        if (at(4.25f)) { snd.play("scream", 1); snd.play("sting", 1, .7f); }
        if (at(5.6f)) { snd.play("knock", 1, .5f); snd.play("whisper3.mp3", 1); }
        bool quake = st > 1.1f && st < 5.2f;
        g.pitch = -.065f * Clamp(st / 1.5f, 0, 1) + (quake ? frand(-.004f, .004f) * (st > 4.25f ? 2.5f : 1) : 0); // bakış mezara iner
        g.blackout = st > 5.55f && st < 6.3f ? 6.3f - st : 0; // her yer kararır, kaybolur
        r.rise = st; r.renderWorld(g); r.present(st > 4.25f && st < 5.6f ? .85f : .35f);
        beginUi(); float k = std::min(1.f, st);
        DrawRectangle(-2000, -2000, 5280, (int)(2000 + 70 * k), BLACK); DrawRectangle(-2000, (int)(720 - 90 * k), 5280, 2000, BLACK);
        if (st > 1) textBlock(T("graveSub"), 640, 645, 24, 1100, Fade(RAYWHITE, std::min(1.f, st - 1)));
        EndMode2D(); if (st > 7.2f || (st > 2 && advance())) { g.blackout = 0; g.pitch = 0; r.rise = -1; go(S_PLAY); }
    }
    // Açılış uyarısı
    void disclaimerScreen() {
        snd.loop("ambient.mp3", .45f);
        float eyes = st < 3.2f ? 0 : Clamp((st - 3.2f) / 1.5f, 0, 1) * (fmodf(st, 4.6f) < .14f ? 0 : 1);
        r.renderFace(.76f - std::min(.1f, st * .006f), .40f, .05f + (st > 9 ? .2f : 0), .16f * sinf(st * .5f), .04f, Clamp((st - 4.5f) / 5, 0, 1) * .30f, eyes * .8f, false, BLACK, { 0, .04f });
        r.present(0);
        beginUi();
        auto in = [&](float k) { return Clamp((st - k) * 1.6f, 0, 1); };
        const float cx = 640;
        Color red{ 182, 28, 20, 255 };
        { float a = in(0), x = cx, y = 62; // kulaklık simgesi
          DrawRing({ x, y }, 27, 33, 180, 360, 36, Fade(RAYWHITE, a * .9f));
          DrawRectangleRounded({ x - 38, y - 4, 15, 28 }, .6f, 6, Fade(RAYWHITE, a * .9f)); DrawRectangleRounded({ x + 23, y - 4, 15, 28 }, .6f, 6, Fade(RAYWHITE, a * .9f)); }
        textC(T("disc_title"), cx, 104, 46, Fade(red, in(.15f)));
        DrawRectangle((int)cx - 170, 164, 340, 2, Fade(red, in(.15f) * .7f));
        float y = 186;
        for (int i = 0; i < 4; i++) y += textBlock(T("disc_" + std::to_string(i + 1)), cx, y, 22, 780, Fade({ 224, 212, 192, 255 }, in(.5f + i * .55f))) + 15;
        textBlock(T("disc_tag"), cx, std::max(y + 6, 474.f), 24, 780, Fade({ 220, 170, 70, 255 }, in(2.9f)));
        if (st > 1.2f) menu({ { T("disc_ok"), [this] { toMenu(); } }, { T("flashes") + ":  < " + onoff(cfg.flashes) + " >", {}, [](int) { cfg.flashes = !cfg.flashes; } } }, 580, 52, 26, 520);
        EndMode2D();
    }
    void deathScreen() {
        if (st < 1.7f && cfg.model3d) { // yüz karanlıktan üstüne atılır
            float lunge = powf(std::min(1.f, st / .24f), 2.2f), shake = .022f * (1.7f - st);
            Color bg = cfg.flashes && fmodf(st * 11, 2) < .6f && st < 1.1f ? Color{ 70, 0, 0, 255 } : BLACK;
            r.renderFace(Lerp(1.15f, .40f, lunge) - st * .035f, 0, .35f + .45f * std::min(1.f, st / .35f) + sinf(st * 55) * .05f, sinf(st * 23) * .09f, -.05f + sinf(st * 31) * .05f,
                         1, 1, true, bg, { frand(-shake, shake), frand(-shake, shake) });
            r.present(.55f);
            if (st > 1.3f) DrawRectangle(0, 0, GetScreenWidth(), GetScreenHeight(), Fade(BLACK, (st - 1.3f) / .4f));
        } else if (st < 1.7f) { // klasik: yüz ekrana doğru atılır
            float W = (float)GetScreenWidth(), H = (float)GetScreenHeight(); Texture2D t = r.eIdle;
            DrawRectangle(0, 0, (int)W, (int)H, cfg.flashes && fmodf(st * 11, 2) < .6f && st < 1.1f ? Color{ 70, 0, 0, 255 } : BLACK);
            if (t.id) {
                float zoom = 1.1f + 2.2f * powf(std::min(1.f, st / .22f), 3) * .55f + st * .45f, shake = H * .025f * (1.7f - st);
                Rectangle src{ t.width * .30f, t.height * .02f, t.width * .40f, t.height * .34f }; // sarık, gözler, ağız
                float h = H * .62f * zoom, w = h * src.width / src.height;
                DrawTexturePro(t, src, { W / 2 + frand(-shake, shake), H / 2 + frand(-shake, shake), w, h }, { w / 2, h * .46f }, frand(-4, 4), WHITE);
            }
            if (st > 1.3f) DrawRectangle(0, 0, (int)W, (int)H, Fade(BLACK, (st - 1.3f) / .4f));
        } else if (st > 2.8f) { snd.play("jumpscare3.mp3", .6f); story(TList("endLose"), "", [this] { go(S_END); }); }
    }
    void endScreen() {
        beginUi(); textC("GULYABANİ", 640, 180, 70, MAROON);
        menu({ { T("btnRetry"), [this] { if (g.restore()) go(S_PLAY); else startChapter(g.chapter); } }, { T("btnMenu"), [this] { toMenu(); } } }, 350, 64, 32);
        EndMode2D();
    }
    void credits() {
        snd.loop("menu.mp3", .8f);
        beginUi(); float y = 740 - st * 55;
        auto line = [&](const string& s, float size, Color c, float gap) { y += textBlock(s, 640, y, size, 1000, c) + gap; };
        line("GULYABANİ", 70, MAROON, 10); line("R E M A K E", 26, GRAY, 70);
        const char* C[][2] = { { "creditsRoleDev", "Destroy Games" }, { "creditsRolePublisher", "Destroy Holding" }, { "creditsRoleStory", "Bora KARAAĞAÇ" }, { "creditsRoleSound", "Destroy Music" }, { "creditsThanks", "corder_32" } };
        for (auto& c : C) { line(T(c[0]), 24, GRAY, 6); line(c[1], 34, RAYWHITE, 50); }
        line("raylib · pl_mpeg · DejaVu Fonts · Noto Sans JP", 22, GRAY, 120);
        line(T("secretHint"), 20, Fade(MAROON, .8f), 0);
        textC(T("skip_hint"), 1140, 14, 16, Fade(GRAY, .7f)); EndMode2D();
        if (y < -40 || (st > .5f && (uiAccept() || uiBack()))) toMenu();
    }
    // ── Sonlar, başarımlar, bölümler ────────────────────────────────────────
    void endCardScreen() {
        beginUi(); dim(1);
        float a = std::min(1.f, st / 1.2f);
        DrawCircleGradient(640, 330, 560, Fade(endCard == END_PEACE ? Color{ 220, 200, 140, 255 } : endCard == END_STARS ? Color{ 60, 200, 230, 255 } : Color{ 150, 20, 14, 255 }, .20f * a), BLANK);
        textC(T("endLabel") + "  " + std::to_string(endCard + 1) + " / " + std::to_string(END_COUNT), 640, 90, 24, Fade(GRAY, a));
        textC(T(string("endname_") + END_ID[endCard]), 640, 132, 62, Fade({ 226, 200, 150, 255 }, a));
        // bu oyundaki tercihler
        const Run& rn = g.run;
        vector<string> L = {
            T("sum_man") + ": " + T(rn.savedMan ? "sum_man_saved" : rn.leftMan ? "sum_man_left" : "sum_man_none"),
            T("sum_ring") + ": " + T(rn.ring ? "sum_taken" : "sum_nottaken"), T("sum_gold") + ": " + T(rn.gold ? "sum_taken" : "sum_nottaken"),
            T("sum_amulet") + ": " + std::to_string(rn.amuletCount()) + "/3", T("sum_notes") + ": " + std::to_string(rn.notes) };
        for (int i = 0; i < (int)L.size(); i++) textC(L[i], 640, 250 + i * 36.f, 24, Fade({ 214, 204, 186, 255 }, Clamp(st - .6f - i * .2f, 0, 1)));
        textC(T("sum_found") + ": " + std::to_string(Profile::bits(profile.ends)) + "/" + std::to_string(END_COUNT), 640, 452, 24, Fade(GOLD, Clamp(st - 1.8f, 0, 1)));
        textBlock(T("sum_replay"), 640, 495, 20, 900, Fade(GRAY, Clamp(st - 2.2f, 0, 1)));
        if (st > 2) menu({ { T("btnCredits"), [this] { go(S_CREDITS); } }, { T("m_chapters"), [this] { toMenu(); pickChapter = profile.chapters; go(S_CHAPTERS); } }, { T("btnMenu"), [this] { toMenu(); } } }, 562, 46, 24, 460);
        EndMode2D();
    }
    void endingsScreen() {
        video.draw(true); beginUi(); dim(.82f);
        textC(T("m_endings") + "   " + std::to_string(Profile::bits(profile.ends)) + " / " + std::to_string(END_COUNT), 640, 30, 36, RAYWHITE);
        for (int i = 0; i < END_COUNT; i++) {
            float x = i % 2 ? 656.f : 64.f, y = 90 + (i / 2) * 102.f; bool got = profile.ends >> i & 1;
            DrawRectangleRec({ x, y, 560, 94 }, Fade(got ? Color{ 90, 20, 12, 255 } : BLACK, .6f)); DrawRectangleLinesEx({ x, y, 560, 94 }, 1, got ? GOLD : Color{ 80, 70, 60, 255 });
            text(std::to_string(i + 1) + ".  " + (got ? T(string("endname_") + END_ID[i]) : string("? ? ?")), x + 16, y + 8, 22, got ? Color{ 240, 210, 150, 255 } : Color{ 150, 135, 120, 255 });
            float size = 17; string h = T(string("endhint_") + END_ID[i]); while (size > 12 && wrapText(h, size, 528).size() * size * 1.32f > 54) size -= 1;
            textBlock(h, x + 280, y + 40, size, 528, Fade({ 214, 204, 190, 255 }, got ? .95f : .7f));
        }
        menu({ { T("btnGameModeBack"), [this] { go(S_MENU); } } }, 640, 48, 26, 300);
        if (screen == S_ENDINGS && uiBack()) go(S_MENU);
        EndMode2D();
    }
    void achievementsScreen() {
        video.draw(true); beginUi(); dim(.82f);
        textC(T("m_ach") + "   " + std::to_string(Profile::bits(profile.ach)) + " / " + std::to_string(ACH_COUNT), 640, 22, 34, RAYWHITE);
        for (int i = 0; i < ACH_COUNT; i++) {
            float x = i % 2 ? 656.f : 64.f, y = 72 + (i / 2) * 51.f; bool got = profile.has(i); string n = std::to_string(i);
            DrawRectangleRec({ x, y, 560, 47 }, Fade(got ? Color{ 80, 56, 8, 255 } : BLACK, .6f)); DrawRectangleLinesEx({ x, y, 560, 47 }, 1, got ? GOLD : Color{ 70, 62, 54, 255 });
            DrawPoly({ x + 24, y + 23 }, 5, 13, -90, got ? GOLD : Color{ 60, 54, 48, 255 });
            float s1 = 19; string t = T("ach_" + n); while (s1 > 12 && textW(t, s1) > 500) s1 -= 1;
            text(t, x + 48, y + 3, s1, got ? Color{ 255, 228, 160, 255 } : Color{ 165, 150, 135, 255 });
            float s2 = 15; string d = T("ach_" + n + "_d"); while (s2 > 10 && textW(d, s2) > 500) s2 -= 1;
            text(d, x + 48, y + 26, s2, got ? Color{ 224, 214, 196, 255 } : Color{ 130, 120, 110, 255 });
        }
        menu({ { T("btnGameModeBack"), [this] { go(S_MENU); } } }, 646, 48, 26, 300);
        if (screen == S_ACH && uiBack()) go(S_MENU);
        EndMode2D();
    }
    void chaptersScreen() {
        video.draw(true); snd.loop("menu.mp3", .8f); beginUi(); dim(.75f);
        textC(T("m_chapters"), 640, 90, 44, RAYWHITE);
        vector<MenuItem> m;
        for (int ch = 1; ch <= profile.chapters; ch++) m.push_back({ std::to_string(ch) + ".  " + T("loadSubCh" + std::to_string(ch)), [this, ch] { playChapter(ch); } });
        m.push_back({ T("btnGameModeBack"), [this] { go(S_MENU); } });
        menu(m, 190, 56, 26, 760);
        textBlock(T("chapters_hint"), 640, 590, 20, 900, GRAY);
        if (screen == S_CHAPTERS && uiBack()) go(S_MENU);
        EndMode2D();
    }
    void robalienScreen(float dt) {
        snd.loop("ambient.mp3", .25f);
        robo.update(dt); robo.draw3d(r); r.present(robo.hp < 35 && !robo.won ? .6f : 0);
        beginUi();
        const Color cyan{ 120, 240, 230, 255 };
        if (robo.intro) { // çipten gelen tek mesaj
            dim(.8f); float a = std::min(1.f, st / .6f);
            DrawRectangle(250, 190, 780, 330, Fade({ 4, 24, 30, 255 }, .94f * a)); DrawRectangleLinesEx({ 250, 190, 780, 330 }, 2, Fade(cyan, a));
            textC("R O B A L I E N", 640, 110, 52, Fade(cyan, a));
            textC(T("rb_from"), 640, 214, 22, Fade({ 90, 170, 170, 255 }, a));
            textBlock(T("rb_msg"), 640, 262, 28, 690, Fade({ 220, 255, 250, 255 }, a), (int)(std::max(0.f, st - .5f) * 34));
            textBlock(T("rb_keys"), 640, 560, 20, 1000, GRAY);
            if (st > 1.2f) textC(T("continue_hint"), 640, 650, 18, GRAY);
        } else if (robo.won) {
            dim(std::min(.85f, robo.winT * .5f));
            textC(T("rb_win"), 640, 220, 54, cyan);
            textBlock(T("rb_win2"), 640, 330, 28, 900, Fade(RAYWHITE, Clamp(robo.winT - 1.2f, 0, 1)));
            if (robo.winT > 3) textC(T("continue_hint"), 640, 600, 20, GRAY);
        } else {
            DrawRectangle(40, 660, 304, 22, Fade(BLACK, .6f)); DrawRectangle(42, 662, (int)(robo.hp * 3), 18, robo.hp > 35 ? cyan : RED); text(T("rb_hp") + " " + std::to_string((int)robo.hp), 40, 626, 22, cyan);
            text(T("rb_wave") + " " + std::to_string(std::max(1, robo.wave)) + "/3", 40, 24, 24, cyan);
            for (auto& b : robo.bots) if (b.boss) { textC("BOSS", 640, 24, 26, RED); DrawRectangle(440, 58, 400, 12, Fade(BLACK, .6f)); DrawRectangle(440, 58, (int)(400 * b.hp / b.maxHp), 12, RED); }
            DrawRing({ 640, 360 }, 8, 10, 0, 360, 24, Fade(cyan, .85f)); DrawCircle(640, 360, 2, cyan);
            if (robo.hurtFlash > 0) DrawRectangle(-2000, -2000, 5280, 4720, Fade(RED, robo.hurtFlash * .3f));
            if (robo.dead) { dim(std::min(.8f, robo.deadT)); textC(T("rb_dead"), 640, 240, 46, RED); }
        }
        EndMode2D();
        auto leave = [this](bool beat) {
            if (beat) { profile.robalien = true; profile.save(); profile.unlock(ACH_ROBALIEN); }
            if (roboFromMenu) { toMenu(); return; }
            if (beat) { g.run.chip = true; g.capTitle = T("rb_backT"); g.capBody = T("rb_back"); g.capT = 9; g.events.clear(); g.save(); }
            else g.say(T("rb_fled"), 3);
            g.mapDirty = true; r.lastChapter = 0; snd.silence(); go(S_PLAY);
        };
        if (robo.won) { if (robo.winT > 3 && (uiAccept() || IsMouseButtonPressed(MOUSE_BUTTON_LEFT))) leave(true); }
        else if (robo.dead) {
            if (robo.deadT > 1) { beginUi(); menu({ { T("btnRetry"), [this] { robo.start(); st = 0; DisableCursor(); } }, { T("rb_exit"), [leave] { leave(false); } } }, 360, 58, 28, 420); EndMode2D(); EnableCursor(); }
        } else if (IsKeyPressed(KEY_ESCAPE) || padHit(GAMEPAD_BUTTON_MIDDLE_RIGHT)) leave(false);
    }
    void toasts(float dt) {
        if (profile.toasts.empty() || screen == S_LOGO || screen == S_VIDEO) return;
        if (toastT == 0) snd.play("chip", .35f, 1.3f);
        toastT += dt; float a = Clamp(std::min(toastT * 3, (4.f - toastT) * 2), 0, 1);
        beginUi(); string n = std::to_string(profile.toasts.front());
        float x = 1280 - 400 * a, y = 112;
        DrawRectangleRec({ x, y, 384, 74 }, Fade({ 28, 18, 6, 255 }, .94f * a)); DrawRectangleLinesEx({ x, y, 384, 74 }, 2, Fade(GOLD, a)); DrawPoly({ x + 34, y + 37 }, 5, 18, -90, Fade(GOLD, a));
        text(T("ach_unlocked"), x + 66, y + 8, 15, Fade(GRAY, a));
        float s1 = 20; string t = T("ach_" + n); while (s1 > 12 && textW(t, s1) > 306) s1 -= 1; text(t, x + 66, y + 30, s1, Fade({ 255, 228, 160, 255 }, a));
        float s2 = 14; string d = T("ach_" + n + "_d"); while (s2 > 9 && textW(d, s2) > 306) s2 -= 1; text(d, x + 66, y + 54, s2, Fade({ 220, 210, 190, 255 }, a));
        EndMode2D();
        if (toastT >= 4) { profile.toasts.erase(profile.toasts.begin()); toastT = 0; }
    }
    // ── Gizli ekran: Cold Files ─────────────────────────────────────────────
    void openSecret() { cfOpen = -1; cfSel = 0; snd.silence(); snd.play("paper"); go(S_SECRET); }
    void secretScreen() {
        beginUi();
        DrawRectangle(-2000, -2000, 5280, 4720, { 14, 11, 9, 255 });
        for (int i = -4; i < 30; i++) DrawRectangle(-2000, i * 38, 5280, 2 + (i * 7 & 3), { 28, 19, 12, 255 });
        DrawCircleGradient(640, 300, 620, Fade({ 255, 220, 160, 255 }, .12f), BLANK);
        textC("COLD FILES", 640, 36, 64, { 224, 216, 204, 255 }); textC(T("cf_sub"), 640, 112, 22, { 160, 40, 30, 255 });
        const float rot[4] = { -5, 3, -2, 6 }; int hover = -1;
        for (int i = 0; i < 4; i++) {
            float k = Clamp((st - i * .14f) / .6f, 0, 1), e = 1 - powf(1 - k, 3);
            float x = 220 + i * 280, y = Lerp(960, 340, e), a = Lerp(150.f * (i % 2 ? 1 : -1), rot[i], e), sc = i == cfSel ? 1.06f : 1;
            if (cfOpen < 0 && CheckCollisionPointRec(vm, { x - 120, y - 90, 240, 180 })) hover = i;
            rlPushMatrix(); rlTranslatef(x, y, 0); rlRotatef(a, 0, 0, 1); rlScalef(sc, sc, 1);
            DrawRectangle(-112, -78, 240, 176, Fade(BLACK, .5f)); DrawRectangle(-120, -104, 100, 20, { 173, 141, 96, 255 }); DrawRectangle(-120, -86, 240, 176, { 173, 141, 96, 255 });
            if (i == cfSel) DrawRectangleLinesEx({ -120, -86, 240, 176 }, 3, MAROON);
            textC(T("cf_l" + std::to_string(i + 1)), -70, -104, 13, { 40, 28, 16, 255 });
            auto lines = wrapText(T("cf_t" + std::to_string(i + 1)), 20, 200); float ly = -40;
            for (auto& ln : lines) { DrawTextEx(gFont, visual(ln).c_str(), { -textW(ln, 20) / 2, ly }, 20, .6f, { 26, 21, 16, 255 }); ly += 28; }
            rlPopMatrix();
        }
        bool moved = fabsf(GetMouseDelta().x) + fabsf(GetMouseDelta().y) > 0, click = IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
        if (cfOpen < 0) {
            if (hover >= 0 && (moved || click)) cfSel = hover;
            if (IsKeyPressed(KEY_LEFT) || IsKeyPressed(KEY_A) || padHit(GAMEPAD_BUTTON_LEFT_FACE_LEFT) || gStickX < 0) cfSel = (cfSel + 3) % 4;
            if (IsKeyPressed(KEY_RIGHT) || IsKeyPressed(KEY_D) || padHit(GAMEPAD_BUTTON_LEFT_FACE_RIGHT) || gStickX > 0) cfSel = (cfSel + 1) % 4;
            auto button = [&](Rectangle b, const string& s) { bool o = CheckCollisionPointRec(vm, b); DrawRectangleRec(b, o ? Fade(MAROON, .5f) : Fade(BLACK, .5f)); DrawRectangleLinesEx(b, 1, GRAY); textC(s, b.x + b.width / 2, b.y + 11, 20, RAYWHITE); return o && click; };
            bool site = button({ 280, 560, 340, 46 }, T("cf_site")), back = button({ 660, 560, 340, 46 }, T("cf_back"));
            textC("ENTER / A  ·  O / X  ·  ESC / B", 640, 650, 16, GRAY);
            if (site || IsKeyPressed(KEY_O) || padHit(GAMEPAD_BUTTON_RIGHT_FACE_LEFT)) OpenURL("https://coldfiles.pages.dev/");
            else if (back || (st > .5f && uiBack())) { EndMode2D(); if (settingsReturn == S_PLAY) { g.secretT = -999; go(S_PLAY); } else toMenu(); return; }
            else if (st > .6f && (uiAccept() || (click && hover >= 0))) { cfOpen = cfSel; snd.play("paper"); }
        } else {
            dim(.7f); DrawRectangle(290, 70, 700, 580, { 224, 216, 204, 255 });
            string n = std::to_string(cfOpen + 1); float y = 100;
            auto ink = [&](const string& s, float size, Color c) { for (auto& ln : wrapText(s, size, 610)) { DrawTextEx(gFont, visual(ln).c_str(), { 640 - textW(ln, size) / 2, y }, size, size * .03f, c); y += size * 1.32f; } };
            ink(T("cf_l" + n), 20, MAROON); ink(T("cf_t" + n), 28, BLACK); y += 22; ink(T("cf_b" + n), 22, { 26, 26, 26, 255 });
            textC(T("continue_hint"), 640, 668, 18, GRAY);
            if (uiAccept() || uiBack() || click) { cfOpen = -1; snd.play("paper", .6f); }
        }
        EndMode2D();
    }
    void frame(float dt) {
        st += dt; updateStick(); r.rise = -1; // yalnızca hortlama sahnesi yeniden ayarlar
        switch (screen) {
        case S_LOGO: case S_VIDEO: videoScreen(dt); break;
        case S_DISCLAIMER: disclaimerScreen(); break;
        case S_MENU: video.update(dt); mainMenu(); break;
        case S_DIFF: video.update(dt); difficulty(); break;
        case S_SETTINGS: case S_AUDIO: case S_GFX: case S_CONTROLS: case S_LANG: if (settingsReturn == S_MENU) video.update(dt); settings(); break;
        case S_STORY: storyScreen(); break;
        case S_LOADING: loadingScreen(); break;
        case S_PLAY: play(dt); break;
        case S_PAUSE: pause(); break;
        case S_CHOICE: choiceScreen(); break;
        case S_CHAPTERS: video.update(dt); chaptersScreen(); break;
        case S_ENDINGS: video.update(dt); endingsScreen(); break;
        case S_ACH: video.update(dt); achievementsScreen(); break;
        case S_ENDCARD: endCardScreen(); break;
        case S_ROBALIEN: robalienScreen(dt); break;
        case S_LORE: loreScreen(); break;
        case S_JUMP: jumpScreen(); if (st > .9f) go(S_PLAY); break;
        case S_GRAVE: graveScreen(); break;
        case S_DEATH: deathScreen(); break;
        case S_END: endScreen(); break;
        case S_CREDITS: credits(); break;
        case S_SECRET: secretScreen(); break;
        }
        toasts(dt);
    }
};
