#include "game_scores.h"
#include "modules/achievements/achievements_list.h"
#include <LittleFS.h>

namespace gameScores {

static const char *SCORES_PATH = "/Evilware/Games/scores.txt";

static String favorites[MAX_FAVORITES];
static int favCount = 0;

struct ScoreEntry {
    String id;
    int score;
};

static ScoreEntry scores[MAX_SCORES];
static int scoreCount = 0;
static bool loaded = false;

static int findScoreIdx(const char *id) {
    for (int i = 0; i < scoreCount; i++)
        if (scores[i].id == id) return i;
    return -1;
}

static int findFavIdx(const char *id) {
    for (int i = 0; i < favCount; i++)
        if (favorites[i] == id) return i;
    return -1;
}

void load() {
    if (loaded) return;
    loaded = true;
    favCount = 0;
    scoreCount = 0;

    if (!LittleFS.exists("/Evilware/Games")) LittleFS.mkdir("/Evilware/Games");
    if (!LittleFS.exists(SCORES_PATH)) return;

    File f = LittleFS.open(SCORES_PATH, "r");
    if (!f) return;

    while (f.available()) {
        String line = f.readStringUntil('\n');
        line.trim();
        if (line.length() == 0) continue;

        if (line.startsWith("F:")) {
            String rest = line.substring(2);
            int start = 0;
            while (start < (int)rest.length() && favCount < MAX_FAVORITES) {
                int sep = rest.indexOf('|', start);
                if (sep < 0) sep = rest.length();
                String id = rest.substring(start, sep);
                id.trim();
                if (id.length() > 0) favorites[favCount++] = id;
                start = sep + 1;
            }
        } else if (line.startsWith("S:") && scoreCount < MAX_SCORES) {
            int eq = line.indexOf('=');
            if (eq > 2) {
                scores[scoreCount].id = line.substring(2, eq);
                scores[scoreCount].score = line.substring(eq + 1).toInt();
                scoreCount++;
            }
        }
    }
    f.close();
}

void save() {
    if (!LittleFS.exists("/Evilware/Games")) LittleFS.mkdir("/Evilware/Games");

    File f = LittleFS.open(SCORES_PATH, "w");
    if (!f) return;

    f.print("F:");
    for (int i = 0; i < favCount; i++) {
        if (i > 0) f.print("|");
        f.print(favorites[i]);
    }
    f.println();

    for (int i = 0; i < scoreCount; i++) {
        f.print("S:");
        f.print(scores[i].id);
        f.print("=");
        f.println(scores[i].score);
    }
    f.close();
}

bool isFavorite(const char *id) {
    load();
    return findFavIdx(id) >= 0;
}

void toggleFavorite(const char *id) {
    load();
    int idx = findFavIdx(id);
    if (idx >= 0) {
        for (int i = idx; i < favCount - 1; i++) favorites[i] = favorites[i + 1];
        favCount--;
    } else if (favCount < MAX_FAVORITES) {
        favorites[favCount++] = String(id);
    }
    save();
}

int favoriteCount() {
    load();
    return favCount;
}

int getBest(const char *id) {
    load();
    int idx = findScoreIdx(id);
    return idx >= 0 ? scores[idx].score : 0;
}

void reportBest(const char *id, int score) {
    if (score <= 0) return;
    load();
    int idx = findScoreIdx(id);
    if (idx >= 0) {
        if (score > scores[idx].score) {
            scores[idx].score = score;
            save();
            achievementOnGameHighScore();
        }
    } else if (scoreCount < MAX_SCORES) {
        scores[scoreCount].id = String(id);
        scores[scoreCount].score = score;
        scoreCount++;
        save();
    }
}

String menuLabel(const char *id, const char *label) {
    load();
    String out;
    if (isFavorite(id)) out = "* ";
    out += label;
    int best = getBest(id);
    if (best > 0) {
        out += " [";
        out += best;
        out += "]";
    }
    return out;
}

} // namespace gameScores
