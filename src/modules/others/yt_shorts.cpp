#include "yt_shorts.h"

#if !defined(LITE_VERSION) && defined(HAS_SCREEN)

#include "core/display.h"
#include "core/mykeyboard.h"
#include "core/net_utils.h"
#include "core/utils.h"
#include "core/wifi/wifi_common.h"
#include "modules/ble/marauder_ble.h"
#include <HTTPClient.h>
#include <JPEGDecoder.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <esp_heap_caps.h>
#include <esp_task_wdt.h>
#include <globals.h>
#if defined(HAS_NS4168_SPKR)
#include "modules/others/audio.h"
#endif
#include <algorithm>
#include <climits>

namespace {

constexpr int kMaxShorts = 24;
constexpr uint32_t kAutoAdvanceMs = 15000;
constexpr int kThumbMaxBytes = 120000;
constexpr int kJsonMaxBytes = 350000;
constexpr int kStoryboardMaxBytes = 800000;
constexpr int kContentTop = 30;
constexpr int kContentBottomPad = 56;
constexpr int kTargetFps = 15;
constexpr uint32_t kFramePeriodMs = 1000 / kTargetFps;
constexpr int kMaxCachedFrames = 48;
constexpr size_t kFrameCacheReserveBytes = 512 * 1024;
constexpr int kStartupPreloadMaxFrames = 6;
constexpr uint32_t kStartupPreloadMaxMs = 1500;

struct YtShortEntry {
    String id;
    String title;
};

struct YtStoryboardLevel {
    String templateUrl;
    int level = 0;
    int count = 0;
    int intervalMs = 1000;
    int rows = 1;
    int cols = 1;
    int tileW = 160;
    int tileH = 90;
    int sheetW = 160;
    int sheetH = 90;
};

struct YtVideoInfo {
    String id;
    String title;
    int lengthSec = 0;
    int audioDurationMs = 0;
    String audioUrl;
    YtStoryboardLevel storyboard;
    bool hasStoryboard = false;
    bool hasAudio = false;
};

static const char *kInvidiousHosts[] = {
    "https://yewtu.be",
    "https://invidious.fdn.fr",
    "https://inv.nadeko.net",
    nullptr,
};

static const char *kApiPaths[] = {
    "/api/v1/trending?type=Shorts",
    "/api/v1/trending?type=shorts",
    "/api/v1/search?q=shorts&type=video&duration=short&sort_by=view_count",
    nullptr,
};

struct SheetCache {
    int sheetIndex = -1;
    uint8_t *data = nullptr;
    size_t len = 0;
};

struct FrameCache {
    uint16_t *pixels = nullptr;
    int w = 0;
    int h = 0;
};

static SheetCache g_sheet;
static FrameCache g_frames[kMaxCachedFrames];
static int g_frameCount = 0;
static int g_destX = 0;
static int g_destY = 0;
static int g_destW = 0;
static int g_destH = 0;
static uint32_t g_renderedFrames = 0;
static uint32_t g_fpsWindowStart = 0;
static int g_measuredFps = 0;
static String g_invidiousHost;
static YtShortEntry g_shortEntries[kMaxShorts];

static void freeSheetCache() {
    if (g_sheet.data) {
        heap_caps_free(g_sheet.data);
        g_sheet.data = nullptr;
    }
    g_sheet.sheetIndex = -1;
    g_sheet.len = 0;
}

static void freeFrameCache() {
    for (int i = 0; i < g_frameCount; i++) {
        if (g_frames[i].pixels) {
            heap_caps_free(g_frames[i].pixels);
            g_frames[i].pixels = nullptr;
        }
    }
    g_frameCount = 0;
}

static void freeAllVideoCache() {
    freeSheetCache();
    freeFrameCache();
}

static bool httpBegin(HTTPClient &http, const String &url, WiFiClient &plain, WiFiClientSecure &secure) {
    if (url.startsWith("https://")) {
        secure.setInsecure();
        return http.begin(secure, url);
    }
    return http.begin(plain, url);
}

static bool httpGetBody(const String &url, String &out, int maxBytes = kJsonMaxBytes) {
    HTTPClient http;
    WiFiClient plain;
    WiFiClientSecure secure;
    http.setTimeout(25000);
    http.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS);

    if (!httpBegin(http, url, plain, secure)) return false;

    const int code = http.GET();
    if (code != HTTP_CODE_OK) {
        http.end();
        return false;
    }

    const int contentLen = http.getSize();
    if (contentLen > maxBytes) {
        http.end();
        return false;
    }

    out = http.getString();
    http.end();
    if (out.length() > (unsigned)maxBytes) {
        out = "";
        return false;
    }
    return out.length() > 0;
}

static bool httpGetBytes(const String &url, uint8_t **outData, size_t *outLen, int maxBytes) {
    *outData = nullptr;
    *outLen = 0;

    HTTPClient http;
    WiFiClient plain;
    WiFiClientSecure secure;
    http.setTimeout(25000);
    http.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS);

    if (!httpBegin(http, url, plain, secure)) return false;

    const int code = http.GET();
    if (code != HTTP_CODE_OK) {
        http.end();
        return false;
    }

    const int contentLen = http.getSize();
    if (contentLen <= 0 || contentLen > maxBytes) {
        http.end();
        return false;
    }

    uint8_t *buf = (uint8_t *)heap_caps_malloc((size_t)contentLen, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
    if (!buf) buf = (uint8_t *)malloc((size_t)contentLen);
    if (!buf) {
        http.end();
        return false;
    }

    WiFiClient *stream = http.getStreamPtr();
    const size_t read = stream->readBytes(buf, (size_t)contentLen);
    http.end();

    if (read == 0) {
        heap_caps_free(buf);
        return false;
    }

    *outData = buf;
    *outLen = read;
    return true;
}

static String unescapeJsonString(const String &raw) {
    String out;
    out.reserve(raw.length());
    for (unsigned int i = 0; i < raw.length(); i++) {
        char c = raw[i];
        if (c != '\\') {
            out += c;
            continue;
        }
        if (i + 1 >= raw.length()) break;
        char next = raw[++i];
        if (next == 'u' && i + 4 < raw.length()) {
            char hex[5] = {raw[i + 1], raw[i + 2], raw[i + 3], raw[i + 4], 0};
            out += (char)strtol(hex, nullptr, 16);
            i += 4;
            continue;
        }
        switch (next) {
            case '"': out += '"'; break;
            case '\\': out += '\\'; break;
            case '/': out += '/'; break;
            case 'n': out += '\n'; break;
            default: out += next; break;
        }
    }
    return out;
}

static int jsonIntField(const String &obj, const char *key, int fallback = 0) {
    const String needle = String("\"") + key + "\":";
    int pos = obj.indexOf(needle);
    if (pos < 0) return fallback;
    pos += needle.length();
    while (pos < (int)obj.length() && obj[pos] == ' ') pos++;
    return obj.substring(pos).toInt();
}

static String resolveMediaUrl(const String &url) {
    if (url.isEmpty()) return url;
    if (url.startsWith("http://") || url.startsWith("https://")) return url;
    if (url.startsWith("//")) return "https:" + url;
    if (url.startsWith("/") && g_invidiousHost.length()) return g_invidiousHost + url;
    return url;
}

static String jsonStringField(const String &obj, const char *key) {
    const String needle = String("\"") + key + "\":\"";
    int pos = obj.indexOf(needle);
    if (pos < 0) return "";
    pos += needle.length();
    int end = pos;
    while (end < (int)obj.length()) {
        if (obj[end] == '"') {
            if (end == pos || obj[end - 1] != '\\') break;
        }
        end++;
    }
    return unescapeJsonString(obj.substring(pos, end));
}

static int parseShortFeed(const String &json, YtShortEntry *entries, int maxEntries) {
    int count = 0;
    int searchFrom = 0;

    while (count < maxEntries) {
        int vidPos = json.indexOf("\"videoId\":\"", searchFrom);
        if (vidPos < 0) break;

        vidPos += 11;
        int vidEnd = json.indexOf('"', vidPos);
        if (vidEnd < 0) break;

        String id = json.substring(vidPos, vidEnd);
        if (id.length() < 6) {
            searchFrom = vidEnd;
            continue;
        }

        String title = "Short";
        int titlePos = json.indexOf("\"title\":\"", vidEnd);
        if (titlePos >= 0 && titlePos < vidEnd + 400) {
            titlePos += 9;
            int titleEnd = titlePos;
            while (titleEnd < (int)json.length()) {
                if (json[titleEnd] == '"') {
                    if (titleEnd == titlePos || json[titleEnd - 1] != '\\') break;
                }
                titleEnd++;
            }
            if (titleEnd > titlePos) title = unescapeJsonString(json.substring(titlePos, titleEnd));
        }

        bool duplicate = false;
        for (int i = 0; i < count; i++) {
            if (entries[i].id == id) {
                duplicate = true;
                break;
            }
        }

        if (!duplicate) {
            entries[count].id = id;
            entries[count].title = title;
            count++;
        }

        searchFrom = vidEnd;
    }

    return count;
}

static int fetchShortsFeed(YtShortEntry *entries, int maxEntries) {
    for (int h = 0; kInvidiousHosts[h] != nullptr; h++) {
        for (int p = 0; kApiPaths[p] != nullptr; p++) {
            esp_task_wdt_reset();
            String body;
            const String url = String(kInvidiousHosts[h]) + kApiPaths[p];
            displayTextLine("Fetching feed...");
            if (!httpGetBody(url, body)) continue;

            const int found = parseShortFeed(body, entries, maxEntries);
            if (found > 0) {
                g_invidiousHost = kInvidiousHosts[h];
                return found;
            }
        }
    }
    return 0;
}

static bool findBestAudioStream(const String &json, String &url, int &durationMs) {
    int search = 0;
    String bestUrl;
    int bestBitrate = 0;
    int bestDurationMs = 0;

    while (true) {
        int typePos = json.indexOf("\"type\":\"audio", search);
        if (typePos < 0) break;

        int objStart = json.lastIndexOf('{', typePos);
        int objEnd = json.indexOf('}', typePos);
        if (objStart < 0 || objEnd < 0) break;

        const String obj = json.substring(objStart, objEnd + 1);
        const String streamUrl = jsonStringField(obj, "url");
        const int bitrate = jsonIntField(obj, "bitrate");
        const int streamDurationMs = jsonIntField(obj, "approxDurationMs", 0);

        if (streamUrl.length() && bitrate >= bestBitrate) {
            bestBitrate = bitrate;
            bestUrl = streamUrl;
            bestDurationMs = streamDurationMs;
        }

        search = typePos + 8;
    }

    if (bestUrl.isEmpty()) return false;

    url = bestUrl;
    durationMs = bestDurationMs;
    return true;
}

static bool fillStoryboardLevel(const String &obj, int levelIdx, YtStoryboardLevel &sb) {
    sb.level = levelIdx;
    sb.templateUrl = jsonStringField(obj, "templateUrl");
    if (sb.templateUrl.isEmpty()) sb.templateUrl = jsonStringField(obj, "url");
    sb.count = jsonIntField(obj, "count", 1);
    sb.intervalMs = jsonIntField(obj, "interval", 1000);
    sb.rows = jsonIntField(obj, "rows", 1);
    sb.cols = jsonIntField(obj, "columns", jsonIntField(obj, "cols", 1));
    sb.tileW = jsonIntField(obj, "width", 160);
    sb.tileH = jsonIntField(obj, "height", 90);
    sb.sheetW = jsonIntField(obj, "storyboardWidth", sb.cols * sb.tileW);
    sb.sheetH = jsonIntField(obj, "storyboardHeight", sb.rows * sb.tileH);
    return sb.templateUrl.length() > 0 && sb.count > 0 && sb.intervalMs > 0;
}

static bool parseBestStoryboard(const String &json, YtStoryboardLevel &sb) {
    const int arr = json.indexOf("\"storyboards\":[");
    if (arr < 0) return false;

    const int arrEnd = json.indexOf("\"adaptiveFormats\"", arr);
    const int limit = arrEnd > arr ? arrEnd : json.length();

    int bestStart = -1;
    int bestInterval = INT_MAX;
    int bestCount = 0;
    int levelIdx = 0;
    int pos = arr;

    while (pos < limit) {
        pos = json.indexOf('{', pos + 1);
        if (pos < 0 || pos >= limit) break;

        int end = json.indexOf('}', pos);
        if (end < 0 || end > limit) break;

        const String obj = json.substring(pos, end + 1);
        const int interval = jsonIntField(obj, "interval");
        const int count = jsonIntField(obj, "count", 1);
        const bool better = interval > 0 &&
                            (interval < bestInterval || (interval == bestInterval && count > bestCount));
        if (better) {
            bestInterval = interval;
            bestCount = count;
            bestStart = pos;
            sb.level = levelIdx;
        }
        levelIdx++;
    }

    if (bestStart < 0) return false;

    const int end = json.indexOf('}', bestStart);
    return fillStoryboardLevel(json.substring(bestStart, end + 1), sb.level, sb);
}

static bool fetchVideoInfo(const String &videoId, YtVideoInfo &info) {
    info = {};
    info.id = videoId;

    for (int h = 0; kInvidiousHosts[h] != nullptr; h++) {
        String body;
        const String url = String(kInvidiousHosts[h]) + "/api/v1/videos/" + videoId;
        displayTextLine("Loading video...");
        if (!httpGetBody(url, body)) continue;

        info.title = jsonStringField(body, "title");
        info.lengthSec = jsonIntField(body, "lengthSeconds", 60);
        info.hasAudio = findBestAudioStream(body, info.audioUrl, info.audioDurationMs);
        info.hasStoryboard = parseBestStoryboard(body, info.storyboard);

        if (info.hasAudio || info.hasStoryboard) {
            g_invidiousHost = kInvidiousHosts[h];
            if (info.hasAudio) info.audioUrl = resolveMediaUrl(info.audioUrl);
            if (info.hasStoryboard) {
                info.storyboard.templateUrl = resolveMediaUrl(info.storyboard.templateUrl);
            }
            return true;
        }
    }

    return false;
}

static String storyboardSheetUrl(const YtStoryboardLevel &sb, int sheetIndex) {
    String url = sb.templateUrl;
    url.replace("$L", String(sb.level));
    url.replace("$N", String(sheetIndex));
    return url;
}

static bool loadStoryboardSheet(const YtStoryboardLevel &sb, int sheetIndex) {
    if (g_sheet.sheetIndex == sheetIndex && g_sheet.data) return true;

    freeSheetCache();

    uint8_t *data = nullptr;
    size_t len = 0;
    const String url = storyboardSheetUrl(sb, sheetIndex);
    if (!httpGetBytes(url, &data, &len, kStoryboardMaxBytes)) return false;

    g_sheet.sheetIndex = sheetIndex;
    g_sheet.data = data;
    g_sheet.len = len;
    return true;
}

static void renderJpegTile(
    const uint8_t *data,
    size_t len,
    int cropX,
    int cropY,
    int cropW,
    int cropH,
    int destX,
    int destY,
    int destW,
    int destH
) {
    if (!data || !JpegDec.decodeArray(data, len)) return;

    const uint16_t mcuW = JpegDec.MCUWidth;
    const uint16_t mcuH = JpegDec.MCUHeight;
    const int cropX1 = cropX + cropW;
    const int cropY1 = cropY + cropH;

    const float scaleX = destW / (float)cropW;
    const float scaleY = destH / (float)cropH;

    const bool swapBytes = tft.getSwapBytes();
    tft.setSwapBytes(true);

    while (JpegDec.read()) {
        const int mcuX = JpegDec.MCUx * mcuW;
        const int mcuY = JpegDec.MCUy * mcuH;
        if (mcuX + (int)mcuW <= cropX || mcuY + (int)mcuH <= cropY || mcuX >= cropX1 || mcuY >= cropY1) continue;

        uint16_t winW = mcuW;
        uint16_t winH = mcuH;
        uint16_t *pImg = JpegDec.pImage;

        if (mcuX + (int)mcuW > cropX1) winW = cropX1 - mcuX;
        if (mcuY + (int)mcuH > cropY1) winH = cropY1 - mcuY;

        const int dx = destX + (int)((mcuX - cropX) * scaleX);
        const int dy = destY + (int)((mcuY - cropY) * scaleY);
        const int dw = std::max(1, (int)(winW * scaleX));
        const int dh = std::max(1, (int)(winH * scaleY));

        if (dw == (int)winW && dh == (int)winH) {
            tft.pushImage(dx, dy, winW, winH, pImg);
        } else {
            tft.pushImage(dx, dy, dw, dh, pImg);
        }
    }

    tft.setSwapBytes(swapBytes);
}

static void computeDestRect(const YtStoryboardLevel &sb) {
    const int contentH = tftHeight - kContentTop - kContentBottomPad;
    g_destW = tftWidth - 8;
    g_destH = (sb.tileH * g_destW) / std::max(1, sb.tileW);
    if (g_destH > contentH) {
        g_destH = contentH;
        g_destW = (sb.tileW * g_destH) / std::max(1, sb.tileH);
    }
    g_destX = (tftWidth - g_destW) / 2;
    g_destY = kContentTop + (contentH - g_destH) / 2;
}

static bool decodeJpegTileToBuffer(
    const uint8_t *data,
    size_t len,
    int cropX,
    int cropY,
    int cropW,
    int cropH,
    uint16_t *out,
    int outW,
    int outH
) {
    if (!data || !out || !JpegDec.decodeArray(data, len)) return false;

    const uint16_t mcuW = JpegDec.MCUWidth;
    const uint16_t mcuH = JpegDec.MCUHeight;
    const int cropX1 = cropX + cropW;
    const int cropY1 = cropY + cropH;
    const float scaleX = outW / (float)cropW;
    const float scaleY = outH / (float)cropH;

    for (int y = 0; y < outH; y++) {
        for (int x = 0; x < outW; x++) out[y * outW + x] = TFT_BLACK;
    }

    while (JpegDec.read()) {
        const int mcuX = JpegDec.MCUx * mcuW;
        const int mcuY = JpegDec.MCUy * mcuH;
        if (mcuX + (int)mcuW <= cropX || mcuY + (int)mcuH <= cropY || mcuX >= cropX1 || mcuY >= cropY1) continue;

        uint16_t winW = mcuW;
        uint16_t winH = mcuH;
        uint16_t *pImg = JpegDec.pImage;
        if (mcuX + (int)mcuW > cropX1) winW = cropX1 - mcuX;
        if (mcuY + (int)mcuH > cropY1) winH = cropY1 - mcuY;

        for (uint16_t py = 0; py < winH; py++) {
            for (uint16_t px = 0; px < winW; px++) {
                const int sx = mcuX + px - cropX;
                const int sy = mcuY + py - cropY;
                const int dx = (int)(sx * scaleX);
                const int dy = (int)(sy * scaleY);
                if (dx >= 0 && dx < outW && dy >= 0 && dy < outH) {
                    out[dy * outW + dx] = pImg[py * mcuW + px];
                }
            }
        }
    }

    return true;
}

static int maxCacheFramesForBudget(size_t frameBytes) {
    if (frameBytes == 0) return 1;

    size_t freePsram = heap_caps_get_free_size(MALLOC_CAP_SPIRAM);
    size_t freeHeap = heap_caps_get_free_size(MALLOC_CAP_8BIT);
    size_t budget = 0;

    if (freePsram > kFrameCacheReserveBytes) budget = freePsram - kFrameCacheReserveBytes;
    if (budget < 256 * 1024 && freeHeap > kFrameCacheReserveBytes + 256 * 1024) {
        budget = freeHeap - kFrameCacheReserveBytes - 256 * 1024;
    }
    if (budget < 128 * 1024) budget = 128 * 1024;

    int maxFrames = (int)(budget / frameBytes);
    maxFrames = std::max(1, std::min(maxFrames, kMaxCachedFrames));
    return maxFrames;
}

static bool preloadStoryboardFrames(const YtVideoInfo &info, int maxFrames, uint32_t maxMs) {
    freeFrameCache();
    const YtStoryboardLevel &sb = info.storyboard;
    const int tilesPerSheet = sb.rows * sb.cols;
    if (tilesPerSheet <= 0) return false;

    computeDestRect(sb);
    const size_t frameBytes = (size_t)g_destW * (size_t)g_destH * sizeof(uint16_t);
    if (frameBytes == 0 || frameBytes > 512 * 1024) return false;

    const int budgetFrames = maxCacheFramesForBudget(frameBytes);
    const int framesToLoad =
        std::min(sb.count, std::min(budgetFrames, std::min(maxFrames, kMaxCachedFrames)));
    const uint32_t startMs = millis();

    displayTextLine("Caching frames...");
    for (int frameIndex = 0; frameIndex < framesToLoad; frameIndex++) {
        if (millis() - startMs >= maxMs) break;
        esp_task_wdt_reset();

        const int sheetIndex = frameIndex / tilesPerSheet;
        const int tileIndex = frameIndex % tilesPerSheet;
        const int row = tileIndex / sb.cols;
        const int col = tileIndex % sb.cols;

        if (!loadStoryboardSheet(sb, sheetIndex)) break;

        uint16_t *buf = (uint16_t *)heap_caps_malloc(frameBytes, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
        if (!buf) buf = (uint16_t *)malloc(frameBytes);
        if (!buf) break;

        const int cropX = col * sb.tileW;
        const int cropY = row * sb.tileH;
        if (!decodeJpegTileToBuffer(
                g_sheet.data, g_sheet.len, cropX, cropY, sb.tileW, sb.tileH, buf, g_destW, g_destH)) {
            heap_caps_free(buf);
            break;
        }

        g_frames[g_frameCount].pixels = buf;
        g_frames[g_frameCount].w = g_destW;
        g_frames[g_frameCount].h = g_destH;
        g_frameCount++;

        if ((frameIndex & 3) == 0) {
            tft.fillRect(10, 72, tftWidth - 20, 16, bruceConfig.bgColor);
            tft.setCursor(10, 72);
            tft.setTextColor(TFT_CYAN, bruceConfig.bgColor);
            tft.printf("Cache %d/%d", g_frameCount, framesToLoad);
        }

        yield();
    }

    freeSheetCache();
    return g_frameCount > 0;
}

static bool blitCachedFrame(int frameIndex) {
    if (frameIndex < 0 || frameIndex >= g_frameCount || !g_frames[frameIndex].pixels) return false;

    const int contentH = tftHeight - kContentTop - kContentBottomPad;
    tft.fillRect(0, kContentTop, tftWidth, contentH, TFT_BLACK);

    const bool swapBytes = tft.getSwapBytes();
    tft.setSwapBytes(true);
    tft.pushImage(g_destX, g_destY, g_frames[frameIndex].w, g_frames[frameIndex].h, g_frames[frameIndex].pixels);
    tft.setSwapBytes(swapBytes);
    return true;
}

static bool renderStoryboardFrame(const YtVideoInfo &info, int frameIndex) {
    if (frameIndex >= 0 && frameIndex < g_frameCount) return blitCachedFrame(frameIndex);
    const YtStoryboardLevel &sb = info.storyboard;
    const int tilesPerSheet = sb.rows * sb.cols;
    if (tilesPerSheet <= 0) return false;

    const int clampedFrame = std::min(frameIndex, sb.count - 1);
    const int sheetIndex = clampedFrame / tilesPerSheet;
    const int tileIndex = clampedFrame % tilesPerSheet;
    const int row = tileIndex / sb.cols;
    const int col = tileIndex % sb.cols;

    if (!loadStoryboardSheet(sb, sheetIndex)) return false;

    const int cropX = col * sb.tileW;
    const int cropY = row * sb.tileH;
    const int contentH = tftHeight - kContentTop - kContentBottomPad;
    int destW = tftWidth - 8;
    int destH = (sb.tileH * destW) / std::max(1, sb.tileW);
    if (destH > contentH) {
        destH = contentH;
        destW = (sb.tileW * destH) / std::max(1, sb.tileH);
    }
    const int destX = (tftWidth - destW) / 2;
    const int destY = kContentTop + (contentH - destH) / 2;

    tft.fillRect(0, kContentTop, tftWidth, contentH, TFT_BLACK);
    renderJpegTile(g_sheet.data, g_sheet.len, cropX, cropY, sb.tileW, sb.tileH, destX, destY, destW, destH);
    return true;
}

static String thumbUrlFor(const String &videoId) {
    return "https://i.ytimg.com/vi/" + videoId + "/hqdefault.jpg";
}

static bool showShortThumb(const YtShortEntry &entry) {
    uint8_t *img = nullptr;
    size_t imgLen = 0;
    if (!httpGetBytes(thumbUrlFor(entry.id), &img, &imgLen, kThumbMaxBytes)) return false;

    tft.fillRect(0, kContentTop, tftWidth, tftHeight - kContentTop - kContentBottomPad, bruceConfig.bgColor);
    showJpeg(img, imgLen, 0, kContentTop, true);
    heap_caps_free(img);
    return true;
}

static int syncDurationMs(const YtVideoInfo &info) {
    int ms = std::max(1000, info.lengthSec * 1000);
    if (info.audioDurationMs > 0) ms = info.audioDurationMs;
    return ms;
}

static int timelineFrameCount(const YtVideoInfo &info) {
    if (info.hasStoryboard && info.storyboard.count > 0) return info.storyboard.count;
    return std::max(1, g_frameCount);
}

static int frameIndexForPosition(unsigned long posMs, int totalMs, int frameCount) {
    if (frameCount <= 0) return 0;
    if (totalMs <= 0) totalMs = 1;
    if (frameCount == 1) return 0;

    const unsigned long clamped = std::min(posMs, (unsigned long)totalMs);
    const unsigned long long scaled =
        (unsigned long long)clamped * (unsigned long long)(frameCount - 1);
    int idx = (int)(scaled / (unsigned long)totalMs);
    return std::min(idx, frameCount - 1);
}

static int cachedFrameIndex(int timelineIndex) {
    if (g_frameCount <= 0) return timelineIndex;
    return std::min(timelineIndex, g_frameCount - 1);
}

static void drawShortChrome(const YtShortEntry &entry, int index, int total, bool paused, bool playing) {
    String title = "YT Shorts " + String(index + 1) + "/" + String(total);
    drawMainBorderWithTitle(title);

    const int footerY = tftHeight - 22;
    tft.fillRect(6, footerY - 2, tftWidth - 12, 20, bruceConfig.bgColor);

    tft.setTextSize(FP);
    tft.setTextColor(TFT_WHITE, bruceConfig.bgColor);
    tft.setCursor(8, footerY);
    String line = entry.title;
    if (line.length() > 28) line = line.substring(0, 25) + "...";
    tft.print(line);

    tft.setCursor(8, tftHeight - 38);
    tft.setTextColor(TFT_DARKGREY, bruceConfig.bgColor);
#ifdef HAS_ENCODER
    tft.print("Rotate: prev/next  Center: ");
#else
    tft.print("Prev/Next  Sel: ");
#endif
    tft.print(paused ? "play" : "pause");
    if (playing) {
        tft.print("  ");
        tft.setTextColor(TFT_GREEN, bruceConfig.bgColor);
        tft.print("SYNC");
        if (g_measuredFps > 0) tft.printf(" %dfps", g_measuredFps);
    }

    if (paused) {
        tft.fillRect(tftWidth / 2 - 34, tftHeight / 2 - 10, 68, 20, TFT_RED);
        tft.setTextColor(TFT_WHITE, TFT_RED);
        tft.setCursor(tftWidth / 2 - 28, tftHeight / 2 - 6);
        tft.print("PAUSED");
    }
}

static unsigned long playbackPositionMs(
    bool audioStarted, bool paused, int totalMs, unsigned long &timerStart, unsigned long &timerPausedAt
) {
#if defined(HAS_NS4168_SPKR)
    if (audioStarted) {
        const AudioPlaybackInfo info = getAudioPlaybackInfo();
        if (info.state == PLAYBACK_PLAYING || info.state == PLAYBACK_PAUSED) return info.position;
        if (info.state == PLAYBACK_IDLE && totalMs > 0) return (unsigned long)totalMs;
    }
#endif
    if (paused) return timerPausedAt;
    return millis() - timerStart;
}

// 0=exit, -1=prev, 1=next, 2=finished
static int playShortVideo(const YtShortEntry &entry, int index, int total) {
    YtVideoInfo info;
    if (!fetchVideoInfo(entry.id, info)) {
        displayError("Video info failed", true);
        return 0;
    }

    freeAllVideoCache();
    g_renderedFrames = 0;
    g_fpsWindowStart = millis();
    g_measuredFps = 0;

    const int totalMs = syncDurationMs(info);
    const int frameCount = timelineFrameCount(info);

    bool paused = false;
    int lastFrame = -1;
    unsigned long timerStart = 0;
    unsigned long timerPausedAt = 0;
    unsigned long lastUi = 0;
    unsigned long lastRenderMs = 0;

    showShortThumb(entry);
    drawShortChrome(entry, index, total, false, false);

    bool cacheReady = false;
    if (info.hasStoryboard) {
        cacheReady = preloadStoryboardFrames(info, kStartupPreloadMaxFrames, kStartupPreloadMaxMs);
    }

    bool audioStarted = false;
    unsigned long audioReadyMs = 0;
#if defined(HAS_NS4168_SPKR)
    if (info.hasAudio && info.audioUrl.length()) {
        audioStarted = playAudioHttpStream(info.audioUrl, PLAYBACK_ASYNC);
        if (audioStarted) audioReadyMs = millis() + 2500;
    }
#endif

    if (cacheReady && g_frameCount > 0) blitCachedFrame(0);
    else if (info.hasStoryboard) renderStoryboardFrame(info, 0);

    timerStart = millis();
    drawShortChrome(entry, index, total, paused, true);

    while (true) {
        if (check(EscPress)) {
            freeAllVideoCache();
#if defined(HAS_NS4168_SPKR)
            if (audioStarted) stopAudioPlayback();
#endif
            return 0;
        }
        if (check(PrevPress)) {
            freeAllVideoCache();
#if defined(HAS_NS4168_SPKR)
            if (audioStarted) stopAudioPlayback();
#endif
            return -1;
        }
        if (check(NextPress)) {
            freeAllVideoCache();
#if defined(HAS_NS4168_SPKR)
            if (audioStarted) stopAudioPlayback();
#endif
            return 1;
        }

        if (check(SelPress)) {
            paused = !paused;
#if defined(HAS_NS4168_SPKR)
            if (audioStarted) {
                pauseAudioPlayback();
            } else if (paused) {
                timerPausedAt = millis() - timerStart;
            } else {
                timerStart = millis() - timerPausedAt;
            }
#else
            if (paused) {
                timerPausedAt = millis() - timerStart;
            } else {
                timerStart = millis() - timerPausedAt;
            }
#endif
            drawShortChrome(entry, index, total, paused, true);
        }

        const unsigned long posMs =
            playbackPositionMs(audioStarted, paused, totalMs, timerStart, timerPausedAt);
        const unsigned long nowMs = millis();
        const int frameIndex = frameIndexForPosition(posMs, totalMs, frameCount);

        if (nowMs - lastRenderMs >= kFramePeriodMs) {
            lastRenderMs = nowMs;
            esp_task_wdt_reset();

            const int displayIndex = cachedFrameIndex(frameIndex);
            if (!paused && displayIndex != lastFrame) {
                lastFrame = displayIndex;
                if (cacheReady) {
                    blitCachedFrame(displayIndex);
                } else if (info.hasStoryboard) {
                    if (!renderStoryboardFrame(info, displayIndex)) showShortThumb(entry);
                }

                g_renderedFrames++;
                if (nowMs - g_fpsWindowStart >= 1000) {
                    g_measuredFps = (int)g_renderedFrames;
                    g_renderedFrames = 0;
                    g_fpsWindowStart = nowMs;
                }
            }
        }

        if (millis() - lastUi > 400) {
            lastUi = millis();
            drawShortChrome(entry, index, total, paused, true);
        }

#if defined(HAS_NS4168_SPKR)
        if (audioStarted && !isAudioPlaying() && !paused && millis() >= audioReadyMs) {
            const int endFrame = cachedFrameIndex(frameCount - 1);
            if (cacheReady) blitCachedFrame(endFrame);
            else if (info.hasStoryboard) renderStoryboardFrame(info, endFrame);
            freeAllVideoCache();
            return 2;
        }
#endif
        if (!audioStarted && !paused && posMs >= (unsigned long)totalMs) {
            const int endFrame = cachedFrameIndex(frameCount - 1);
            if (cacheReady) blitCachedFrame(endFrame);
            freeAllVideoCache();
            return 2;
        }

        delay(1);
    }
}

static void runShortsViewer(YtShortEntry *entries, int count) {
    if (count <= 0) return;

    int index = 0;

    while (true) {
        const int result = playShortVideo(entries[index], index, count);
        if (result == 0) break;
        if (result < 0) index = (index - 1 + count) % count;
        else if (result > 0) index = (index + 1) % count;
        delay(80);
    }
}

static void showVesselPrompt(const String &deviceName) {
    drawMainBorderWithTitle("BT WiFi Vessel");
    tft.setTextSize(FP);
    tft.setTextColor(TFT_WHITE, bruceConfig.bgColor);
    tft.setCursor(10, 36);
    tft.println("Vessel selected:");
    tft.setTextColor(TFT_CYAN, bruceConfig.bgColor);
    tft.println(deviceName);
    tft.println();
    tft.setTextColor(TFT_YELLOW, bruceConfig.bgColor);
    tft.println("On that phone:");
    tft.println("1) Enable hotspot");
    tft.println("2) Keep BT on");
    tft.println();
    tft.setTextColor(TFT_WHITE, bruceConfig.bgColor);
    tft.println("Next: connect T-Embed");
    tft.println("to the hotspot WiFi.");
    tft.setCursor(10, tftHeight - 24);
    tft.setTextColor(TFT_DARKGREY, bruceConfig.bgColor);
    tft.println("Center: continue");
    delay(200);

    while (!check(SelPress)) {
        if (check(EscPress)) return;
        delay(20);
    }
}

static bool pickBluetoothVessel(String &deviceName) {
    deviceName = "";

    options = {
        {"Continue with WiFi hotspot",
         [&]() {
             deviceName = "Phone hotspot";
         }},
        {"Pick phone via BLE scan",
         [&]() {
             String picked;
             if (marauder_ble_pick_device(picked, "Pick BT Vessel") && picked.length()) {
                 deviceName = picked;
                 if (deviceName != "Phone hotspot") showVesselPrompt(deviceName);
             }
         }},
        {"Back", []() {}},
    };

    addOptionToMainMenu();
    loopOptions(options, MENU_TYPE_SUBMENU, "YT Shorts");
    options.clear();
    return deviceName.length() > 0;
}

static bool ensureWifiInternet() {
    if (!wifiConnected) {
        displayTextLine("Connect WiFi...");
        if (!wifiConnectMenu(WIFI_STA)) return false;
    }

    if (WiFi.status() != WL_CONNECTED) return false;

    displayTextLine("Checking internet...");
    for (int i = 0; i < 8; i++) {
        if (internetConnection()) return true;
        delay(400);
    }

    displayError("No internet access", true);
    return false;
}

static void runYtShorts() {
    String vesselName;
    if (!pickBluetoothVessel(vesselName)) return;

    marauder_ble_stop();
    delay(150);

    if (!ensureWifiInternet()) return;

    const int count = fetchShortsFeed(g_shortEntries, kMaxShorts);
    if (count <= 0) {
        displayError("Could not load shorts", true);
        return;
    }

    runShortsViewer(g_shortEntries, count);
}

} // namespace

void yt_shorts_menu() { runYtShorts(); }

#else

void yt_shorts_menu() {}

#endif
