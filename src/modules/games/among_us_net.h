#pragma once

#include <Arduino.h>
#include <WiFiUdp.h>

enum AmongNetMode : uint8_t {
    AMONG_NET_OFF = 0,
    AMONG_NET_WIFI_HOST,
    AMONG_NET_WIFI_CLIENT,
    AMONG_NET_NRF_HOST,
    AMONG_NET_NRF_CLIENT,
};

enum AmongPktType : uint8_t {
    AMONG_PKT_JOIN = 1,
    AMONG_PKT_JOIN_ACK,
    AMONG_PKT_START,
    AMONG_PKT_STATE,
    AMONG_PKT_ACTION,
    AMONG_PKT_VOTE,
};

enum AmongAction : uint8_t {
    AMONG_ACT_MOVE = 1,
    AMONG_ACT_TASK,
    AMONG_ACT_KILL,
    AMONG_ACT_REPORT,
    AMONG_ACT_EMERGENCY,
};

constexpr uint16_t AMONG_UDP_PORT = 24567;
constexpr uint8_t AMONG_MAX_PLAYERS = 4;
constexpr uint8_t AMONG_MAGIC = 0xA9;

struct AmongPlayer {
    uint8_t id;
    int8_t room;
    int8_t x;
    int8_t y;
    uint8_t color;
    uint8_t tasksDone;
    uint8_t flags;
    char name[8];
};

#define AMONG_FLAG_ALIVE 0x01
#define AMONG_FLAG_READY 0x02
#define AMONG_FLAG_IMPOSTOR 0x04
#define AMONG_FLAG_HOST 0x08

struct AmongState {
    uint8_t phase;
    uint8_t playerCount;
    uint8_t myId;
    uint8_t taskGoal;
    uint8_t impostorId;
    uint8_t meetingRoom;
    uint8_t votes[AMONG_MAX_PLAYERS];
    AmongPlayer players[AMONG_MAX_PLAYERS];
};

struct AmongPacket {
    uint8_t magic;
    uint8_t type;
    uint8_t senderId;
    uint8_t seq;
    uint8_t payload[28];
};

bool amongNetBegin(AmongNetMode mode, bool &isHost);
void amongNetEnd();
bool amongNetSend(const AmongPacket &pkt);
bool amongNetRecv(AmongPacket &pkt);
bool amongNetBroadcastState(const AmongState &state);
AmongNetMode amongNetGetMode();
bool amongNetIsHost();
void amongNetTick();
