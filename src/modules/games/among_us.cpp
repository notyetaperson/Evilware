#include "games.h"
#include "among_us_net.h"
#include "game_common.h"
#include "core/display.h"
#include <WiFi.h>

using namespace game;

namespace {

enum Phase : uint8_t { PH_LOBBY = 0, PH_PLAY, PH_MEETING, PH_VOTE, PH_END };

constexpr int ROOM_W = 14;
constexpr int ROOM_H = 8;
constexpr int TASKS_TO_WIN = 3;

const uint16_t CREW_COLORS[] = {TFT_RED, TFT_BLUE, TFT_GREEN, TFT_YELLOW};
const char *ROOM_NAME[] = {"Admin", "Nav", "Elect", "Medbay"};

AmongState gs = {};
AmongNetMode netMode = AMONG_NET_OFF;
bool isHost = false;
bool isImpostor = false;
int voteCursor = 0;
unsigned long killCooldown = 0;
unsigned long lastSync = 0;
unsigned long lastAi = 0;
int bodyRoom = -1;

void resetVotes() {
    for (int i = 0; i < AMONG_MAX_PLAYERS; i++) gs.votes[i] = 255;
}

AmongPlayer *me() {
    for (int i = 0; i < gs.playerCount; i++)
        if (gs.players[i].id == gs.myId) return &gs.players[i];
    return &gs.players[0];
}

bool aliveAt(int i) { return gs.players[i].flags & AMONG_FLAG_ALIVE; }

int livingCrew() {
    int n = 0;
    for (int i = 0; i < gs.playerCount; i++)
        if (aliveAt(i) && !(gs.players[i].flags & AMONG_FLAG_IMPOSTOR)) n++;
    return n;
}

int livingImpostors() {
    int n = 0;
    for (int i = 0; i < gs.playerCount; i++)
        if (aliveAt(i) && (gs.players[i].flags & AMONG_FLAG_IMPOSTOR)) n++;
    return n;
}

void addPlayer(uint8_t id, const char *name, uint8_t color) {
    if (gs.playerCount >= AMONG_MAX_PLAYERS) return;
    AmongPlayer &p = gs.players[gs.playerCount++];
    p.id = id;
    p.room = 0;
    p.x = 4 + gs.playerCount;
    p.y = 4;
    p.color = color;
    p.tasksDone = 0;
    p.flags = AMONG_FLAG_ALIVE;
    strncpy(p.name, name, 7);
    p.name[7] = 0;
}

void setupSolo() {
    gs = {};
    gs.phase = PH_PLAY;
    gs.taskGoal = TASKS_TO_WIN;
    gs.myId = 0;
    addPlayer(0, "You", 0);
    addPlayer(1, "Bot1", 1);
    addPlayer(2, "Bot2", 2);
    gs.players[0].flags |= AMONG_FLAG_HOST;
    gs.impostorId = random(3);
    isImpostor = (gs.impostorId == 0);
    gs.players[gs.impostorId].flags |= AMONG_FLAG_IMPOSTOR;
    isHost = true;
}

void setupHostLobby() {
    gs = {};
    gs.phase = PH_LOBBY;
    gs.myId = 0;
    gs.taskGoal = TASKS_TO_WIN;
    addPlayer(0, "Host", 0);
    gs.players[0].flags |= AMONG_FLAG_HOST | AMONG_FLAG_READY;
}

bool sameRoom(const AmongPlayer &a, const AmongPlayer &b) { return a.room == b.room; }

bool nearPlayer(const AmongPlayer &a, const AmongPlayer &b) {
    return sameRoom(a, b) && abs(a.x - b.x) + abs(a.y - b.y) <= 3;
}

void startGameFromLobby() {
    if (gs.playerCount < 2) return;
    gs.phase = PH_PLAY;
    gs.impostorId = random(gs.playerCount);
    for (int i = 0; i < gs.playerCount; i++) {
        gs.players[i].flags &= ~AMONG_FLAG_IMPOSTOR;
        if (i == gs.impostorId) gs.players[i].flags |= AMONG_FLAG_IMPOSTOR;
    }
    isImpostor = (gs.impostorId == gs.myId);
    bodyRoom = -1;
    AmongPacket pkt = {};
    pkt.type = AMONG_PKT_START;
    amongNetSend(pkt);
}

void beginMeeting(int room) {
    gs.phase = PH_MEETING;
    gs.meetingRoom = room;
    resetVotes();
    delay(800);
    gs.phase = PH_VOTE;
    voteCursor = 0;
}

void checkWin() {
    if (livingImpostors() > 0 && livingImpostors() >= livingCrew()) {
        gs.phase = PH_END;
        return;
    }
    if (livingImpostors() == 0) {
        gs.phase = PH_END;
        return;
    }
    int tasks = 0;
    for (int i = 0; i < gs.playerCount; i++)
        if (aliveAt(i) && !(gs.players[i].flags & AMONG_FLAG_IMPOSTOR)) tasks += gs.players[i].tasksDone;
    if (tasks >= livingCrew() * gs.taskGoal) gs.phase = PH_END;
}

void tryKill(AmongPlayer &imp) {
    if (millis() < killCooldown) return;
    for (int i = 0; i < gs.playerCount; i++) {
        AmongPlayer &v = gs.players[i];
        if (v.id == imp.id || !aliveAt(i) || (v.flags & AMONG_FLAG_IMPOSTOR)) continue;
        if (nearPlayer(imp, v)) {
            v.flags &= ~AMONG_FLAG_ALIVE;
            bodyRoom = v.room;
            killCooldown = millis() + 5000;
            return;
        }
    }
}

void tryTask(AmongPlayer &p) {
    if (p.flags & AMONG_FLAG_IMPOSTOR) return;
    if (p.tasksDone < gs.taskGoal) p.tasksDone++;
}

void movePlayer(AmongPlayer &p, int dx, int dy) {
    int nx = p.x + dx;
    int ny = p.y + dy;
    if (nx < 0) {
        if (p.room == 1) {
            p.room = 0;
            nx = ROOM_W - 1;
        } else if (p.room == 3) {
            p.room = 2;
            nx = ROOM_W - 1;
        } else nx = 0;
    }
    if (nx >= ROOM_W) {
        if (p.room == 0) {
            p.room = 1;
            nx = 0;
        } else if (p.room == 2) {
            p.room = 3;
            nx = 0;
        } else nx = ROOM_W - 1;
    }
    if (ny < 0) {
        if (p.room == 2) {
            p.room = 0;
            ny = ROOM_H - 1;
        } else if (p.room == 3) {
            p.room = 1;
            ny = ROOM_H - 1;
        } else ny = 0;
    }
    if (ny >= ROOM_H) {
        if (p.room == 0) {
            p.room = 2;
            ny = 0;
        } else if (p.room == 1) {
            p.room = 3;
            ny = 0;
        } else ny = ROOM_H - 1;
    }
    p.x = nx;
    p.y = ny;
}

void runAi() {
    if (millis() - lastAi < 600) return;
    lastAi = millis();
    for (int i = 1; i < gs.playerCount; i++) {
        AmongPlayer &b = gs.players[i];
        if (!aliveAt(i)) continue;
        if (b.flags & AMONG_FLAG_IMPOSTOR) {
            AmongPlayer &h = *me();
            if (sameRoom(b, h) && nearPlayer(b, h) && random(100) < 25) {
                h.flags &= ~AMONG_FLAG_ALIVE;
                bodyRoom = h.room;
                beginMeeting(h.room);
            } else movePlayer(b, random(3) - 1, random(3) - 1);
        } else if (b.tasksDone < gs.taskGoal) {
            movePlayer(b, random(3) - 1, random(3) - 1);
            if (random(100) < 30) b.tasksDone++;
        }
    }
}

void sendAction(uint8_t act, uint8_t arg = 0) {
    AmongPacket pkt = {};
    pkt.type = AMONG_PKT_ACTION;
    pkt.senderId = gs.myId;
    pkt.payload[0] = act;
    pkt.payload[1] = arg;
    amongNetSend(pkt);
}

void sendVote(uint8_t target) {
    AmongPacket pkt = {};
    pkt.type = AMONG_PKT_VOTE;
    pkt.senderId = gs.myId;
    pkt.payload[0] = target;
    amongNetSend(pkt);
}

void applyMoveAction(AmongPlayer &p, uint8_t packed) {
    int dx = ((packed >> 2) & 3) - 1;
    int dy = (packed & 3) - 1;
    movePlayer(p, dx, dy);
}

void handlePacket(const AmongPacket &pkt) {
    if (!isHost && pkt.type == AMONG_PKT_STATE) {
        AmongState remote;
        memcpy(&remote, pkt.payload, min(sizeof(remote), sizeof(pkt.payload)));
        uint8_t my = gs.myId;
        gs = remote;
        gs.myId = my;
        for (int i = 0; i < gs.playerCount; i++)
            if (gs.players[i].id == my) isImpostor = gs.players[i].flags & AMONG_FLAG_IMPOSTOR;
        return;
    }

    if (!isHost) {
        if (pkt.type == AMONG_PKT_JOIN_ACK) {
            gs.myId = pkt.payload[0];
            gs.phase = PH_LOBBY;
        }
        if (pkt.type == AMONG_PKT_START) {
            gs.phase = PH_PLAY;
            for (int i = 0; i < gs.playerCount; i++)
                if (gs.players[i].id == gs.myId) isImpostor = gs.players[i].flags & AMONG_FLAG_IMPOSTOR;
        }
        return;
    }

    switch (pkt.type) {
    case AMONG_PKT_JOIN:
        if (gs.phase != PH_LOBBY || gs.playerCount >= AMONG_MAX_PLAYERS) break;
        {
            uint8_t nid = gs.playerCount;
            addPlayer(nid, (const char *)pkt.payload, nid);
            AmongPacket ack = {};
            ack.type = AMONG_PKT_JOIN_ACK;
            ack.senderId = nid;
            ack.payload[0] = nid;
            amongNetSend(ack);
        }
        break;
    case AMONG_PKT_ACTION: {
        AmongPlayer *p = nullptr;
        for (int i = 0; i < gs.playerCount; i++)
            if (gs.players[i].id == pkt.senderId) p = &gs.players[i];
        if (!p || !aliveAt(p - gs.players)) break;
        switch (pkt.payload[0]) {
        case AMONG_ACT_MOVE:
            applyMoveAction(*p, pkt.payload[1]);
            break;
        case AMONG_ACT_TASK:
            tryTask(*p);
            break;
        case AMONG_ACT_KILL:
            if (p->flags & AMONG_FLAG_IMPOSTOR) tryKill(*p);
            break;
        case AMONG_ACT_REPORT:
            if (bodyRoom >= 0 && p->room == bodyRoom) beginMeeting(bodyRoom);
            break;
        case AMONG_ACT_EMERGENCY:
            if (p->room == 0) beginMeeting(0);
            break;
        default:
            break;
        }
        break;
    }
    case AMONG_PKT_VOTE:
        if (gs.phase == PH_VOTE)
            for (int i = 0; i < gs.playerCount; i++)
                if (gs.players[i].id == pkt.senderId) gs.votes[i] = pkt.payload[0];
        break;
    default:
        break;
    }
}

void tallyVotes() {
    uint8_t counts[AMONG_MAX_PLAYERS] = {};
    for (int i = 0; i < gs.playerCount; i++) {
        uint8_t v = gs.votes[i];
        if (v < gs.playerCount) counts[v]++;
    }
    uint8_t best = 255;
    uint8_t bestN = 0;
    for (int i = 0; i < gs.playerCount; i++)
        if (counts[i] > bestN) {
            bestN = counts[i];
            best = i;
        }
    if (bestN > gs.playerCount / 2 && best < gs.playerCount) gs.players[best].flags &= ~AMONG_FLAG_ALIVE;
    bodyRoom = -1;
    gs.phase = PH_PLAY;
    checkWin();
}

void syncNet() {
    amongNetTick();
    AmongPacket pkt;
    while (amongNetRecv(pkt)) handlePacket(pkt);

    if (netMode != AMONG_NET_OFF && isHost && millis() - lastSync > 150) {
        amongNetBroadcastState(gs);
        lastSync = millis();
    }
}

void drawPlayer(int px, int py, uint8_t color, bool impostorView) {
    uint16_t c = CREW_COLORS[color % 4];
    tft.fillRoundRect(px, py, 8, 10, 3, c);
    tft.fillRect(px + 2, py - 3, 4, 4, c);
    if (impostorView) tft.drawPixel(px + 6, py + 2, TFT_RED);
}

void render() {
    tft.fillRect(0, topBar() + 14, playW(), playH() - 14, TFT_DARKGREY);
    AmongPlayer *self = me();

    int ox = 4;
    int oy = topBar() + 20;
    int rw = playW() / 2 - 6;
    int rh = (playH() - 30) / 2;

    for (int r = 0; r < 4; r++) {
        int rx = ox + (r % 2) * (rw + 4);
        int ry = oy + (r / 2) * (rh + 4);
        tft.drawRect(rx, ry, rw, rh, TFT_WHITE);
        tft.setTextColor(TFT_WHITE, TFT_DARKGREY);
        tft.setCursor(rx + 2, ry + 2);
        tft.print(ROOM_NAME[r]);
        if (bodyRoom == r) tft.fillCircle(rx + rw - 8, ry + 8, 4, TFT_RED);
    }

    if (gs.phase == PH_PLAY || gs.phase == PH_MEETING || gs.phase == PH_VOTE) {
        for (int i = 0; i < gs.playerCount; i++) {
            AmongPlayer &p = gs.players[i];
            if (!aliveAt(i) && gs.phase == PH_PLAY) continue;
            int rx = ox + (p.room % 2) * (rw + 4);
            int ry = oy + (p.room / 2) * (rh + 4);
            int px = rx + 4 + p.x * (rw - 10) / ROOM_W;
            int py = ry + 12 + p.y * (rh - 16) / ROOM_H;
            bool showImp = (p.id == gs.myId && isImpostor);
            drawPlayer(px, py, p.color, showImp);
            if (p.id == gs.myId) tft.drawRect(px - 1, py - 1, 10, 12, TFT_WHITE);
        }
    }

    tft.fillRect(0, topBar(), playW(), 14, bruceConfig.bgColor);
    tft.setTextColor(bruceConfig.priColor, bruceConfig.bgColor);
    tft.setTextSize(FP);
    tft.setCursor(2, topBar() + 2);
    const char *phase = "Lobby";
    if (gs.phase == PH_PLAY) phase = isImpostor ? "IMPOSTOR" : "CREW";
    else if (gs.phase == PH_VOTE) phase = "VOTE";
    else if (gs.phase == PH_END) phase = "END";
    tft.printf("Among %s", phase);

    if (gs.phase == PH_LOBBY) {
        tft.setCursor(2, topBar() + 14);
        tft.printf("P%d/%d", gs.playerCount, AMONG_MAX_PLAYERS);
    } else if (self) {
        tft.setCursor(playW() - 50, topBar() + 2);
        tft.printf("T%d/%d", self->tasksDone, gs.taskGoal);
    }

#if defined(GAME_ENCODER_INPUT)
    tft.fillRect(0, tftHeight - 10, playW(), 10, bruceConfig.bgColor);
    tft.setCursor(2, tftHeight - 9);
    if (gs.phase == PH_LOBBY)
        tft.print("Sel:ready Host+Sel:start");
    else if (gs.phase == PH_VOTE)
        tft.print("Enc:pick Sel:vote");
    else if (isImpostor)
        tft.print("Enc:move Sel:kill");
    else
        tft.print("Enc:move Sel:task");
#endif
}

bool pickMode() {
    int choice = 0;
    options = {
        {"Solo vs AI",  [&]() { choice = 0; } },
        {"Host WiFi",   [&]() { choice = 1; } },
        {"Join WiFi",   [&]() { choice = 2; } },
        {"Host NRF24",  [&]() { choice = 3; } },
        {"Join NRF24",  [&]() { choice = 4; } },
    };
    loopOptions(options, MENU_TYPE_SUBMENU, "Among Us");
    if (returnToMenu) return false;

    switch (choice) {
    case 0:
        netMode = AMONG_NET_OFF;
        setupSolo();
        return true;
    case 1:
        netMode = AMONG_NET_WIFI_HOST;
        if (!amongNetBegin(netMode, isHost)) {
            displayError("WiFi fail", true);
            return false;
        }
        setupHostLobby();
        return true;
    case 2:
        netMode = AMONG_NET_WIFI_CLIENT;
        if (!amongNetBegin(netMode, isHost)) {
            displayError("Join fail", true);
            return false;
        }
        gs = {};
        gs.phase = PH_LOBBY;
        gs.myId = 255;
        {
            AmongPacket join = {};
            join.type = AMONG_PKT_JOIN;
            strncpy((char *)join.payload, "Crew", 8);
            amongNetSend(join);
        }
        return true;
    case 3:
        netMode = AMONG_NET_NRF_HOST;
        if (!amongNetBegin(netMode, isHost)) {
            displayError("NRF fail", true);
            return false;
        }
        setupHostLobby();
        return true;
    case 4:
        netMode = AMONG_NET_NRF_CLIENT;
        if (!amongNetBegin(netMode, isHost)) {
            displayError("NRF fail", true);
            return false;
        }
        gs = {};
        gs.phase = PH_LOBBY;
        gs.myId = 255;
        {
            AmongPacket join = {};
            join.type = AMONG_PKT_JOIN;
            strncpy((char *)join.payload, "Crew", 8);
            amongNetSend(join);
        }
        return true;
    default:
        return false;
    }
}

void handleInput() {
    syncNet();

    if (gs.phase == PH_LOBBY) {
        if (pressedAction()) {
            for (int i = 0; i < gs.playerCount; i++)
                if (gs.players[i].id == gs.myId) gs.players[i].flags |= AMONG_FLAG_READY;
            waitRelease();
        }
        if (isHost && pressedUp()) {
            startGameFromLobby();
            waitRelease();
        }
        return;
    }

    if (gs.phase == PH_END) return;

    AmongPlayer *self = me();
    if (!self || !aliveAt(self - gs.players)) return;

    if (gs.phase == PH_VOTE) {
        if (pressedLeft()) voteCursor = max(0, voteCursor - 1);
        if (pressedRight()) voteCursor = min((int)gs.playerCount - 1, voteCursor + 1);
        if (pressedAction()) {
            sendVote(voteCursor);
            if (isHost) {
                gs.votes[self - gs.players] = voteCursor;
                delay(2000);
                tallyVotes();
            }
            waitRelease();
        }
        return;
    }

    int dx = 0, dy = 0;
    if (pressedLeft()) dx = -1;
    if (pressedRight()) dx = 1;
    if (pressedUp()) dy = -1;
    if (pressedDown()) dy = 1;

    if (dx || dy) {
        uint8_t packed = (uint8_t)(((dx + 1) << 2) | (dy + 1));
        if (isHost || netMode == AMONG_NET_OFF) movePlayer(*self, dx, dy);
        else sendAction(AMONG_ACT_MOVE, packed);
    }

    if (pressedAction()) {
        if (isImpostor) {
            if (isHost || netMode == AMONG_NET_OFF) tryKill(*self);
            else sendAction(AMONG_ACT_KILL);
        } else if (bodyRoom >= 0 && self->room == bodyRoom) {
            if (isHost || netMode == AMONG_NET_OFF) beginMeeting(bodyRoom);
            else sendAction(AMONG_ACT_REPORT);
        } else {
            if (isHost || netMode == AMONG_NET_OFF) tryTask(*self);
            else sendAction(AMONG_ACT_TASK);
        }
        waitRelease();
    }

    if (pressedUp() && self->room == 0 && gs.phase == PH_PLAY) {
        if (isHost || netMode == AMONG_NET_OFF) beginMeeting(0);
        else sendAction(AMONG_ACT_EMERGENCY);
    }
}

} // namespace

void game_among_us() {
    if (!pickMode()) return;

    tft.fillScreen(bruceConfig.bgColor);
    isImpostor = false;
    killCooldown = 0;
    bodyRoom = -1;
    resetVotes();

#if !defined(LITE_VERSION)
    if (netMode == AMONG_NET_WIFI_HOST) {
        displayInfo(String("AP AmongUs\n") + WiFi.softAPIP().toString(), true);
    }
#endif

    while (true) {
        if (exitRequested()) break;

        handleInput();
        if (isHost && netMode == AMONG_NET_OFF) runAi();
        if (isHost && gs.phase == PH_PLAY) checkWin();

        if (gs.phase == PH_END) {
            render();
            bool impWin = livingImpostors() > 0;
            if (isImpostor == impWin) displaySuccess(impWin ? "Impostor win!" : "Crew win!", true);
            else displayError(impWin ? "Impostor win" : "Crew win!", true);
            break;
        }

        render();
        delay(16);
    }

    amongNetEnd();
}
