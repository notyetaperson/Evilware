#include "among_us_net.h"

#if !defined(LITE_VERSION)

#include "core/wifi/wifi_common.h"
#include "modules/NRF24/nrf_common.h"
#include <RF24.h>
#include <WiFi.h>

namespace {

AmongNetMode netMode = AMONG_NET_OFF;
bool host = false;
WiFiUDP udp;
uint8_t pktSeq = 0;
unsigned long lastNrfSwitch = 0;
bool nrfListening = false;

const uint8_t NRF_ADDR[5] = {0x41, 0x4D, 0x4F, 0x47, 0x00};
constexpr uint8_t NRF_CHANNEL = 90;

bool wifiHostStart() {
    ensureWifiPlatform();
    WiFi.mode(WIFI_AP);
    if (!WiFi.softAP("AmongUs", "crewmate8", 6, 0, 4, false)) return false;
    return udp.begin(AMONG_UDP_PORT);
}

bool wifiClientStart() {
    ensureWifiPlatform();
    WiFi.mode(WIFI_STA);
    WiFi.begin("AmongUs", "crewmate8");
    unsigned long start = millis();
    while (WiFi.status() != WL_CONNECTED && millis() - start < 12000) delay(100);
    if (WiFi.status() != WL_CONNECTED) return false;
    return udp.begin(AMONG_UDP_PORT);
}

bool nrfRadioStart() {
    if (!nrf_start(NRF_MODE_SPI)) return false;
    NRFradio.setChannel(NRF_CHANNEL);
    NRFradio.setPayloadSize(32);
    NRFradio.setDataRate(RF24_250KBPS);
    NRFradio.setAutoAck(true);
    NRFradio.setRetries(3, 5);
    NRFradio.openWritingPipe(NRF_ADDR);
    NRFradio.openReadingPipe(1, NRF_ADDR);
    NRFradio.startListening();
    nrfListening = true;
    lastNrfSwitch = millis();
    return true;
}

void nrfEnsureTx() {
    if (nrfListening) {
        NRFradio.stopListening();
        nrfListening = false;
    }
}

void nrfEnsureRx() {
    if (!nrfListening) {
        NRFradio.startListening();
        nrfListening = true;
        lastNrfSwitch = millis();
    }
}

} // namespace

bool amongNetBegin(AmongNetMode mode, bool &isHost) {
    amongNetEnd();
    netMode = mode;
    host = isHost = false;

    switch (mode) {
    case AMONG_NET_WIFI_HOST:
        if (!wifiHostStart()) return false;
        host = isHost = true;
        return true;
    case AMONG_NET_WIFI_CLIENT:
        if (!wifiClientStart()) return false;
        isHost = false;
        return true;
    case AMONG_NET_NRF_HOST:
        if (!nrfRadioStart()) return false;
        host = isHost = true;
        return true;
    case AMONG_NET_NRF_CLIENT:
        if (!nrfRadioStart()) return false;
        isHost = false;
        return true;
    default:
        isHost = false;
        return true;
    }
}

void amongNetEnd() {
    if (netMode == AMONG_NET_WIFI_HOST || netMode == AMONG_NET_WIFI_CLIENT) {
        udp.stop();
        WiFi.softAPdisconnect(true);
        WiFi.disconnect(true);
        WiFi.mode(WIFI_OFF);
    }
    if (netMode == AMONG_NET_NRF_HOST || netMode == AMONG_NET_NRF_CLIENT) {
        if (NRFradio.isChipConnected()) {
            NRFradio.stopListening();
            NRFradio.powerDown();
        }
    }
    netMode = AMONG_NET_OFF;
    host = false;
}

bool amongNetSendRaw(const uint8_t *data, size_t len) {
    if (len > 32) len = 32;

    if (netMode == AMONG_NET_WIFI_HOST || netMode == AMONG_NET_WIFI_CLIENT) {
        IPAddress broadcast(255, 255, 255, 255);
        if (!udp.beginPacket(broadcast, AMONG_UDP_PORT)) return false;
        udp.write(data, len);
        return udp.endPacket() > 0;
    }

    if (netMode == AMONG_NET_NRF_HOST || netMode == AMONG_NET_NRF_CLIENT) {
        nrfEnsureTx();
        bool ok = NRFradio.write(data, len);
        if (host) nrfEnsureRx();
        else delay(2);
        return ok;
    }
    return false;
}

bool amongNetSend(const AmongPacket &pkt) {
    AmongPacket out = pkt;
    out.magic = AMONG_MAGIC;
    out.seq = pktSeq++;
    return amongNetSendRaw((const uint8_t *)&out, sizeof(out));
}

bool amongNetRecv(AmongPacket &pkt) {
    if (netMode == AMONG_NET_WIFI_HOST || netMode == AMONG_NET_WIFI_CLIENT) {
        int size = udp.parsePacket();
        if (size < (int)sizeof(AmongPacket)) return false;
        uint8_t buf[sizeof(AmongPacket)];
        int n = udp.read(buf, sizeof(buf));
        if (n < (int)sizeof(AmongPacket)) return false;
        memcpy(&pkt, buf, sizeof(AmongPacket));
        return pkt.magic == AMONG_MAGIC;
    }

    if (netMode == AMONG_NET_NRF_HOST || netMode == AMONG_NET_NRF_CLIENT) {
        nrfEnsureRx();
        if (!NRFradio.available()) return false;
        uint8_t buf[32];
        NRFradio.read(buf, sizeof(buf));
        memcpy(&pkt, buf, sizeof(AmongPacket));
        if (host) lastNrfSwitch = millis();
        return pkt.magic == AMONG_MAGIC;
    }
    return false;
}

bool amongNetBroadcastState(const AmongState &state) {
    AmongPacket pkt = {};
    pkt.type = AMONG_PKT_STATE;
    pkt.senderId = state.myId;
    memcpy(pkt.payload, &state, min(sizeof(state), sizeof(pkt.payload)));
    return amongNetSend(pkt);
}

AmongNetMode amongNetGetMode() { return netMode; }
bool amongNetIsHost() { return host; }

void amongNetTick() {
    if ((netMode == AMONG_NET_NRF_HOST) && host && millis() - lastNrfSwitch > 80) nrfEnsureRx();
}

#else

bool amongNetBegin(AmongNetMode, bool &isHost) {
    isHost = false;
    return false;
}
void amongNetEnd() {}
bool amongNetSend(const AmongPacket &) { return false; }
bool amongNetRecv(AmongPacket &) { return false; }
bool amongNetBroadcastState(const AmongState &) { return false; }
AmongNetMode amongNetGetMode() { return AMONG_NET_OFF; }
bool amongNetIsHost() { return false; }
void amongNetTick() {}

#endif
