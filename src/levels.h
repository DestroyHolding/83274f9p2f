// Yeni bölümler: orman (3), terk edilmiş köy (4), Gulyabani'nin ini (5).
// Haritalar sabit tohumla kurulur; her oyunda aynıdır. game.h içinden dahil edilir.
#pragma once

struct Rng { unsigned s; int next(int n) { s = s * 1103515245u + 12345u; return (int)((s >> 16) % (unsigned)n); } };

struct LevelBuilder {
    Game& g; Rng rng;
    void init(int w, int h, char fill) { g.W = w; g.H = h; g.map.assign(h, string(w, fill)); }
    void set(int x, int y, char c) { if (x >= 0 && y >= 0 && x < g.W && y < g.H) g.map[y][x] = c; }
    char get(int x, int y) const { return x >= 0 && y >= 0 && x < g.W && y < g.H ? g.map[y][x] : '1'; }
    void rect(int x0, int y0, int x1, int y1, char c) { for (int y = y0; y <= y1; y++) for (int x = x0; x <= x1; x++) set(x, y, c); }
    void disk(int cx, int cy, float r, char c) { for (int y = cy - (int)r - 1; y <= cy + (int)r + 1; y++) for (int x = cx - (int)r - 1; x <= cx + (int)r + 1; x++) if (hypotf((float)(x - cx), (float)(y - cy)) <= r) set(x, y, c); }
    void path(int x0, int y0, int x1, int y1) { // 2 hücre genişliğinde dolambaçlı patika
        int x = x0, y = y0;
        while (x != x1 || y != y1) {
            rect(x, y, x + 1, y + 1, '0');
            bool hx = x != x1 && (y == y1 || rng.next(abs(x1 - x) + abs(y1 - y)) < abs(x1 - x));
            if (hx) x += x1 > x ? 1 : -1; else y += y1 > y ? 1 : -1;
        }
        rect(x, y, x + 1, y + 1, '0');
    }
    void search(int x, int y, int type, int facing, vector<ItemDef> items = {}) { set(x, y, '0'); SearchObj o; o.x = x; o.y = y; o.type = type; o.facing = facing; o.items = items; g.search.push_back(o); }
    void hide(int x, int y, int type, int facing) { set(x, y, '0'); g.hides.push_back({ x, y, type, facing }); }
    void prop(int x, int y, int type, int facing = 1) { set(x, y, '0'); g.props.push_back({ x, y, type, facing }); }
    void note(int x, int y) { g.notes.push_back({ x + .5f, y + .5f }); }
    // Eşyaların bir kısmını gaz yağıyla doldurur, verilenleri rastgele dağıtır.
    void scatter(vector<ItemDef> special, int oil) {
        vector<int> free; for (int i = 0; i < (int)g.search.size(); i++) if (g.search[i].items.empty()) free.push_back(i);
        auto take = [&]() { int k = GetRandomValue(0, (int)free.size() - 1), i = free[k]; free.erase(free.begin() + k); return i; };
        for (auto& it : special) if (!free.empty()) g.search[take()].items = { it };
        for (int i = 0; i < oil && !free.empty(); i++) g.search[take()].items = { ItemDef{ "battery", "", "" } };
    }
    void patrolGrid(int step) {
        for (int y = 3; y < g.H - 2; y += step) for (int x = 3; x < g.W - 2; x += step)
            for (int r = 0; r < 3; r++) { int qx = x + rng.next(3) - 1, qy = y + rng.next(3) - 1; if (g.openSpot(qx + .5f, qy + .5f, .1f)) { g.patrol.push_back({ qx + .5f, qy + .5f }); break; } }
    }
};

// 3. bölüm — orman: üç yol fenerini yak, köy yolunu aç.
static void buildForest(Game& g) {
    LevelBuilder b{ g, { 7771u } };
    b.init(44, 44, 't');
    // seyrek ağaçlık: damalı bırakılan boşluklar dolaşmaya izin verir
    for (int y = 2; y < 42; y++) for (int x = 2; x < 42; x++) if (b.rng.next(100) < 78) b.set(x, y, '0');
    b.rect(0, 0, 43, 1, '1'); b.rect(0, 42, 43, 43, '1'); b.rect(0, 0, 1, 43, '1'); b.rect(42, 0, 43, 43, '1');
    const int P[][2] = { {21,3}, {8,11}, {34,16}, {11,32}, {33,33}, {36,5}, {22,21}, {6,23}, {22,39} };
    const int L[][2] = { {0,1}, {0,2}, {0,6}, {1,7}, {2,6}, {6,3}, {6,4}, {7,3}, {4,8}, {3,8}, {2,5} };
    for (auto& l : L) b.path(P[l[0]][0], P[l[0]][1], P[l[1]][0], P[l[1]][1]);
    for (auto& p : P) b.disk(p[0], p[1], 2.6f, '0');
    g.px = 21.5f; g.py = 3.5f; g.pa = PI / 2; g.ex = 22.5f; g.ey = 32.5f;
    b.prop(8, 11, PR_LANTERN); b.prop(34, 16, PR_LANTERN); b.prop(11, 32, PR_LANTERN);
    b.prop(34, 33, PR_MAN, 3); b.prop(38, 4, PR_POD, 1);
    b.prop(20, 21, PR_CART); b.prop(5, 22, PR_STONE); b.prop(24, 37, PR_STONE);
    b.search(10, 12, FUR_CHEST, 1); b.search(36, 18, FUR_CHEST, 3); b.search(9, 34, FUR_CHEST, 2); b.search(31, 31, FUR_CHEST, 1);
    b.search(24, 20, FUR_CHEST, 3); b.search(5, 25, FUR_CHEST, 1); b.search(17, 4, FUR_CHEST, 2); b.search(38, 30, FUR_CHEST, 0);
    const int H[][3] = { {14,9,1},{27,8,2},{7,17,1},{29,17,3},{18,24,0},{27,26,1},{15,36,0},{30,37,3},{12,27,2},{37,23,1} };
    for (auto& h : H) b.hide(h[0], h[1], FUR_BUSH, h[2]);
    b.note(23, 4); b.note(7, 24); b.note(32, 35);
    b.scatter({ ItemDef{ "amulet_a", "", "" } }, 5);
    // çıkış: güneydeki köy yolu kapısı
    b.rect(21, 39, 23, 41, '0'); b.rect(22, 42, 22, 42, '0');
    g.doors.push_back({ 22, 42, "lanterns", "", "" });
    b.patrolGrid(6);
}

// 4. bölüm — terk edilmiş köy: mahzen anahtarının iki yarısını bul.
static void buildVillage(Game& g) {
    LevelBuilder b{ g, { 4242u } };
    b.init(40, 38, '0');
    b.rect(0, 0, 39, 0, '1'); b.rect(0, 37, 39, 37, '1'); b.rect(0, 0, 0, 37, '1'); b.rect(39, 0, 39, 37, '1');
    // Damı çökmüş evler: dört duvar, iki gedik
    auto house = [&](int x0, int y0, int x1, int y1, int d1x, int d1y, int d2x, int d2y) {
        b.rect(x0, y0, x1, y1, '1'); b.rect(x0 + 1, y0 + 1, x1 - 1, y1 - 1, '0'); b.set(d1x, d1y, '0'); b.set(d2x, d2y, '0');
    };
    house(3, 4, 11, 11, 11, 8, 7, 11);        // A
    house(16, 4, 24, 10, 20, 10, 16, 7);      // B
    house(29, 4, 36, 12, 29, 9, 33, 12);      // C
    house(3, 16, 10, 24, 10, 20, 6, 16);      // D
    house(15, 16, 24, 23, 19, 16, 20, 23);    // E: meydan evi
    house(29, 17, 36, 25, 29, 21, 32, 17);    // F
    house(5, 28, 14, 34, 14, 31, 9, 28);      // G
    house(26, 29, 35, 34, 26, 31, 31, 29);    // H: muhtar evi
    // eşyalar duvar dibinde, odaya bakar (0 kuzey, 1 güney, 2 doğu, 3 batı)
    b.search(5, 5, FUR_CABINET, 1); b.search(4, 9, FUR_DRAWER, 2);
    b.search(22, 5, FUR_CABINET, 1); b.search(23, 8, FUR_DRAWER, 3);
    b.search(31, 5, FUR_DRAWER, 1); b.search(35, 8, FUR_CABINET, 3);
    b.search(4, 22, FUR_CABINET, 2); b.search(8, 23, FUR_DRAWER, 0);
    b.search(16, 18, FUR_DRAWER, 2); b.search(23, 21, FUR_CABINET, 3);
    b.search(35, 23, FUR_DRAWER, 3); b.search(31, 24, FUR_CABINET, 0);
    b.search(6, 33, FUR_CABINET, 0); b.search(13, 29, FUR_DRAWER, 3);
    b.search(34, 30, FUR_CABINET, 3);
    b.hide(9, 5, FUR_WARDROBE, 1); b.hide(18, 5, FUR_LOCKER, 1); b.hide(34, 5, FUR_WARDROBE, 1); b.hide(4, 18, FUR_WARDROBE, 2);
    b.hide(22, 17, FUR_WARDROBE, 1); b.hide(34, 18, FUR_LOCKER, 1); b.hide(8, 29, FUR_WARDROBE, 1); b.hide(30, 33, FUR_LOCKER, 0);
    b.hide(13, 13, FUR_BUSH, 1); b.hide(26, 14, FUR_BUSH, 2); b.hide(18, 28, FUR_BUSH, 0); b.hide(37, 27, FUR_BUSH, 3); b.hide(2, 26, FUR_BUSH, 2);
    b.prop(33, 32, PR_GOLD, 0);
    b.prop(20, 13, PR_WELL); b.prop(25, 26, PR_CART); b.prop(12, 25, PR_CART);
    const int ST[][2] = { {14,3},{26,3},{13,18},{27,12},{2,13},{37,15},{23,28},{16,35},{37,36},{2,36} };
    for (auto& s : ST) b.prop(s[0], s[1], PR_STONE);
    const int TR[][2] = { {2,2},{13,2},{27,2},{37,2},{37,13},{12,14},{27,15},{2,30},{17,31},{23,35},{37,33},{25,19},{13,22},{1,8},{38,19} };
    for (auto& t : TR) b.set(t[0], t[1], 't');
    b.note(6, 7); b.note(19, 19); b.note(29, 31);
    b.scatter({ ItemDef{ "half_a", "", "" }, ItemDef{ "half_b", "", "" }, ItemDef{ "amulet_b", "", "" }, ItemDef{ "amulet_c", "", "" } }, 6);
    g.px = 20.5f; g.py = 2.5f; g.pa = PI / 2; g.ex = 20.5f; g.ey = 26.5f;
    // çıkış: güneydeki mahzen kapısı
    b.set(20, 37, '0'); g.doors.push_back({ 20, 37, "halves", "", "" });
    b.patrolGrid(5);
}

// 5. bölüm — Gulyabani'nin ini: üç mangalı yak, tabut odasına gir.
static void buildLair(Game& g) {
    LevelBuilder b{ g, { 1876u } };
    const int W = 33, H = 31;
    b.init(W, H, '1');
    // labirent: derinlemesine kazı, sonra döngüler açılır
    vector<int> st{ 1 * W + 1 }; b.set(1, 1, '0');
    while (!st.empty()) {
        int c = st.back(), x = c % W, y = c / W; int opt[4], n = 0; const int D[4][2] = { {2,0},{-2,0},{0,2},{0,-2} };
        for (int i = 0; i < 4; i++) { int nx = x + D[i][0], ny = y + D[i][1]; if (nx > 0 && ny > 0 && nx < W - 1 && ny < H - 1 && b.get(nx, ny) == '1') opt[n++] = i; }
        if (!n) { st.pop_back(); continue; }
        int i = opt[b.rng.next(n)]; b.set(x + D[i][0] / 2, y + D[i][1] / 2, '0'); b.set(x + D[i][0], y + D[i][1], '0'); st.push_back((y + D[i][1]) * W + x + D[i][0]);
    }
    for (int y = 2; y < H - 2; y++) for (int x = 2; x < W - 2; x++)
        if (b.get(x, y) == '1' && b.rng.next(100) < 17 && ((b.get(x - 1, y) == '0' && b.get(x + 1, y) == '0' && b.get(x, y - 1) == '1' && b.get(x, y + 1) == '1') || (b.get(x, y - 1) == '0' && b.get(x, y + 1) == '0' && b.get(x - 1, y) == '1' && b.get(x + 1, y) == '1'))) b.set(x, y, '0');
    // köşe odaları
    b.rect(1, 1, 5, 4, '0'); b.rect(27, 1, 31, 5, '0'); b.rect(1, 24, 6, 28, '0'); b.rect(27, 24, 31, 28, '0');
    // tabut odası: duvarla çevrili, tek kapılı
    b.rect(11, 11, 21, 19, '0'); b.rect(12, 12, 20, 18, '1'); b.rect(13, 13, 19, 17, '0');
    b.set(16, 12, '0'); g.doors.push_back({ 16, 12, "braziers", "", "" });
    b.prop(16, 15, PR_COFFIN, 0);
    b.prop(13, 13, PR_CANDLES); b.prop(19, 13, PR_CANDLES); b.prop(13, 17, PR_CANDLES); b.prop(19, 17, PR_CANDLES);
    b.prop(29, 2, PR_BRAZIER); b.prop(2, 26, PR_BRAZIER); b.prop(29, 26, PR_BRAZIER);
    // çıkış merdiveni
    b.set(15, H - 2, '0'); b.set(15, H - 3, '0'); b.set(15, H - 1, '0'); g.doors.push_back({ 15, H - 1, "exit5", "", "" });
    // eşyalar: koridora bakan duvar nişlerine
    auto niche = [&](int tx, int ty, bool isHide, int type) {
        for (int r = 0; r < 8; r++) for (int dy = -r; dy <= r; dy++) for (int dx = -r; dx <= r; dx++) {
            int x = tx + dx, y = ty + dy; if (x < 1 || y < 1 || x >= W - 1 || y >= H - 1 || b.get(x, y) != '1') continue;
            if (x >= 10 && x <= 22 && y >= 10 && y <= 20) continue;
            const int D[4][2] = { {0,-1},{0,1},{1,0},{-1,0} };
            int open = 0, face = -1; for (int f = 0; f < 4; f++) if (b.get(x + D[f][0], y + D[f][1]) == '0') { open++; face = f; }
            bool near = false; for (auto& o : g.search) near |= abs(o.x - x) + abs(o.y - y) < 4; for (auto& h : g.hides) near |= abs(h.x - x) + abs(h.y - y) < 4;
            if (open != 1 || near) continue;
            if (isHide) g.hides.push_back({ x, y, type, face }); else { SearchObj o; o.x = x; o.y = y; o.type = type; o.facing = face; g.search.push_back(o); }
            return;
        }
    };
    const int S[][2] = { {5,7},{16,4},{26,7},{4,15},{28,15},{8,22},{16,25},{24,22},{22,5} };
    for (int i = 0; i < 9; i++) niche(S[i][0], S[i][1], false, i % 2 ? FUR_CABINET : FUR_DRAWER);
    const int Hd[][2] = { {9,3},{23,10},{7,12},{25,19},{10,25},{22,27},{16,8},{3,20} };
    for (int i = 0; i < 8; i++) niche(Hd[i][0], Hd[i][1], true, i % 2 ? FUR_LOCKER : FUR_WARDROBE);
    b.note(3, 3); b.note(29, 27);
    b.scatter({}, 7);
    g.px = 1.5f; g.py = 1.5f; g.pa = PI / 4; g.ex = 15.5f; g.ey = 27.5f;
    b.patrolGrid(5);
}
