#pragma once

#include "playbook_types.h"

bool playbookInitSession(PlaybookSession &session, const PlaybookDef &def);
void playbookLog(PlaybookSession &session, const char *event, const String &detail = "");
PlaybookStepResult playbookRunStep(PlaybookSession &session, const PlaybookStep &step);
bool playbookRunCampaign(const PlaybookDef &def);
void playbookExportManifest(PlaybookSession &session);
void playbooksMenu();
