// Ortak altyapı: ayarlar, dil, yazı, ses, video, giriş.
#pragma once
#include "raylib.h"
#include "raymath.h"
#include "rlgl.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <fstream>
#include <functional>
#include <map>
#include <set>
#include <sstream>
#include <string>
#include <vector>
#include <stdio.h>
#include "pl_mpeg.h"

using std::string;
using std::vector;

static float frand() { return GetRandomValue(0, 1000000) / 1000000.0f; }
static float frand(float a, float b) { return a + (b - a) * frand(); }
static float dist2d(float ax, float ay, float bx, float by) { return hypotf(bx - ax, by - ay); }
static float angDiff(float a, float b) { float d = a - b; while (d > PI) d -= 2 * PI; while (d < -PI) d += 2 * PI; return d; }
static string unescape(const string& s) {
    string r;
    for (size_t i = 0; i < s.size(); i++) {
        if (s[i] == '\\' && i + 1 < s.size()) { char c = s[++i]; r += c == 'n' ? '\n' : c; }
        else r += s[i];
    }
    return r;
}
static vector<string> split(const string& s, char d) {
    vector<string> v; std::stringstream ss(s); string p;
    while (std::getline(ss, p, d)) v.push_back(p);
    return v;
}
static string asset(const string& rel) { return string(GetApplicationDirectory()) + "game/" + rel; }
static string userDir() {
    const char* a = getenv("APPDATA");
    string base = a ? a : (getenv("HOME") ? string(getenv("HOME")) + "/.local/share" : ".");
    string d = base + "/GULYABANI";
    MakeDirectory(d.c_str());
    return d + "/";
}

// ── Ayarlar ─────────────────────────────────────────────────────────────────
enum Action { A_FWD, A_BACK, A_LEFT, A_RIGHT, A_RUN, A_CROUCH, A_USE, A_LAMP, A_RELOAD, A_COUNT };
struct Settings {
    float master = .85f, music = .7f, sfx = .85f;
    float sens = 1.0f, fov = 72, brightness = 1.0f, renderScale = 1.0f, grain = 1.0f;
    int fpsLimit = 0, windowSize = 0;
    bool fullscreen = true, vsync = true, flashes = true, model3d = true, invertY = false, subtitles = true, secretFound = false;
    string lang = "tr";
    int keys[A_COUNT] = { KEY_W, KEY_S, KEY_A, KEY_D, KEY_LEFT_SHIFT, KEY_C, KEY_E, KEY_F, KEY_R };
    void save() const {
        std::ofstream f(userDir() + "settings.txt");
        f << "master " << master << "\nmusic " << music << "\nsfx " << sfx << "\nsens " << sens << "\nfov " << fov
          << "\nbrightness " << brightness << "\nrenderScale " << renderScale << "\ngrain " << grain << "\nfpsLimit " << fpsLimit
          << "\nwindowSize " << windowSize << "\nfullscreen " << fullscreen << "\nvsync " << vsync << "\ninvertY " << invertY
          << "\nmodel3d " << model3d << "\nflashes " << flashes << "\nsubtitles " << subtitles << "\nsecretFound " << secretFound << "\nlang " << lang << "\n";
        for (int i = 0; i < A_COUNT; i++) f << "key" << i << " " << keys[i] << "\n";
    }
    void load() {
        std::ifstream f(userDir() + "settings.txt"); string k;
        while (f >> k) {
            if (k == "master") f >> master; else if (k == "music") f >> music; else if (k == "sfx") f >> sfx;
            else if (k == "sens") f >> sens; else if (k == "fov") f >> fov; else if (k == "brightness") f >> brightness;
            else if (k == "renderScale") f >> renderScale; else if (k == "grain") f >> grain; else if (k == "fpsLimit") f >> fpsLimit;
            else if (k == "windowSize") f >> windowSize; else if (k == "fullscreen") f >> fullscreen; else if (k == "vsync") f >> vsync;
            else if (k == "invertY") f >> invertY; else if (k == "subtitles") f >> subtitles; else if (k == "flashes") f >> flashes; else if (k == "model3d") f >> model3d; else if (k == "secretFound") f >> secretFound;
            else if (k == "lang") f >> lang;
            else if (k.rfind("key", 0) == 0) { int i = atoi(k.c_str() + 3), v; f >> v; if (i >= 0 && i < A_COUNT) keys[i] = v; }
            else { string skip; f >> skip; }
        }
        renderScale = Clamp(renderScale, .35f, 2.0f); fov = Clamp(fov, 55, 100);
    }
} cfg;

static string keyName(int k) {
    if ((k >= 'A' && k <= 'Z') || (k >= '0' && k <= '9')) return string(1, (char)k);
    switch (k) {
    case KEY_LEFT_SHIFT: return "SHIFT"; case KEY_RIGHT_SHIFT: return "R SHIFT"; case KEY_LEFT_CONTROL: return "CTRL";
    case KEY_RIGHT_CONTROL: return "R CTRL"; case KEY_LEFT_ALT: return "ALT"; case KEY_SPACE: return "SPACE"; case KEY_TAB: return "TAB";
    case KEY_UP: return "UP"; case KEY_DOWN: return "DOWN"; case KEY_LEFT: return "LEFT"; case KEY_RIGHT: return "RIGHT";
    case KEY_ENTER: return "ENTER"; case KEY_CAPS_LOCK: return "CAPS";
    }
    return "KEY " + std::to_string(k);
}

// ── Dil ve yazı ─────────────────────────────────────────────────────────────
static const char* LANGS[] = { "tr", "en", "az", "bg", "de", "es", "pt", "ru", "ja", "ar", "ott" };
static const char* LANG_NAMES[] = { "Türkçe", "English", "Azərbaycanca", "Български", "Deutsch", "Español", "Português", "Русский", "Japanese", "Arabic", "Osmanlıca" };
static std::map<string, string> STR, STR_EN;
static Font gFont{};
static bool gRtl = false;

static void loadTsv(const string& path, std::map<string, string>& m) {
    std::ifstream f(path); string line;
    while (std::getline(f, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        size_t t = line.find('\t'); if (t == string::npos) continue;
        string k = line.substr(0, t), v = line.substr(t + 1);
        if (k.rfind("item:", 0) == 0) k = unescape(k);
        v = unescape(v);
        // seçili yazı tipinde olmayan süsler
        static const char* SWAP[][2] = { { "★", "•" }, { "✓", "•" }, { "►", "»" }, { "◄", "«" } };
        for (auto& r : SWAP)
            for (size_t p; (p = v.find(r[0])) != string::npos;) v.replace(p, strlen(r[0]), r[1]);
        m[k] = v;
    }
}
static string T(const string& k) {
    auto i = STR.find(k); if (i != STR.end()) return i->second;
    auto e = STR_EN.find(k); return e != STR_EN.end() ? e->second : k;
}
static vector<string> TList(const string& k) {
    vector<string> v;
    for (int i = 0;; i++) {
        string key = k + "." + std::to_string(i);
        if (!STR.count(key) && !STR_EN.count(key)) break;
        v.push_back(T(key));
    }
    return v;
}
static void setLanguage(const string& l) {
    cfg.lang = l; STR.clear(); STR_EN.clear();
    loadTsv(asset("data/lang/en.tsv"), STR_EN); loadTsv(asset("data/lang/extra_en.tsv"), STR_EN);
    loadTsv(asset("data/lang/" + l + ".tsv"), STR); loadTsv(asset("data/lang/extra_" + l + ".tsv"), STR);
    gRtl = l == "ar";
    std::set<int> cps;
    for (int c = 32; c < 127; c++) cps.insert(c);
    auto add = [&](const string& s) {
        for (int i = 0; i < (int)s.size();) { int n = 0; int c = GetCodepointNext(s.c_str() + i, &n); if (c >= 32) cps.insert(c); i += n; }
    };
    for (auto& p : STR) add(p.second);
    for (auto& p : STR_EN) add(p.second);
    for (auto n : LANG_NAMES) add(n);
    add("ÇĞİÖŞÜçğıöşü×°«»—–’‘“”…•·");
    // Türkçe kaynak metinler (kapı ve anahtar adları)
    std::map<string, string> tr; loadTsv(asset("data/lang/tr.tsv"), tr); for (auto& p : tr) add(p.second);
    vector<int> v(cps.begin(), cps.end());
    string file = l == "ar" ? "DejaVuSans.ttf" : "DejaVuSerif.ttf";
    if (l == "ja" && FileExists(asset("data/fonts/NotoSansJP.ttf").c_str())) file = "NotoSansJP.ttf";
    rlDrawRenderBatchActive(); // bu karede çizilen yazılar eski dokuyu kullanıyor
    if (gFont.texture.id && gFont.texture.id != GetFontDefault().texture.id) UnloadFont(gFont);
    gFont = LoadFontEx(asset("data/fonts/" + file).c_str(), 44, v.data(), (int)v.size());
    SetTextureFilter(gFont.texture, TEXTURE_FILTER_BILINEAR);
}
static float textW(const string& s, float size) { return MeasureTextEx(gFont, s.c_str(), size, size * .03f).x; }
// Arapça: satır görsel sıraya çevrilir (şekillendirme veri üretiminde yapılır).
static string visual(const string& s) {
    if (!gRtl) return s;
    vector<int> c;
    for (int i = 0; i < (int)s.size();) { int n = 0; c.push_back(GetCodepointNext(s.c_str() + i, &n)); i += n; }
    std::reverse(c.begin(), c.end());
    auto ltr = [](int x) { return x < 128 && (isalnum(x) || x == '%' || x == '.' || x == ':'); };
    for (size_t i = 0; i < c.size();) {
        if (ltr(c[i])) { size_t j = i; while (j < c.size() && ltr(c[j])) j++; std::reverse(c.begin() + i, c.begin() + j); i = j; }
        else { int& x = c[i]; if (x == '(') x = ')'; else if (x == ')') x = '('; else if (x == '[') x = ']'; else if (x == ']') x = '['; i++; }
    }
    string r;
    for (int x : c) { int n = 0; const char* u = CodepointToUTF8(x, &n); r.append(u, n); }
    return r;
}
static vector<string> wrapText(const string& s, float size, float maxW) {
    vector<string> out;
    std::stringstream ss(s); string para;
    while (std::getline(ss, para)) {
        string line; std::stringstream ws(para); string w;
        while (ws >> w) {
            string t = line.empty() ? w : line + " " + w;
            if (textW(t, size) <= maxW) { line = t; continue; }
            if (!line.empty()) { out.push_back(line); line.clear(); }
            while (textW(w, size) > maxW) { // boşluksuz uzun metin (Japonca)
                int i = 0, n = 0;
                while (i < (int)w.size()) { GetCodepointNext(w.c_str() + i, &n); if (textW(w.substr(0, i + n), size) > maxW) break; i += n; }
                if (i == 0) i = n;
                out.push_back(w.substr(0, i)); w = w.substr(i);
            }
            line = w;
        }
        out.push_back(line);
    }
    return out;
}
static void text(const string& s, float x, float y, float size, Color c) {
    string v = visual(s);
    DrawTextEx(gFont, v.c_str(), { x + 2, y + 2 }, size, size * .03f, Fade(BLACK, c.a / 255.0f * .8f));
    DrawTextEx(gFont, v.c_str(), { x, y }, size, size * .03f, c);
}
static void textC(const string& s, float cx, float y, float size, Color c) { text(s, cx - textW(s, size) / 2, y, size, c); }
// Sarılı ve ortalanmış metin; yüksekliği döndürür.
static float textBlock(const string& s, float cx, float y, float size, float maxW, Color c, int maxChars = -1) {
    float yy = y; int used = 0;
    for (auto& l : wrapText(s, size, maxW)) {
        string part = l;
        if (maxChars >= 0) {
            int i = 0, n = 0;
            while (i < (int)l.size() && used < maxChars) { GetCodepointNext(l.c_str() + i, &n); i += n; used++; }
            part = l.substr(0, i);
        }
        if (!part.empty()) textC(part, cx, yy, size, c);
        yy += size * 1.32f;
    }
    return yy - y;
}

// ── Ses ─────────────────────────────────────────────────────────────────────
struct Audio_ {
    bool muted = false; // penceresiz test modu
    std::map<string, Sound> sounds;
    struct Track { Music m{}; float vol = 0, target = 0, speed = 1.5f; bool isMusic = true, on = false; };
    std::map<string, Track> tracks;
    Sound* get(const string& n) {
        if (muted) return nullptr;
        auto i = sounds.find(n);
        if (i == sounds.end()) {
            Sound s{}; string p = asset("audio/" + n);
            if (FileExists(p.c_str())) s = LoadSound(p.c_str());
            i = sounds.emplace(n, s).first;
        }
        return i->second.frameCount ? &i->second : nullptr;
    }
    void play(const string& n, float vol = 1, float pitch = 1, float pan = .5f) {
        Sound* s = get(n); if (!s) return;
        SetSoundVolume(*s, vol * cfg.sfx); SetSoundPitch(*s, pitch); SetSoundPan(*s, pan); PlaySound(*s);
    }
    void stop(const string& n) { Sound* s = get(n); if (s) StopSound(*s); }
    // Döngülü parça: hedef sese yumuşakça geçer; 0 olunca durur.
    void loop(const string& n, float target, bool isMusic = true, float speed = 1.5f) {
        if (muted) return;
        auto i = tracks.find(n);
        if (i == tracks.end()) {
            if (target <= 0) return;
            Track t; string p = asset("audio/" + n);
            if (!FileExists(p.c_str())) return;
            t.m = LoadMusicStream(p.c_str()); t.m.looping = true;
            i = tracks.emplace(n, t).first;
        }
        i->second.target = target; i->second.isMusic = isMusic; i->second.speed = speed;
        if (target > 0 && !i->second.on) { PlayMusicStream(i->second.m); i->second.on = true; }
    }
    void restart(const string& n) { auto i = tracks.find(n); if (i != tracks.end()) { StopMusicStream(i->second.m); i->second.on = false; i->second.vol = 0; } }
    void silence() { for (auto& p : tracks) p.second.target = 0; }
    void update(float dt) {
        SetMasterVolume(cfg.master);
        for (auto& p : tracks) {
            Track& t = p.second; if (!t.on) continue;
            float d = t.target - t.vol, st = t.speed * dt;
            t.vol += Clamp(d, -st, st);
            if (t.vol <= .001f && t.target <= 0) { StopMusicStream(t.m); t.on = false; continue; }
            SetMusicVolume(t.m, t.vol * (t.isMusic ? cfg.music : cfg.sfx));
            UpdateMusicStream(t.m);
        }
    }
    // Dosyası olmayan efektler (kalp atışı, gıcırtı, adım) kodla üretilir.
    void synth(const string& n, float dur, std::function<float(float, float&)> fn) {
        const int rate = 22050; int N = (int)(dur * rate);
        vector<short> d(N); float state = 0;
        for (int i = 0; i < N; i++) d[i] = (short)(Clamp(fn((float)i / rate, state), -1, 1) * 32000);
        Wave w{ (unsigned)N, rate, 16, 1, d.data() };
        sounds[n] = LoadSoundFromWave(w);
    }
    void makeSynths() {
        synth("heart", .5f, [](float t, float&) {
            auto th = [](float t) { return t < 0 ? 0 : sinf(2 * PI * 52 * t) * expf(-t * 22); };
            return th(t) * .9f + th(t - .18f) * .6f; });
        synth("step", .16f, [](float t, float& s) { s += (frand(-1, 1) - s) * .12f; return s * expf(-t * 30) * 1.6f + sinf(2 * PI * 80 * t) * expf(-t * 40) * .4f; });
        synth("creak", 1.1f, [](float t, float& s) { s += 2 * PI * (190 + 70 * sinf(t * 7) + frand(-30, 30)) / 22050; return (fmodf(s, 2 * PI) / PI - 1) * .18f * sinf(PI * t / 1.1f); });
        synth("click", .06f, [](float t, float&) { return sinf(2 * PI * 620 * t) * expf(-t * 90) * .4f; });
        synth("paper", .35f, [](float t, float& s) { float n = frand(-1, 1); float hp = n - s; s = n; return hp * .35f * sinf(PI * t / .35f) * (.4f + .6f * fabsf(sinf(t * 70))); });
        synth("knock", 1.1f, [](float t, float& s) { s += (frand(-1, 1) - s) * .08f; float v = 0; for (float at : { 0.f, .33f, .71f }) { float u = t - at; if (u >= 0) v += (sinf(2 * PI * 68 * u) + s * 2.5f) * expf(-u * 19); } return v * .55f; });
        synth("growl", 1.7f, [](float t, float& s) { s += (frand(-1, 1) - s) * .05f; float env = powf(sinf(PI * t / 1.7f), 2); float rattle = .55f + .45f * sinf(2 * PI * 23 * t + 3 * sinf(t * 9)); return env * rattle * (s * 2.6f + (fmodf(t * 47, 1) - .5f) * .35f); });
        synth("scream", 1.8f, [](float t, float& s) { s += 2 * PI * (520 + 640 * std::min(1.f, t * 5) - 190 * t + 90 * sinf(t * 71)) / 22050; float a = fmodf(s, 2 * PI) / PI - 1, b = fmodf(s * 1.483f, 2 * PI) / PI - 1; return Clamp((a * .6f + b * .5f + frand(-.7f, .7f)) * 1.5f, -1, 1) * std::min(1.f, t * 30) * expf(-t * 1.5f); });
        synth("sting", .9f, [](float t, float&) { return (sinf(2 * PI * (900 - 500 * t) * t) + sinf(2 * PI * 947 * t)) * .22f * expf(-t * 3) + frand(-1, 1) * .12f * expf(-t * 6); });
    }
} snd;

// ── Video (MPEG-1, pl_mpeg) ─────────────────────────────────────────────────
struct Video {
    plm_t* plm = nullptr; Texture2D tex{}; vector<unsigned char> rgba; double time = 0; bool done = true; string audio;
    bool open(const string& name, bool loop, bool withAudio = true) {
        close();
        string p = asset("video/" + name + ".mpg");
        if (!FileExists(p.c_str())) return false;
        plm = plm_create_with_filename(p.c_str());
        if (!plm) return false;
        plm_set_audio_enabled(plm, 0); plm_set_loop(plm, loop);
        int w = plm_get_width(plm), h = plm_get_height(plm);
        if (w <= 0 || h <= 0) { close(); return false; }
        rgba.assign((size_t)w * h * 4, 255);
        Image im{ rgba.data(), w, h, 1, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8 };
        tex = LoadTextureFromImage(im); SetTextureFilter(tex, TEXTURE_FILTER_BILINEAR);
        plm_set_video_decode_callback(plm, [](plm_t*, plm_frame_t* f, void* u) {
            Video* v = (Video*)u; plm_frame_to_rgba(f, v->rgba.data(), f->width * 4); UpdateTexture(v->tex, v->rgba.data()); }, this);
        done = false; time = 0;
        if (withAudio) { audio = name + ".ogg"; snd.restart(audio); snd.loop(audio, 1, false, 100); }
        return true;
    }
    void update(float dt) {
        if (!plm || done) return;
        plm_decode(plm, std::min(dt, .1f)); time += std::min(dt, .1f);
        if (plm_has_ended(plm)) done = true;
    }
    void draw(bool cover = false, Color tint = WHITE) {
        if (!plm) return;
        float W = (float)GetScreenWidth(), H = (float)GetScreenHeight(), s = cover ? std::max(W / tex.width, H / tex.height) : std::min(W / tex.width, H / tex.height);
        DrawTexturePro(tex, { 0, 0, (float)tex.width, (float)tex.height }, { (W - tex.width * s) / 2, (H - tex.height * s) / 2, tex.width * s, tex.height * s }, { 0, 0 }, 0, tint);
    }
    void close() {
        if (!audio.empty()) { snd.loop(audio, 0, false, 100); audio.clear(); }
        if (plm) { rlDrawRenderBatchActive(); plm_destroy(plm); plm = nullptr; UnloadTexture(tex); tex = {}; }
        done = true;
    }
};

// ── Giriş ───────────────────────────────────────────────────────────────────
static const int PAD = 0;
static bool padDown(int b) { return IsGamepadAvailable(PAD) && IsGamepadButtonDown(PAD, b); }
static bool padHit(int b) { return IsGamepadAvailable(PAD) && IsGamepadButtonPressed(PAD, b); }
static float padAxis(int a) { if (!IsGamepadAvailable(PAD)) return 0; float v = GetGamepadAxisMovement(PAD, a); return fabsf(v) < .22f ? 0 : v; }
static bool uiAccept() { return IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_KP_ENTER) || IsKeyPressed(KEY_SPACE) || padHit(GAMEPAD_BUTTON_RIGHT_FACE_DOWN); }
static bool uiBack() { return IsKeyPressed(KEY_ESCAPE) || IsKeyPressed(KEY_BACKSPACE) || padHit(GAMEPAD_BUTTON_RIGHT_FACE_RIGHT); }
// Sol çubuk menüde yön tuşu gibi davranır.
static int gStickY = 0, gStickX = 0;
static void updateStick() {
    static int ly = 0, lx = 0;
    int y = padAxis(GAMEPAD_AXIS_LEFT_Y) > .55f ? 1 : padAxis(GAMEPAD_AXIS_LEFT_Y) < -.55f ? -1 : 0;
    int x = padAxis(GAMEPAD_AXIS_LEFT_X) > .55f ? 1 : padAxis(GAMEPAD_AXIS_LEFT_X) < -.55f ? -1 : 0;
    gStickY = y != ly ? y : 0; gStickX = x != lx ? x : 0; ly = y; lx = x;
}
