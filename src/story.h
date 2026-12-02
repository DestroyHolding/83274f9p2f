// Tercihler, sonlar, başarımlar ve oyuncu profili.
#pragma once
#include "core.h"

// Bir oyun boyunca yapılan tercihler; bölümler arasında taşınır ve kayda yazılır.
struct Run {
    bool ring = false, ringAsked = false;                     // mezardaki yüzük
    bool metMan = false, savedMan = false, leftMan = false;   // ormandaki yaralı
    bool gold = false;                                        // köydeki altınlar
    bool chip = false;                                        // Robalien boss'u bu oyunda öldürüldü
    int amulet = 0, notes = 0;                                // tılsım parçaları (bit), okunan notlar
    int amuletCount() const { return (amulet & 1) + (amulet >> 1 & 1) + (amulet >> 2 & 1); }
    void write(std::ostream& f) const { f << ring << " " << ringAsked << " " << metMan << " " << savedMan << " " << leftMan << " " << gold << " " << chip << " " << amulet << " " << notes << "\n"; }
    bool read(std::istream& f) { return (bool)(f >> ring >> ringAsked >> metMan >> savedMan >> leftMan >> gold >> chip >> amulet >> notes); }
};

static const int LAST_CHAPTER = 5;

enum Ending { END_ESCAPE, END_ALONE, END_TWO, END_GREED, END_BETRAYAL, END_ASH, END_GUARDIAN, END_SEAL, END_PEACE, END_STARS, END_COUNT };
static const char* END_ID[END_COUNT] = { "escape", "alone", "two", "greed", "betrayal", "ash", "guardian", "seal", "peace", "stars" };
static const int PEACE_NOTES = 10;

// Huzur sonu: tılsım tam, yaralı kurtarılmış, mezardan ve köyden hiçbir şey alınmamış, geçmiş okunmuş.
static bool peaceReady(const Run& r) { return r.amuletCount() == 3 && r.savedMan && !r.ring && !r.gold && r.notes >= PEACE_NOTES; }
// İnden kaçınca hangi son yaşanır?
static int escapeEnding(const Run& r) {
    if (r.gold) return r.savedMan ? END_BETRAYAL : END_GREED;
    if (r.savedMan) return END_TWO;
    return r.leftMan ? END_ALONE : END_ESCAPE;
}

enum Achievement {
    ACH_SEARCH, ACH_HIDE, ACH_CH1, ACH_CH2, ACH_GRAVE, ACH_CH3, ACH_LANTERNS, ACH_CH4, ACH_SAVEMAN, ACH_LEAVEMAN, ACH_GOLD,
    ACH_RING, ACH_AMULET, ACH_NOTES, ACH_BRAZIERS, ACH_END1, ACH_END5, ACH_ENDALL, ACH_NOHIDE, ACH_INSANE, ACH_COLD, ACH_ROBALIEN, ACH_COUNT
};

struct Profile {
    unsigned ach = 0, ends = 0; int chapters = 1; bool robalien = false;
    bool enabled = true;          // penceresiz testte dosyaya dokunulmaz
    vector<int> toasts;           // ekranda gösterilecek yeni başarımlar
    static string file() { return userDir() + "profile.txt"; }
    void load() { std::ifstream f(file()); string k; while (f >> k) { if (k == "ach") f >> ach; else if (k == "ends") f >> ends; else if (k == "chapters") f >> chapters; else if (k == "robalien") f >> robalien; else { string s; f >> s; } } chapters = chapters < 1 ? 1 : chapters > LAST_CHAPTER ? LAST_CHAPTER : chapters; }
    void save() const { if (!enabled) return; std::ofstream f(file()); f << "ach " << ach << "\nends " << ends << "\nchapters " << chapters << "\nrobalien " << robalien << "\n"; }
    bool has(int a) const { return ach >> a & 1; }
    void unlock(int a) { if (!enabled || has(a)) return; ach |= 1u << a; toasts.push_back(a); save(); }
    static int bits(unsigned v) { int n = 0; for (; v; v >>= 1) n += v & 1; return n; }
    void reach(int ch) { if (enabled && ch > chapters && ch <= LAST_CHAPTER) { chapters = ch; save(); } }
    void ending(int e) {
        if (!enabled) return;
        ends |= 1u << e; save(); unlock(ACH_END1);
        if (bits(ends) >= 5) unlock(ACH_END5);
        if (bits(ends) >= END_COUNT) unlock(ACH_ENDALL);
    }
} profile;
