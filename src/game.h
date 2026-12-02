// Oynanış: harita, oyuncu, etkileşim ve Gulyabani yapay zekâsı.
#pragma once
#include "story.h"
#include <queue>

enum Cell { C_EMPTY, C_WALL, C_DOOR, C_DOOR_MAIN, C_GATE, C_DRAWER, C_CABINET, C_WARDROBE, C_LOCKER, C_BUSH, C_TREE, C_PROP, C_CHEST };
enum Furn { FUR_DRAWER, FUR_CABINET, FUR_WARDROBE, FUR_LOCKER, FUR_BUSH, FUR_CHEST };
enum PropType { PR_LANTERN, PR_BRAZIER, PR_MAN, PR_POD, PR_CART, PR_STONE, PR_WELL, PR_COFFIN, PR_CANDLES, PR_GOLD };
enum ChoiceKind { CH_NONE, CH_MAN, CH_GOLD, CH_RING, CH_COFFIN, CH_EXIT };
enum TargetKind { T_NONE, T_SEARCH, T_HIDE, T_DOOR, T_NOTE, T_PROP, T_RING };
#include "level_data.h"
struct Game;
static void buildForest(Game&);
static void buildVillage(Game&);
static void buildLair(Game&);
static const int SECRET_X = 34, SECRET_Y = 11; // Cold Files gizli duvarı (1. bölüm)

struct SearchObj { int x = 0, y = 0, type = 0, facing = 0; bool searched = false; vector<ItemDef> items; bool opened = false; float open = 0; };
struct Prop { int x, y, type, facing; bool on = false; float open = 0; };
struct Target { int kind = T_NONE, idx = -1; };
struct Opt { string label; bool ok; };
struct HideSpot { int x, y, type, facing; int uses = 0; };
struct Door { int x, y; string key, label, keyhole; bool unlocked = false; int forced = 0; };
struct Note { float x, y; bool taken = false; };
enum Difficulty { D_NORMAL, D_HARD, D_INSANE };
enum Mode { M_PATROL, M_INVESTIGATE, M_CHASE, M_TRACK, M_CHECK };
enum Event { E_NONE, E_LORE, E_CHOICE, E_CHAPTER_END, E_ESCAPE, E_DEATH, E_SAVE, E_JUMPSCARE, E_GRAVE, E_SECRET, E_ROBALIEN };

struct Game {
    int chapter = 1, diff = D_NORMAL, W = 36, H = 32;
    vector<string> map;
    vector<SearchObj> search; vector<HideSpot> hides; vector<Door> doors; vector<PointDef> patrol; vector<Note> notes;
    std::set<string> keys;
    Run run; vector<Prop> props; int choice = CH_NONE, choiceProp = -1, ending = -1; bool usedHide = false;
    string capTitle, capBody; float capT = 0; // bulunan eşyanın alt yazısı
    float px = 1.5f, py = 1.5f, pa = PI / 2, pitch = 0, stam = 100, battery = 100, bob = 0, eye = .5f;
    int batteries = 0, notesGot = 0, jumpTrigger = 2;
    bool crouch = false, exhausted = false, lamp = false, hunt = false, jumpDone = false, graveSeen = false, holdBreath = false, mapDirty = true;
    float lampAnim = 0, reload = 0, breath = 100, stepTimer = 0, noiseTime = -99, noiseX = 0, noiseY = 0, noiseRange = 0;
    int hidden = -1, hideAnimSpot = -1; float hideAnim = 0; bool hideEntering = false; float savedX = 0, savedY = 0, savedA = 0;
    // düşman
    float ex = 17.5f, ey = 27.5f, ea = 0, alert = 0, seenX = 1.5f, seenY = 1.5f, seenVX = 0, seenVY = 0, seenTime = -99;
    int mode = M_PATROL, patIdx = 0, checkSpot = -1, knownSpot = -1; float checkTimer = 0, pathTimer = 0, pathGX = -9, pathGY = -9, stuck = 0, wait = 0, enemyStep = 0, hunch = 0;
    bool moving = false, running = false, searched = true;
    vector<Vector2> path, trail; vector<int> toCheck;
    std::map<int, float> heat, visited; float heatTimer = 0;
    // olaylar ve ortam
    float t = 0, heartT = 0, creakT = 5, whisperT = 8, trailT = 0, illusionT = 25, flicker = 1, flickerT = 2, fear = 0, secretT = 0, doorX = -1, doorY = -1, doorUrgency = 0;
    bool illusion = false; float ix = 0, iy = 0;
    // korku olayları: hayalet görüntü, karanlık, tıkırtı, arkadan ayak sesi
    bool ghost = false; float ghx = 0, ghy = 0, ghLife = 0, ghTurn = 0, ghostT = 16, blackout = 0, blackT = 55, knockT = 18, behindT = 30, growlT = 0; int behindSteps = 0;
    vector<Event> events; vector<std::pair<string, string>> lore; string msg; float msgT = 0;

    void say(const string& s, float d = 1.8f) { msg = s; msgT = d; }
    float diffMul() const { return diff == D_INSANE ? 1.45f : diff == D_HARD ? 1.18f : 1.0f; }

    bool outdoor() const { return chapter >= 2 && chapter <= 4; }
    float chMul() const { const float M[] = { 1, 1.04f, 1.02f, 1.05f, 1.07f }; return M[(chapter - 1) % 5]; }
    void load(int ch, int d) {
        Run keep = run; *this = Game(); run = keep; chapter = ch; diff = d;
        if (ch <= 2) loadClassic(ch);
        else if (ch == 3) buildForest(*this);
        else if (ch == 4) buildVillage(*this);
        else buildLair(*this);
        if (ch > 2) batteries = 1;
        Vector2 s = safeSpot(ex, ey); ex = s.x; ey = s.y;
        jumpTrigger = 1 + GetRandomValue(0, ch == 1 ? 2 : 1);
    }
    void loadClassic(int ch) {
        const char** rows = ch == 1 ? CH1_ROWS : CH2_ROWS;
        W = ch == 1 ? CH1_W : CH2_W; H = ch == 1 ? CH1_H : CH2_H;
        map.assign(rows, rows + H);
        const SearchDef* sd = ch == 1 ? CH1_SEARCH : CH2_SEARCH;
        int ns = ch == 1 ? (int)(sizeof(CH1_SEARCH) / sizeof(SearchDef)) : (int)(sizeof(CH2_SEARCH) / sizeof(SearchDef));
        for (int i = 0; i < ns; i++) {
            SearchObj o; o.x = sd[i].x; o.y = sd[i].y; o.type = sd[i].type; o.facing = sd[i].facing;
            for (auto& it : sd[i].items) if (it.id) o.items.push_back(it);
            search.push_back(o);
        }
        const HideDef* hd = ch == 1 ? CH1_HIDE : CH2_HIDE;
        int nh = ch == 1 ? (int)(sizeof(CH1_HIDE) / sizeof(HideDef)) : (int)(sizeof(CH2_HIDE) / sizeof(HideDef));
        for (int i = 0; i < nh; i++) hides.push_back({ hd[i].x, hd[i].y, hd[i].type, hd[i].facing });
        const DoorDef* dd = ch == 1 ? CH1_DOORS : CH2_DOORS;
        int nd = ch == 1 ? (int)(sizeof(CH1_DOORS) / sizeof(DoorDef)) : 2;
        for (int i = 0; i < nd; i++) doors.push_back({ dd[i].x, dd[i].y, dd[i].key, dd[i].label, dd[i].keyhole });
        if (ch == 1) patrol.assign(std::begin(CH1_PATROL), std::end(CH1_PATROL)); else patrol.assign(std::begin(CH2_PATROL), std::end(CH2_PATROL));
        if (ch == 1) { notes = { {6.5f,5.5f},{19.5f,11.5f},{4.5f,20.5f},{29.5f,24.5f} }; px = 1.5f; py = 1.5f; pa = PI / 2; ex = 17.5f; ey = 27.5f; }
        else { notes = { {22.5f,20.5f},{7.5f,26.5f} }; px = 18.0f; py = 2.8f; pa = PI / 2; ex = 17.5f; ey = 27.5f; battery = 100; batteries = 1; }
        // Çıkış anahtarı her oyunda üç adaydan birine saklanır.
        const int cand1[3][2] = { {25,23},{31,21},{32,23} }, cand2[3][2] = { {7,14},{31,10},{10,23} };
        int win = GetRandomValue(0, 2);
        for (int i = 0; i < 3; i++) {
            int cx = ch == 1 ? cand1[i][0] : cand2[i][0], cy = ch == 1 ? cand1[i][1] : cand2[i][1];
            for (auto& o : search) if (o.x == cx && o.y == cy) {
                if (i == win) o.items = { ch == 1 ? ItemDef{"main_key", "ÇIKIŞ ANAHTARI", "Büyük, tunç renkli. Kapının kilidine tam uyuyor!"}
                    : ItemDef{"gate_key", "BAHÇE KAPISI ANAHTARI", "Büyük, ağır, pas tutmuş bir demir anahtar. Kapının kilidine uyuyor!"} };
                else {
                    bool onlyKey = !o.items.empty() && (string(o.items[0].id) == "main_key" || string(o.items[0].id) == "gate_key");
                    if (onlyKey || o.items.empty()) o.items = { {"battery", "GAZ YAĞI", "Gaz yağı bidonu. Dolu görünüyor. Çok iyi bir buluntu!"} };
                }
            }
        }
    }

    // ── Harita sorguları ────────────────────────────────────────────────────
    bool inside(int x, int y) const { return x >= 0 && y >= 0 && x < W && y < H; }
    const Door* doorAt(int x, int y) const { for (auto& d : doors) if (d.x == x && d.y == y) return &d; return nullptr; }
    int cellAt(int x, int y, int* facing = nullptr) const {
        if (!inside(x, y)) return C_WALL;
        if (auto d = doorAt(x, y)) if (!d->unlocked) return d->key == "main_key" || d->key == "exit5" ? C_DOOR_MAIN : d->key == "gate_key" || d->key == "lanterns" || d->key == "halves" ? C_GATE : C_DOOR;
        for (auto& o : search) if (o.x == x && o.y == y) { if (facing) *facing = o.facing; return o.type == FUR_DRAWER ? C_DRAWER : o.type == FUR_CHEST ? C_CHEST : C_CABINET; }
        for (auto& h : hides) if (h.x == x && h.y == y) { if (facing) *facing = h.facing; return h.type == FUR_WARDROBE ? C_WARDROBE : h.type == FUR_LOCKER ? C_LOCKER : C_BUSH; }
        for (auto& p : props) if (p.x == x && p.y == y && !(p.type == PR_MAN && p.on)) { if (facing) *facing = p.facing; return C_PROP; }
        return map[y][x] == '1' ? C_WALL : map[y][x] == 't' ? C_TREE : C_EMPTY;
    }
    // Görüşü ve ışını kesen katı yüzey (ağaç ve eşyaların arkası görünür).
    bool opaque(int c) const { return c >= C_WALL && c <= C_GATE; }
    // Kapalı mekânlarda eşyalar duvar nişlerine gömülüdür.
    bool niche(int c) const { return !outdoor() && (c == C_DRAWER || c == C_CABINET || c == C_WARDROBE || c == C_LOCKER); }
    static float graveNorm(float x, float y) { return hypotf((x - 10.5f) / .62f, (y - 11.5f) / .46f); }
    bool solid(float x, float y) const { return cellAt((int)floorf(x), (int)floorf(y)) != C_EMPTY; }
    bool openSpot(float x, float y, float m = .25f) const { return !solid(x, y) && !solid(x + m, y) && !solid(x - m, y) && !solid(x, y + m) && !solid(x, y - m); }
    Vector2 safeSpot(float x, float y) const {
        for (int r = 0; r < 20; r++) for (int dy = -r; dy <= r; dy++) for (int dx = -r; dx <= r; dx++) {
            float cx = floorf(x) + dx + .5f, cy = floorf(y) + dy + .5f; if (openSpot(cx, cy)) return { cx, cy };
        }
        return { x, y };
    }
    bool lineClear(float ax, float ay, float bx, float by, float off) const {
        float dx = bx - ax, dy = by - ay, d = hypotf(dx, dy); if (d < .1f) return true;
        float nx = -dy / d * off, ny = dx / d * off; int steps = (int)(d / .08f) + 1;
        for (int i = 1; i < steps; i++) {
            float k = (float)i / steps, x = ax + dx * k, y = ay + dy * k;
            if (solid(x, y) || (off > 0 && (solid(x + nx, y + ny) || solid(x - nx, y - ny)))) return false;
        }
        return true;
    }
    bool canSee() const {
        if (hidden >= 0) return false;
        float d = dist2d(ex, ey, px, py);
        float range = (lamp && battery > 0 ? 26.f : crouch ? 9.f : 15.f) * (outdoor() ? 1.15f : 1.f);
        if (d > range) return false;
        // Sakinken arkasını göremez; çok yakında her yönü sezer.
        if (alert < .4f && d > 2.2f && fabsf(angDiff(atan2f(py - ey, px - ex), ea)) > 1.95f) return false;
        return lineClear(ex, ey, px, py, .12f);
    }
    // Duvara bakan ışın: hücre ve uzaklık.
    float castRay(float ang, int& mx, int& my, int* side = nullptr) const {
        float dx = cosf(ang), dy = sinf(ang); mx = (int)px; my = (int)py;
        float ddx = fabsf(1 / (dx == 0 ? 1e-6f : dx)), ddy = fabsf(1 / (dy == 0 ? 1e-6f : dy));
        int sx = dx < 0 ? -1 : 1, sy = dy < 0 ? -1 : 1, s = 0;
        float tx = (dx < 0 ? px - mx : mx + 1 - px) * ddx, ty = (dy < 0 ? py - my : my + 1 - py) * ddy;
        for (int i = 0; i < 80; i++) {
            if (tx < ty) { tx += ddx; mx += sx; s = 0; } else { ty += ddy; my += sy; s = 1; }
            int c = cellAt(mx, my);
            if (opaque(c) || niche(c)) { if (side) *side = s; return s == 0 ? tx - ddx : ty - ddy; }
            if (c == C_TREE) { // gövde: hücre ortasında ince bir silindir
                float ox = px - (mx + .5f), oy = py - (my + .5f), b = ox * dx + oy * dy, disc = b * b - (ox * ox + oy * oy - .17f * .17f);
                if (disc > 0 && -b - sqrtf(disc) > 0) { if (side) *side = s; return -b - sqrtf(disc); }
            }
        }
        return 64;
    }

    // ── Yol bulma ───────────────────────────────────────────────────────────
    vector<Vector2> findPath(float sx, float sy, float gx, float gy) const {
        int s = (int)sy * W + (int)sx, g = (int)Clamp(gy, 0, H - 1) * W + (int)Clamp(gx, 0, W - 1);
        vector<int> from(W * H, -1); std::queue<int> q; q.push(s); from[s] = s;
        int best = s; float bd = dist2d(sx, sy, gx, gy);
        while (!q.empty()) {
            int c = q.front(); q.pop(); int x = c % W, y = c / W;
            float d = dist2d(x + .5f, y + .5f, gx, gy); if (d < bd) { bd = d; best = c; }
            if (c == g) { best = g; break; }
            const int D[4][2] = { {1,0},{-1,0},{0,1},{0,-1} };
            for (auto& k : D) {
                int nx = x + k[0], ny = y + k[1], n = ny * W + nx;
                if (!inside(nx, ny) || from[n] >= 0 || cellAt(nx, ny) != C_EMPTY) continue;
                from[n] = c; q.push(n);
            }
        }
        vector<Vector2> p;
        for (int c = best; c != s; c = from[c]) p.push_back({ c % W + .5f, c / W + .5f });
        std::reverse(p.begin(), p.end());
        return p;
    }
    Vector2 frontOf(int x, int y, int facing) const {
        const float D[4][2] = { {0,-1},{0,1},{1,0},{-1,0} }; // kuzey, güney, doğu, batı
        float fx = x + .5f + D[facing][0], fy = y + .5f + D[facing][1];
        return solid(fx, fy) ? safeSpot(fx, fy) : Vector2{ fx, fy };
    }

    // ── Etkileşim ───────────────────────────────────────────────────────────
    static bool frontSide(int facing, float dx, float dy) { return (facing == 0 && dy > 0) || (facing == 1 && dy < 0) || (facing == 2 && dx < 0) || (facing == 3 && dx > 0); }
    bool ringHere() const { return chapter == 2 && graveSeen && !run.ring; }
    static Vector2 ringPos() { return { 10.64f, 12.02f }; }
    bool usable(const Prop& p) const {
        switch (p.type) {
        case PR_LANTERN: case PR_BRAZIER: case PR_GOLD: return !p.on;
        case PR_MAN: return !p.on;
        case PR_POD: return !run.chip;
        case PR_COFFIN: return true;
        default: return false;
        }
    }
    // Bakılan en uygun nesne.
    Target look() const {
        Target best; float bs = 1e9f;
        auto consider = [&](int kind, int idx, float x, float y, float maxD, float maxA) {
            float dx = x - px, dy = y - py, d = hypotf(dx, dy), a = fabsf(angDiff(pa, atan2f(dy, dx)));
            if (d >= maxD || a >= maxA) return;
            float score = a + d * .35f; if (score < bs) { bs = score; best = { kind, idx }; }
        };
        auto clear = [&](float x, float y) { return lineClear(px, py, px + (x - px) * .45f, py + (y - py) * .45f, 0); };
        for (int i = 0; i < (int)search.size(); i++) {
            auto& o = search[i]; if (o.searched) continue; float x = o.x + .5f, y = o.y + .5f;
            if ((o.type == FUR_CHEST || frontSide(o.facing, x - px, y - py)) && clear(x, y)) consider(T_SEARCH, i, x, y, 1.5f, .85f);
        }
        for (int i = 0; i < (int)hides.size(); i++) {
            auto& h = hides[i]; float x = h.x + .5f, y = h.y + .5f;
            if (frontSide(h.facing, x - px, y - py) || (h.type == FUR_BUSH && clear(x, y))) consider(T_HIDE, i, x, y, 1.5f, 1.1f);
        }
        for (int i = 0; i < (int)doors.size(); i++) if (!doors[i].unlocked) consider(T_DOOR, i, doors[i].x + .5f, doors[i].y + .5f, 1.7f, 1.0f);
        for (int i = 0; i < (int)notes.size(); i++) if (!notes[i].taken) consider(T_NOTE, i, notes[i].x, notes[i].y, 1.2f, 1.6f);
        for (int i = 0; i < (int)props.size(); i++) { auto& p = props[i]; if (usable(p) && clear(p.x + .5f, p.y + .5f)) consider(T_PROP, i, p.x + .5f, p.y + .5f, 1.6f, .8f); }
        if (ringHere()) consider(T_RING, 0, ringPos().x, ringPos().y, 1.35f, .8f);
        return best;
    }
    static void itemText(const ItemDef& it, string& name, string& desc) {
        string id = it.id; name = it.name; desc = it.desc;
        if (name.empty() && STR_EN.count("it_" + id)) { name = T("it_" + id); desc = T("it_" + id + "_d"); return; }
        auto tr = STR.find(string("item:") + it.desc);
        if (tr == STR.end()) { tr = STR_EN.find(string("item:") + it.desc); if (tr == STR_EN.end()) return; }
        auto p = split(tr->second, '|'); if (p.size() == 2) { name = p[0]; desc = p[1]; }
    }
    int litCount(int type) const { int n = 0; for (auto& p : props) n += p.type == type && p.on; return n; }
    int halves() const { return (int)keys.count("half_a") + (int)keys.count("half_b"); }
    string keyText(const string& k) const { string s = T(k); size_t p = s.find("{k}"); if (p != string::npos) s.replace(p, 3, keyName(cfg.keys[A_USE])); return s; }
    string prompt() const {
        if (hideAnim > 0) return "";
        if (hidden >= 0) return T("pickupExit");
        Target t = look(); string k = "[" + keyName(cfg.keys[A_USE]) + "]  ";
        if (t.kind == T_SEARCH) {
            const SearchObj& o = search[t.idx];
            if (!o.opened) return k + T(o.type == FUR_DRAWER ? "p_drawer" : o.type == FUR_CHEST ? "p_chest" : "p_cabinet");
            if (o.items.empty()) return "";
            string n, d; itemText(o.items[0], n, d); return k + T("p_take") + ": " + n;
        }
        if (t.kind == T_HIDE) return k + T("p_hide");
        if (t.kind == T_DOOR) return k + T("p_door");
        if (t.kind == T_NOTE) return k + T("p_note");
        if (t.kind == T_RING) return k + T("p_ring");
        if (t.kind == T_PROP) {
            const char* K[] = { "p_lantern", "p_brazier", "p_man", "p_pod", "", "", "", "p_coffin", "", "p_gold" };
            return k + T(K[props[t.idx].type]);
        }
        return "";
    }
    void forceDoor(Door& d) { d.forced++; doorX = d.x + .5f; doorY = d.y + .5f; doorUrgency = d.forced >= 2 ? 2.f : 1.f; }
    bool hasKey(const Door& d) const {
        if (d.key == "halves") return halves() == 2;
        if (d.key == "exit5") return keys.count("braziers") > 0;
        return keys.count(d.key) > 0;
    }
    static bool isExit(const string& k) { return k == "main_key" || k == "gate_key" || k == "lanterns" || k == "halves" || k == "exit5"; }
    void makeNoise(float x, float y, float range) { noiseX = x; noiseY = y; noiseTime = t; noiseRange = range; doorX = x; doorY = y; doorUrgency = 1.f; }
    void ask(int kind, int prop = -1) { choice = kind; choiceProp = prop; events.push_back(E_CHOICE); }
    void interact() {
        if (hideAnim > 0) return;
        if (hidden >= 0) { hideEntering = false; hideAnimSpot = hidden; hidden = -1; hideAnim = 1.2f; snd.play("hiding2.mp3", .8f); return; }
        Target tg = look();
        if (tg.kind == T_SEARCH) {
            SearchObj& o = search[tg.idx];
            if (!o.opened) {
                o.opened = true; snd.play(o.type == FUR_DRAWER ? "opendrawer.mp3" : "openwardrobe.mp3", .85f); profile.unlock(ACH_SEARCH);
                if (o.items.empty()) { o.searched = true; say(T("emptySearchMsg")); }
            } else if (o.open > .6f) takeFound(tg.idx);
        } else if (tg.kind == T_HIDE) {
            int h = tg.idx;
            // Gulyabani görürse saklandığın yeri bilir.
            if ((alert > .6f && canSee()) || (mode == M_CHASE && lineClear(ex, ey, px, py, 0))) knownSpot = h;
            savedX = px; savedY = py; savedA = pa; hideEntering = true; hideAnimSpot = h; hideAnim = 1.2f; hides[h].uses++; usedHide = true; profile.unlock(ACH_HIDE);
            snd.play("hiding.mp3", .8f);
        } else if (tg.kind == T_DOOR) {
            Door& dr = doors[tg.idx];
            if (dr.key == "kapi_b") { snd.play("lockeddoor.mp3", .85f); say(T("doorStuckMsg"), 2.2f); forceDoor(dr); return; }
            if (!hasKey(dr)) {
                snd.play("lockeddoor.mp3", .85f);
                if (dr.key == "main_key") say(T("needExitKeyMsg")); else if (dr.key == "gate_key") say(T("needGateKeyMsg"));
                else if (dr.key == "lanterns") say(T("needLanterns"), 3); else if (dr.key == "halves") say(T("needHalves"), 3);
                else if (dr.key == "braziers" || dr.key == "exit5") say(T("needBraziers"), 3);
                else say(cfg.lang == "tr" && !dr.keyhole.empty() ? dr.keyhole : T("doorLockedMsg"), cfg.lang == "tr" ? 5.f : 2.f);
                forceDoor(dr); return;
            }
            snd.play("opendoorlock.mp3", .85f); snd.play("opendoor.mp3", .85f);
            if (dr.key == "exit5") { if (run.chip) ask(CH_EXIT); else { ending = escapeEnding(run); events.push_back(E_ESCAPE); } return; }
            if (isExit(dr.key)) { events.push_back(E_CHAPTER_END); return; }
            dr.unlocked = true; mapDirty = true; say((cfg.lang == "tr" ? dr.label : "") + T("doorOpenedSuffix"));
            doorX = dr.x + .5f; doorY = dr.y + .5f; doorUrgency = .5f;
        } else if (tg.kind == T_NOTE) {
            notes[tg.idx].taken = true; notesGot++; run.notes++; snd.play("paper", .9f);
            if (run.notes >= 12) profile.unlock(ACH_NOTES);
            const char* K[] = { "noteLore", "ch2NoteLore", "ch3NoteLore", "ch4NoteLore", "ch5NoteLore" };
            auto l = TList(K[chapter - 1]);
            if (!l.empty()) { lore.push_back({ "", l[tg.idx % l.size()] }); events.push_back(E_LORE); }
        } else if (tg.kind == T_RING) {
            ask(CH_RING);
        } else if (tg.kind == T_PROP) {
            Prop& p = props[tg.idx];
            if (p.type == PR_LANTERN || p.type == PR_BRAZIER) {
                bool lantern = p.type == PR_LANTERN; p.on = true; snd.play("lamp.mp3", .9f); snd.play("sting", .35f, 1.5f); makeNoise(p.x + .5f, p.y + .5f, 16);
                int n = litCount(p.type); say(T(lantern ? "lanternLit" : "brazierLit") + "  " + std::to_string(n) + "/3", 2.6f);
                if (n >= 3) {
                    keys.insert(lantern ? "lanterns" : "braziers"); hunt = true; trail.clear(); hunch = 0; illusionT = 12; mapDirty = true;
                    capTitle = T(lantern ? "lanternsAllT" : "braziersAllT"); capBody = T(lantern ? "lanternsAll" : "braziersAll"); capT = 8;
                    profile.unlock(lantern ? ACH_LANTERNS : ACH_BRAZIERS); snd.play("growl", .9f, .6f);
                }
                events.push_back(E_SAVE);
            } else if (p.type == PR_MAN) { run.metMan = true; ask(CH_MAN, tg.idx); }
            else if (p.type == PR_GOLD) { snd.play("openwardrobe.mp3", .85f); ask(CH_GOLD, tg.idx); }
            else if (p.type == PR_COFFIN) { snd.play("creak", 1, .5f); ask(CH_COFFIN, tg.idx); }
            else if (p.type == PR_POD) { snd.play("sting", .8f, 1.8f); events.push_back(E_ROBALIEN); }
        }
    }
    // Tercih ekranındaki seçenekler. Sonuncusu her zaman geri çekilmektir (CH_EXIT dışında).
    vector<Opt> options() const {
        switch (choice) {
        case CH_MAN: return { { T("o_man_help"), batteries > 0 }, { T("o_man_leave"), true }, { T("o_back"), true } };
        case CH_GOLD: return { { T("o_gold_take"), true }, { T("o_gold_leave"), true } };
        case CH_RING: return { { T("o_ring_take"), true }, { T("o_ring_leave"), true } };
        case CH_COFFIN: return { { T("o_cof_seal"), run.amuletCount() == 3 }, { T("o_cof_burn"), batteries >= 2 }, { T("o_cof_ring"), run.ring }, { T("o_back"), true } };
        case CH_EXIT: return { { T("o_exit_road"), true }, { T("o_exit_chip"), true } };
        default: return {};
        }
    }
    void choose(int i) {
        auto o = options(); if (i < 0 || i >= (int)o.size() || !o[i].ok) return;
        int kind = choice; choice = CH_NONE;
        Prop* p = choiceProp >= 0 && choiceProp < (int)props.size() ? &props[choiceProp] : nullptr;
        if (kind == CH_MAN && p) {
            if (i == 0) { batteries--; run.savedMan = true; run.leftMan = false; p->on = true; mapDirty = true; profile.unlock(ACH_SAVEMAN); capTitle = T("manSavedT"); capBody = T("manSaved"); capT = 8; snd.play("paper"); events.push_back(E_SAVE); }
            else if (i == 1) { run.leftMan = true; capTitle = T("manLeftT"); capBody = T("manLeft"); capT = 6; snd.play("whisper5.mp3", .8f); events.push_back(E_SAVE); }
        } else if (kind == CH_GOLD && p) {
            if (i == 0) { run.gold = true; p->on = true; hunt = true; hunch = 0; makeNoise(p->x + .5f, p->y + .5f, 30); alert = std::max(alert, .6f); profile.unlock(ACH_GOLD); say(T("goldTaken"), 4); snd.play("growl", 1, .7f); snd.play("sting", .8f, .6f); events.push_back(E_SAVE); }
        } else if (kind == CH_RING) {
            run.ringAsked = true;
            if (i == 0) { run.ring = true; hunt = true; hunch = 0; alert = std::max(alert, .6f); makeNoise(px, py, 30); profile.unlock(ACH_RING); say(T("ringTaken"), 4); snd.play("scream", .7f, .7f); events.push_back(E_SAVE); }
        } else if (kind == CH_COFFIN) {
            if (i == 0) ending = peaceReady(run) ? END_PEACE : END_SEAL;
            else if (i == 1) ending = END_ASH;
            else if (i == 2) ending = END_GUARDIAN;
            else return;
            events.push_back(E_ESCAPE);
        } else if (kind == CH_EXIT) { ending = i == 1 ? END_STARS : escapeEnding(run); events.push_back(E_ESCAPE); }
    }
    // Açık çekmecedeki ya da dolaptaki eşyayı al.
    void takeFound(int idx) {
        if (idx < 0 || idx >= (int)search.size()) return;
        SearchObj& o = search[idx]; o.searched = true; o.opened = true;
        if (o.items.empty()) { say(T("emptySearchMsg")); return; }
        snd.play("paper", 1);
        capTitle.clear(); capBody.clear(); capT = 6;
        for (auto& it : o.items) {
            string id = it.id, name, desc; itemText(it, name, desc);
            string extra;
            if (id == "main_key" || id == "gate_key") {
                keys.insert(id); hunt = true; trail.clear(); hunch = 0; illusionT = 14; capT = 8;
                extra = T(id == "gate_key" ? "goToGateHint" : "goToExitHint"); events.push_back(E_SAVE);
            } else if (id.rfind("kapi_", 0) == 0) { keys.insert(id); events.push_back(E_SAVE); }
            else if (id.rfind("half_", 0) == 0) {
                keys.insert(id); capT = 7; extra = "  (" + std::to_string(halves()) + "/2)";
                if (halves() == 2) { hunt = true; hunch = 0; illusionT = 12; extra += "\n" + T("halvesDone"); snd.play("growl", .8f, .6f); }
                events.push_back(E_SAVE);
            } else if (id.rfind("amulet_", 0) == 0) {
                run.amulet |= 1 << (int)Clamp((float)(id.back() - 97), 0, 2); capT = 7; extra = "  (" + std::to_string(run.amuletCount()) + "/3)";
                if (run.amuletCount() == 3) profile.unlock(ACH_AMULET);
                events.push_back(E_SAVE);
            } else if (id == "battery") { batteries++; extra = " " + T("batteryInInventoryHint") + std::to_string(batteries) + "]"; }
            if (!capTitle.empty()) { capTitle += "  +  "; capBody += "\n"; }
            capTitle += name; capBody += desc + extra;
        }
    }
    void toggleLamp() {
        if (reload > 0) return;
        if (!lamp && battery <= 0) { say(T("batteryDeadMsg")); return; }
        lamp = !lamp; if (lamp) snd.play("lamp.mp3", .7f); else snd.stop("lamp.mp3");
    }
    void useBattery() { if (batteries > 0 && reload <= 0) { batteries--; reload = 2.4f; lamp = false; snd.play("reload.mp3", .85f); } }

    // ── Saklanma ve kamera ──────────────────────────────────────────────────
    static float smooth01(float k) { k = Clamp(k, 0, 1); return k * k * (3 - 2 * k); }
    static float facingAngle(int f) { const float A[4] = { -PI / 2, PI / 2, 0, PI }; return A[f & 3]; }
    float hideProgress() const { float k = 1 - hideAnim / 1.2f; return hideEntering ? k : 1 - k; } // 0 dışarıda, 1 içeride
    // Saklanılan dolabın kapak açıklığı.
    float hideDoor(int i) const {
        if (hideAnim <= 0 || i != hideAnimSpot) return 0;
        float k = 1 - hideAnim / 1.2f; return smooth01(k / .28f) * (1 - smooth01((k - .72f) / .28f));
    }
    void camera(float& x, float& y, float& a) const {
        x = px; y = py; a = pa;
        int i = hidden >= 0 ? hidden : hideAnim > 0 ? hideAnimSpot : -1;
        if (i < 0 || i >= (int)hides.size()) return;
        const HideSpot& h = hides[i]; float fa = facingAngle(h.facing), back = h.type == FUR_BUSH ? 0 : .25f;
        float ix = h.x + .5f - cosf(fa) * back, iy = h.y + .5f - sinf(fa) * back;
        if (hidden >= 0) { x = ix; y = iy; return; }
        float m = smooth01((hideProgress() - .22f) / .56f);
        x = Lerp(savedX, ix, m); y = Lerp(savedY, iy, m); a = savedA + angDiff(fa, savedA) * m;
    }

    // ── Güncelleme ──────────────────────────────────────────────────────────
    void update(float dt) {
        t += dt; if (msgT > 0) msgT -= dt; if (capT > 0) capT -= dt;
        for (auto& o : search) if (o.opened && o.open < 1) o.open = std::min(1.f, o.open + dt * 1.8f);
        for (auto& p : props) if (p.type == PR_GOLD) p.open = Clamp(p.open + ((p.on || choice == CH_GOLD) ? dt : -dt) * 1.8f, 0, 1);
        updatePlayer(dt);
        updateEnemy(dt);
        updateAmbience(dt);
    }
    void updatePlayer(float dt) {
        float lx = GetMouseDelta().x * .0023f * cfg.sens + padAxis(GAMEPAD_AXIS_RIGHT_X) * 2.8f * cfg.sens * dt;
        float ly = GetMouseDelta().y * .0016f * cfg.sens + padAxis(GAMEPAD_AXIS_RIGHT_Y) * 1.6f * cfg.sens * dt;
        pa += lx; pitch = Clamp(pitch - (cfg.invertY ? -ly : ly), -.32f, .32f);
        auto hit = [&](int a) { return IsKeyPressed(cfg.keys[a]); };
        auto down = [&](int a) { return IsKeyDown(cfg.keys[a]); };
        if (hit(A_USE) || padHit(GAMEPAD_BUTTON_RIGHT_FACE_DOWN) || IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) interact();
        if (hit(A_LAMP) || padHit(GAMEPAD_BUTTON_RIGHT_FACE_UP)) toggleLamp();
        if (hit(A_RELOAD) || padHit(GAMEPAD_BUTTON_LEFT_TRIGGER_1)) useBattery();
        if (hit(A_CROUCH) || padHit(GAMEPAD_BUTTON_RIGHT_FACE_RIGHT)) crouch = !crouch;
        bool runKey = down(A_RUN) || padDown(GAMEPAD_BUTTON_RIGHT_TRIGGER_2);
        // saklanma animasyonu
        if (hideAnim > 0) {
            hideAnim -= dt;
            if (hideAnim <= 0) {
                HideSpot& h = hides[hideAnimSpot];
                if (hideEntering) {
                    hidden = hideAnimSpot;
                    px = h.x + .5f; py = h.y + .5f; pa = facingAngle(h.facing); pitch = 0; lamp = false; breath = 100; snd.stop("lamp.mp3");
                } else { px = savedX; py = savedY; pa = savedA; }
            }
        }
        holdBreath = hidden >= 0 && runKey && breath > 0;
        if (hidden >= 0 && hides[hidden].type != FUR_BUSH) { // aralıklardan sınırlı bakış
            float fa = facingAngle(hides[hidden].facing); pa = fa + Clamp(angDiff(pa, fa), -.55f, .55f);
        }
        breath = Clamp(breath + (holdBreath ? -24 : 18) * dt, 0, 100);
        float mx = 0, my = 0;
        if (hidden < 0 && hideAnim <= 0) {
            float f = (float)(down(A_FWD) || IsKeyDown(KEY_UP)) - (float)(down(A_BACK) || IsKeyDown(KEY_DOWN)) - padAxis(GAMEPAD_AXIS_LEFT_Y);
            float r = (float)(down(A_RIGHT) || IsKeyDown(KEY_RIGHT)) - (float)(down(A_LEFT) || IsKeyDown(KEY_LEFT)) + padAxis(GAMEPAD_AXIS_LEFT_X);
            mx = cosf(pa) * f - sinf(pa) * r; my = sinf(pa) * f + cosf(pa) * r;
        }
        float len = hypotf(mx, my); bool isMoving = len > .1f;
        bool run = runKey && isMoving && !crouch && !exhausted && stam > 0;
        float spd = run ? 4.0f : crouch ? 1.0f : 2.1f;
        if (isMoving) {
            if (len > 1) { mx /= len; my /= len; }
            const float R = .22f;
            auto blocked = [&](float x, float y) {
                // mezar çukurunun üstünden yürünmez (içine düşmüşse dışarı çıkabilir)
                if (chapter == 2 && graveNorm(x, y) < 1 && graveNorm(x, y) < graveNorm(px, py)) return true;
                for (int cy = (int)floorf(y - R); cy <= (int)floorf(y + R); cy++) for (int cx = (int)floorf(x - R); cx <= (int)floorf(x + R); cx++) {
                    int c = cellAt(cx, cy); if (c == C_EMPTY) continue;
                    if (c != C_TREE) return true;
                    if (hypotf(x - cx - .5f, y - cy - .5f) < .17f + R * .8f) return true; // ağacın yalnızca gövdesi engeller
                }
                return false; };
            float nx = px + mx * spd * dt, ny = py + my * spd * dt;
            if (!blocked(nx, py)) px = nx;
            if (!blocked(px, ny)) py = ny;
            bob += dt * spd * 3.2f; stepTimer -= dt;
            if (stepTimer <= 0) {
                stepTimer = run ? .27f : crouch ? .7f : .46f;
                snd.play("step", crouch ? .12f : run ? .8f : .45f, frand(.85f, 1.15f));
                if (!crouch) { noiseX = px; noiseY = py; noiseTime = t; noiseRange = run ? 9.f : 4.5f; }
            }
            trailT += dt;
            if (trailT > .55f && !crouch && chapter == 1) { trailT = 0; trail.push_back({ px, py }); if (trail.size() > 24) trail.erase(trail.begin()); }
        }
        eye += ((crouch ? .34f : .5f) - eye) * std::min(1.f, dt * 10);
        stam = Clamp(stam + (run ? -28 : 16) * dt, 0, 100);
        if (stam <= 0) exhausted = true; else if (stam >= 20) exhausted = false;
        snd.loop("breath_tired.mp3", exhausted ? .8f : 0, false);
        snd.loop("breath_hide.mp3", hidden >= 0 && !holdBreath ? .55f : 0, false, 4);
        if (lamp) {
            battery = std::max(0.f, battery - (diff == D_INSANE ? 3.2f : diff == D_HARD ? 2.4f : 1.7f) * dt);
            if (battery <= 0) { lamp = false; say(T("batteryOutMsg")); snd.stop("lamp.mp3"); }
        }
        lampAnim = Clamp(lampAnim + (lamp ? 1 : -1) * dt / .45f, 0, 1);
        if (reload > 0) { reload -= dt; if (reload <= 0) { battery = 85; say(T("batterySwappedMsg")); toggleLamp(); } }
        if (chapter == 2 && !graveSeen && hidden < 0 && dist2d(px, py, 10.5f, 11.5f) < 3.0f && lineClear(px, py, 10.5f, 11.5f, 0)) { graveSeen = true; events.push_back(E_GRAVE); }
        if (!jumpDone && notesGot >= jumpTrigger) { jumpDone = true; events.push_back(E_JUMPSCARE); }
        // Gizli easter egg: karanlıkta, çömelmiş halde gizli duvara bak.
        if (chapter == 1 && crouch && !lamp && hidden < 0 && !isMoving && (int)px == SECRET_X && (int)py == SECRET_Y + 1 && fabsf(angDiff(pa, -PI / 2)) < .6f) {
            secretT += dt; if (secretT > 3 && secretT - dt <= 3) events.push_back(E_SECRET);
        } else secretT = 0;
    }

    int pickPatrol() const {
        float best = -1e9f; int bi = patIdx;
        for (int i = 0; i < (int)patrol.size(); i++) {
            if (i == patIdx) continue;
            float d = dist2d(ex, ey, patrol[i].x, patrol[i].y);
            auto h = heat.find((int)patrol[i].y / 5 * 100 + (int)patrol[i].x / 5);
            auto v = visited.find(i); float recent = v != visited.end() ? std::max(0.f, 1 - (t - v->second) / 90) * 9 : 0;
            float score = -d * .25f + (h != heat.end() ? std::min(h->second, 12.f) * .2f * diffMul() : 0) - recent + frand(0, 5);
            if (score > best && openSpot(patrol[i].x, patrol[i].y, .1f)) { best = score; bi = i; }
        }
        return bi;
    }
    // İz kaybolunca yakındaki saklanma yerlerini sırayla yoklar.
    void planSearch() {
        toCheck.clear();
        vector<std::pair<float, int>> c;
        for (int i = 0; i < (int)hides.size(); i++) {
            float d = dist2d(seenX, seenY, hides[i].x + .5f, hides[i].y + .5f);
            if (d < 8) c.push_back({ d - hides[i].uses * 2.5f, i });
        }
        std::sort(c.begin(), c.end());
        for (int i = 0; i < (int)c.size() && i < 1 + diff; i++) toCheck.push_back(c[i].second);
    }
    void updateEnemy(float dt) {
        float d = dist2d(ex, ey, px, py);
        bool see = canSee();
        float gain = (lamp ? 3.0f : crouch ? .8f : 1.7f) * diffMul() * (d < 5 ? 2.f : 1.f);
        if (see) alert = std::min(1.f, alert + dt * gain); else alert = std::max(hunt ? .4f : 0.f, alert - dt * .12f);
        heatTimer += dt;
        if (heatTimer > 1) { heatTimer = 0; for (auto& h : heat) h.second *= .985f; heat[(int)py / 5 * 100 + (int)px / 5] += 1; }
        if (see && alert > .3f) {
            if (dt > 0 && t - seenTime < .5f) { seenVX = Lerp(seenVX, (px - seenX) / dt, .1f); seenVY = Lerp(seenVY, (py - seenY) / dt, .1f); } else seenVX = seenVY = 0;
            seenX = px; seenY = py; seenTime = t; searched = false; toCheck.clear(); checkSpot = -1; doorUrgency = 0; wait = 0;
        }
        bool heard = hidden < 0 && t - noiseTime < .8f && dist2d(ex, ey, noiseX, noiseY) < noiseRange * (alert > .5f ? 1.35f : 1.f) * (diff == D_INSANE ? 1.25f : 1.f);
        if (heard && !see) alert = std::max(alert, .55f);
        float tx = ex, ty = ey, speed = 1.4f; float since = t - seenTime;
        if (knownSpot >= 0 && !see) { // saklanırken görüldün
            Vector2 f = frontOf(hides[knownSpot].x, hides[knownSpot].y, hides[knownSpot].facing);
            mode = M_CHECK; tx = f.x; ty = f.y; speed = 3.0f;
            if (dist2d(ex, ey, tx, ty) < .45f) { if (hidden == knownSpot) events.push_back(E_DEATH); knownSpot = -1; }
        } else if (see && alert > .3f) {
            mode = M_CHASE; speed = (diff == D_INSANE ? 4.55f : diff == D_HARD ? 4.15f : 3.75f) * std::min(chMul(), 1.07f);
            float lead = Clamp(d / speed, 0, .8f) * (diff == D_NORMAL ? .4f : .8f);
            tx = px + seenVX * lead; ty = py + seenVY * lead;
            if (solid(tx, ty) || !lineClear(ex, ey, tx, ty, 0)) { tx = px; ty = py; }
        } else if (since < 2.5f) { // kaçış yönünü tahmin et
            mode = M_CHASE; speed = 3.6f * (diff == D_INSANE ? 1.15f : 1);
            tx = seenX; ty = seenY;
            for (float k = 1.8f; k > .2f; k -= .3f) { float qx = seenX + seenVX * k, qy = seenY + seenVY * k; if (!solid(qx, qy) && lineClear(seenX, seenY, qx, qy, 0)) { tx = qx; ty = qy; break; } }
        } else if (heard) {
            mode = M_INVESTIGATE; speed = 2.8f * diffMul(); tx = noiseX; ty = noiseY; checkSpot = -1; wait = 0;
        } else if (!searched) {
            planSearch(); searched = true; mode = M_INVESTIGATE; tx = seenX; ty = seenY; speed = 2.8f * diffMul(); noiseX = seenX; noiseY = seenY;
        } else if (!toCheck.empty() || checkSpot >= 0) {
            if (checkSpot < 0) { checkSpot = toCheck.front(); toCheck.erase(toCheck.begin()); checkTimer = 2.2f; }
            HideSpot& h = hides[checkSpot]; Vector2 f = frontOf(h.x, h.y, h.facing);
            mode = M_CHECK; tx = f.x; ty = f.y; speed = 2.3f * diffMul();
            if (dist2d(ex, ey, tx, ty) < .45f) {
                speed = 0; if (checkTimer >= 2.2f) { snd.play("creak", .9f, .7f); }
                checkTimer -= dt; ea += angDiff(atan2f(h.y + .5f - ey, h.x + .5f - ex), ea) * std::min(1.f, dt * 5);
                if (checkTimer <= 0) {
                    float p = .2f + .15f * diff + .12f * std::max(0, h.uses - 1);
                    if (holdBreath) p *= .08f;
                    if (hidden == checkSpot && frand() < p) events.push_back(E_DEATH);
                    checkSpot = -1;
                }
            }
        } else if (doorUrgency > 0) {
            mode = M_INVESTIGATE; tx = doorX; ty = doorY; speed = doorUrgency >= 2 ? 3.0f : 1.8f;
            if (dist2d(ex, ey, tx, ty) < 1.2f) doorUrgency = 0;
        } else if (hunt && chapter == 1 && !trail.empty()) {
            mode = M_TRACK; tx = trail.front().x; ty = trail.front().y; speed = 2.7f * diffMul();
            if (dist2d(ex, ey, tx, ty) < .55f) trail.erase(trail.begin());
        } else if (hunt) { // aralıklarla yaklaşık yerini sezer
            hunch -= dt; mode = M_INVESTIGATE; speed = 2.4f * diffMul();
            if (hunch <= 0 || dist2d(ex, ey, noiseX, noiseY) < .8f) { hunch = frand(5, 9) / diffMul(); Vector2 s = safeSpot(px + frand(-4, 4), py + frand(-4, 4)); noiseX = s.x; noiseY = s.y; }
            tx = noiseX; ty = noiseY;
        } else {
            mode = M_PATROL; speed = 1.4f * diffMul();
            tx = patrol[patIdx].x; ty = patrol[patIdx].y;
            if (dist2d(ex, ey, tx, ty) < .45f) { visited[patIdx] = t; patIdx = pickPatrol(); }
        }
        // hareket
        float gx = tx, gy = ty;
        if (!lineClear(ex, ey, tx, ty, .3f)) {
            pathTimer -= dt;
            if (path.empty() || pathTimer <= 0 || dist2d(tx, ty, pathGX, pathGY) > .8f) { path = findPath(ex, ey, tx, ty); pathTimer = .5f; pathGX = tx; pathGY = ty; }
            while (path.size() > 1 && (dist2d(ex, ey, path[0].x, path[0].y) < .2f || lineClear(ex, ey, path[1].x, path[1].y, .3f))) path.erase(path.begin());
            if (!path.empty()) { gx = path[0].x; gy = path[0].y; }
        } else path.clear();
        float dx = gx - ex, dy = gy - ey, len = hypotf(dx, dy); moving = false;
        if (len > .05f && speed > 0) {
            float st = std::min(speed * dt, len), mx = dx / len * st, my = dy / len * st;
            auto fits = [&](float x, float y) { return openSpot(x, y, .18f); };
            if (fits(ex + mx, ey + my)) { ex += mx; ey += my; moving = true; }
            else if (fits(ex + mx, ey)) { ex += mx; moving = fabsf(mx) > st * .2f; }
            else if (fits(ex, ey + my)) { ey += my; moving = fabsf(my) > st * .2f; }
            if (!moving) { // köşeye takılınca hücre ortasına yanaş
                float cx = floorf(ex) + .5f - ex, cy = floorf(ey) + .5f - ey, cl = hypotf(cx, cy);
                if (cl > .02f) { ex += cx / cl * st; ey += cy / cl * st; }
                stuck += dt;
            } else stuck = std::max(0.f, stuck - dt);
            ea += angDiff(atan2f(dy, dx), ea) * std::min(1.f, dt * (alert > .5f ? 12 : 5));
        } else if (speed > 0) stuck += dt;
        if (stuck > 1.8f) {
            stuck = 0; path.clear(); doorUrgency = 0; checkSpot = -1; knownSpot = -1; seenTime = -99; searched = true;
            visited[patIdx] = t; patIdx = pickPatrol(); if (!trail.empty()) trail.erase(trail.begin()); hunch = 0; Vector2 s = safeSpot(ex, ey); ex = s.x; ey = s.y;
        }
        running = moving && speed > 2.5f;
        d = dist2d(ex, ey, px, py);
        if (moving) {
            enemyStep -= dt;
            if (enemyStep <= 0) {
                enemyStep = running ? .38f : .65f;
                float right = sinf(angDiff(atan2f(ey - py, ex - px), pa));
                if (d < 11) snd.play("gulyabaniayaksesi.mp3", Clamp(1 - d / 11, 0, 1) * (lineClear(px, py, ex, ey, 0) ? .9f : .45f), frand(.92f, 1.08f), .5f - right * .4f);
            }
        }
        if (d < .55f && hidden < 0 && hideAnim <= 0) events.push_back(E_DEATH);
    }
    void updateAmbience(float dt) {
        float d = dist2d(ex, ey, px, py);
        float f = std::max(0.f, 1 - d / 8) * .5f + alert * .5f; fear += (f - fear) * std::min(1.f, dt * 3);
        heartT -= dt; if (fear > .12f && heartT <= 0) { snd.play("heart", fear); heartT = .95f - fear * .55f; }
        creakT -= dt; if (creakT <= 0) { snd.play("creak", .35f, frand(.7f, 1.3f), frand(.1f, .9f)); creakT = frand(6, 16) / diffMul(); }
        whisperT -= dt; if (whisperT <= 0) { snd.play("whisper" + std::to_string(GetRandomValue(1, 14)) + ".mp3", .5f, 1, frand(.15f, .85f)); whisperT = frand(10, 22) / diffMul(); }
        bool chase = alert > .55f && d < 9 && mode == M_CHASE;
        bool keyMusic = hunt && !chase;
        snd.loop("kovalamaca.mp3", chase ? .9f : 0, true, chase ? 3.f : .5f);
        snd.loop(outdoor() ? "key2.mp3" : "key1.mp3", keyMusic ? .6f : 0, true, .7f);
        snd.loop(outdoor() ? "ambient2.mp3" : "ambient.mp3", chase || keyMusic ? .15f : .55f);
        flickerT -= dt;
        if (flickerT <= 0) {
            bool dip = frand() < .25f + fear * .5f;
            flicker = dip ? frand(.35f, .75f) : 1; flickerT = dip ? frand(.05f, .2f) : frand(.8f, 3.5f) * (1.2f - fear);
        }
        updateHorror(dt);
        // hayalet görüntü
        if (illusion) {
            float dx = px - ix, dy = py - iy, l = hypotf(dx, dy);
            ix += dx / l * 4.2f * dt; iy += dy / l * 4.2f * dt;
            if (l < .9f || solid(ix, iy)) { illusion = false; snd.play("sting", .7f); }
        } else if (hunt) {
            illusionT -= dt;
            if (illusionT <= 0) {
                illusionT = frand(22, 40) / diffMul();
                for (float r = 6; r > 3; r -= .5f) { float qx = px + cosf(pa) * r, qy = py + sinf(pa) * r; if (openSpot(qx, qy) && lineClear(px, py, qx, qy, .15f)) { illusion = true; ix = qx; iy = qy; break; } }
            }
        }
    }

    // Oyuncunun baktığı yönde, görüş hattında boş bir nokta arar.
    bool spotAhead(float minR, float maxR, float& x, float& y) {
        for (int i = 0; i < 24; i++) {
            float a = pa + frand(-.35f, .35f), r = frand(minR, maxR), qx = px + cosf(a) * r, qy = py + sinf(a) * r;
            if (openSpot(qx, qy, .2f) && lineClear(px, py, qx, qy, .15f) && dist2d(qx, qy, ex, ey) > 3) { x = qx; y = qy; return true; }
        }
        return false;
    }
    // Yalnızca atmosfer: bunların hiçbiri oyuncuya zarar vermez.
    void updateHorror(float dt) {
        float d = dist2d(ex, ey, px, py), rel = angDiff(atan2f(ey - py, ex - px), pa);
        if (d < 5.5f && lamp) flicker = std::min(flicker, frand() < (5.5f - d) / 14 ? frand(.2f, .7f) : 1.f);
        growlT -= dt;
        if (d < 5.5f && fabsf(rel) > 1.9f && growlT <= 0) { snd.play("growl", Clamp(1.1f - d / 6, .2f, .95f), frand(.85f, 1.05f), .5f - sinf(rel) * .4f); growlT = frand(2.0f, 3.2f); }
        knockT -= dt;
        if (knockT <= 0) { snd.play("knock", frand(.35f, .7f), frand(.75f, 1.15f), frand(.1f, .9f)); knockT = frand(20, 45); }
        behindT -= dt;
        if (behindT <= 0) { // arkandan yaklaşan adımlar... sonra sessizlik
            if (behindSteps < 5) { snd.play("gulyabaniayaksesi.mp3", .18f + behindSteps * .1f, frand(.8f, .9f), frand(.4f, .6f)); behindSteps++; behindT = .55f - behindSteps * .04f; }
            else { snd.play("whisper" + std::to_string(GetRandomValue(1, 14)) + ".mp3", .85f); behindSteps = 0; behindT = frand(35, 70); }
        }
        if (blackout > 0) blackout -= dt;
        else if (hidden < 0 && (blackT -= dt) <= 0) { // bütün ışıklar söner; dönünce karşında biri vardır
            blackT = frand(60, 110) / diffMul(); blackout = 1.7f; snd.play("knock", .8f, .6f); snd.play("growl", .6f, .7f);
            if (spotAhead(2.2f, 3.8f, ghx, ghy)) { ghost = true; ghLife = 2.5f; ghTurn = 1; }
        }
        if (ghost) {
            ghLife -= dt; float gd = dist2d(px, py, ghx, ghy);
            if (ghTurn <= 0 && gd < 5.2f) { ghTurn = .01f; ghLife = std::min(ghLife, .85f); snd.play("sting", .9f, .75f); }
            if (ghTurn > 0) ghTurn = std::min(1.f, ghTurn + dt * 3);
            if (ghLife <= 0 || gd < 1.3f) { ghost = false; snd.play("whisper" + std::to_string(GetRandomValue(1, 14)) + ".mp3", .7f); }
        } else if (hidden < 0 && alert < .5f && (ghostT -= dt) <= 0) { // koridorun ucunda sırtı dönük biri
            ghostT = 3;
            if (spotAhead(6, 10, ghx, ghy)) { ghost = true; ghLife = 5.5f; ghTurn = 0; ghostT = frand(28, 55) / diffMul(); snd.play("creak", .5f, .55f); }
        }
    }

    // ── Kayıt ───────────────────────────────────────────────────────────────
    static string saveFile() { return userDir() + "save.txt"; }
    static string chapterFile(int ch) { return userDir() + "chapter" + std::to_string(ch) + ".txt"; }
    void save(const string& path = "") const {
        std::ofstream f(path.empty() ? saveFile() : path);
        f << "v 2\n" << chapter << " " << diff << "\n" << px << " " << py << " " << pa << "\n" << battery << " " << batteries << " " << hunt << " " << graveSeen << " " << jumpDone << " " << usedHide << "\n";
        run.write(f);
        f << keys.size(); for (auto& k : keys) f << " " << k; f << "\n";
        for (auto& n : notes) f << n.taken << " "; f << "\n";
        for (auto& d : doors) f << d.unlocked << " "; f << "\n";
        for (auto& p : props) f << p.on << " "; f << "\n";
        f << search.size() << "\n";
        for (auto& o : search) { f << o.searched << " " << o.opened << " " << o.items.size() << "\n"; for (auto& i : o.items) f << i.id << "\t" << i.name << "\t" << i.desc << "\n"; }
    }
    bool restore(const string& path = "") {
        std::ifstream f(path.empty() ? saveFile() : path); string v; int ver, ch, d;
        if (!(f >> v >> ver >> ch >> d) || ver != 2 || ch < 1 || ch > LAST_CHAPTER || d < 0 || d > 2) return false;
        Game g; g.load(ch, d);
        f >> g.px >> g.py >> g.pa >> g.battery >> g.batteries >> g.hunt >> g.graveSeen >> g.jumpDone >> g.usedHide;
        if (!g.run.read(f)) return false;
        size_t n = 0; f >> n; for (size_t i = 0; i < n && i < 24; i++) { string k; f >> k; g.keys.insert(k); }
        for (auto& x : g.notes) { f >> x.taken; g.notesGot += x.taken; }
        for (auto& x : g.doors) f >> x.unlocked;
        for (auto& x : g.props) { f >> x.on; if (x.type == PR_GOLD) x.open = x.on; }
        f >> n; if (n != g.search.size()) return false;
        static std::set<string> pool; // yüklenen metinlerin kalıcı deposu
        for (auto& o : g.search) {
            size_t c = 0; f >> o.searched >> o.opened >> c; f.ignore(); o.items.clear(); o.open = o.opened;
            for (size_t i = 0; i < c && i < 3; i++) {
                string l; std::getline(f, l); auto p = split(l, '\t'); if (p.empty()) return false; p.resize(3);
                o.items.push_back({ pool.insert(p[0]).first->c_str(), pool.insert(p[1]).first->c_str(), pool.insert(p[2]).first->c_str() });
            }
        }
        if (!f) return false;
        // Düşmanı oyuncudan uzağa koy.
        float best = 0; for (auto& p : g.patrol) { float dd = dist2d(p.x, p.y, g.px, g.py); if (dd > best && g.openSpot(p.x, p.y)) { best = dd; g.ex = p.x; g.ey = p.y; } }
        *this = g; return true;
    }
    // Gizli duvarın önüne yürünebiliyor mu?
    bool secretReachable() const {
        auto p = findPath(px, py, SECRET_X + .5f, SECRET_Y + 1.5f);
        return !p.empty() && (int)p.back().x == SECRET_X && (int)p.back().y == SECRET_Y + 1 && cellAt(SECRET_X, SECRET_Y) == C_WALL;
    }
    // Bölüm bitirilebiliyor mu? (kapılar anahtar sırasıyla açılır) Eksik kalan eşya sayısını da bildirir.
    bool completable(int* unreachable = nullptr) const {
        Game g = *this; bool done = false;
        for (int pass = 0; pass < 14; pass++) {
            vector<char> vis(g.W * g.H, 0); std::queue<int> q; int s = (int)g.py * g.W + (int)g.px; q.push(s); vis[s] = 1;
            while (!q.empty()) { int c = q.front(); q.pop(); for (int k : { 1, -1, g.W, -g.W }) { int n = c + k; if (n < 0 || n >= g.W * g.H || vis[n] || g.cellAt(n % g.W, n / g.W) != C_EMPTY) continue; vis[n] = 1; q.push(n); } }
            auto seen = [&](int x, int y) { return x >= 0 && y >= 0 && x < g.W && y < g.H && vis[y * g.W + x]; };
            auto nearAny = [&](int x, int y) { return seen(x + 1, y) || seen(x - 1, y) || seen(x, y + 1) || seen(x, y - 1); };
            auto front = [&](int x, int y, int f) { const int D[4][2] = { {0,-1},{0,1},{1,0},{-1,0} }; return seen(x + D[f][0], y + D[f][1]); };
            bool progress = false;
            for (auto& o : g.search) if (!o.searched && (o.type == FUR_CHEST ? nearAny(o.x, o.y) : front(o.x, o.y, o.facing))) { o.searched = true; for (auto& i : o.items) g.keys.insert(i.id); progress = true; }
            for (auto& p : g.props) if (!p.on && (p.type == PR_LANTERN || p.type == PR_BRAZIER) && nearAny(p.x, p.y)) { p.on = true; progress = true; if (g.litCount(p.type) == 3) g.keys.insert(p.type == PR_LANTERN ? "lanterns" : "braziers"); }
            for (auto& dr : g.doors) {
                if (!nearAny(dr.x, dr.y) || !g.hasKey(dr)) continue;
                if (isExit(dr.key)) done = true;
                else if (dr.key != "kapi_b" && !dr.unlocked) { dr.unlocked = true; progress = true; }
            }
            if (!progress) {
                if (unreachable) {
                    *unreachable = 0;
                    if (g.chapter > 2) {
                        for (auto& o : g.search) *unreachable += !o.searched;
                        for (auto& h : g.hides) *unreachable += !front(h.x, h.y, h.facing) && !(h.type == FUR_BUSH && nearAny(h.x, h.y));
                        for (auto& p : g.props) if (p.type == PR_MAN || p.type == PR_POD || p.type == PR_GOLD || p.type == PR_COFFIN) *unreachable += !nearAny(p.x, p.y);
                        for (auto& nt : g.notes) *unreachable += !seen((int)nt.x, (int)nt.y);
                    }
                }
                break;
            }
        }
        return done;
    }
};
#include "levels.h"
