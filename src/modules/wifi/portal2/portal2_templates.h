#pragma once

#include "portal2_types.h"
#include <FS.h>

struct Portal2VendorMatch {
    String vendorId;
    String vendorLabel;
    int score = 0;
};

Portal2VendorMatch portal2MatchVendor(const String &ssid);
String portal2RenderTemplate(const String &vendorId, const String &ssid);
bool portal2LoadTemplateFromSd(const String &vendorId, const String &ssid, String &outHtml);
String portal2ResolveHtml(const String &ssid, String &outVendorId, String &outVendorLabel);
void portal2SeedDefaultTemplates(FS &fs);
