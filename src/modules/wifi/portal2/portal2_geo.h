#pragma once

#include "portal2_types.h"

Portal2GeoFix portal2PollGeo();
bool portal2PickWardriveTarget(
    const String &sessionFile, String &outSsid, int &outChannel, int &outRssi, Portal2GeoFix &outGeo
);
