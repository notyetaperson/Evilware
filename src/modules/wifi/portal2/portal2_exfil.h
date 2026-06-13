#pragma once

#include "portal2_types.h"

bool portal2ExfilCapture(
    const String &ssid, const String &vendor, const String &credsLine, const Portal2GeoFix &geo,
    const String &session
);
