#pragma once

#include <Arduino.h>
#include <FS.h>

enum PlaybookStepKind : uint8_t {
    PB_BRIEF = 0,
    PB_CHECKPOINT,
    PB_WIFI_SCAN,
    PB_ADVISOR_SAVE,
    PB_MODULE,
    PB_WARDRIVE_WIFI,
    PB_WARDRIVE_BOTH,
    PB_EVIDENCE_SNAPSHOT,
    PB_EXPORT_MANIFEST,
};

enum PlaybookStepResult : uint8_t {
    PB_STEP_OK = 0,
    PB_STEP_SKIP,
    PB_STEP_ABORT,
};

struct PlaybookStep {
    const char *id;
    const char *phase;
    const char *title;
    const char *detail;
    PlaybookStepKind kind;
    void (*moduleFn)();
    bool skippable;
};

struct PlaybookDef {
    const char *id;
    const char *title;
    const char *subtitle;
    const char *estDuration;
    const PlaybookStep *steps;
    int stepCount;
};

struct PlaybookSession {
    String sessionId;
    String playbookId;
    String playbookTitle;
    String evidenceDir;
    FS *fs = nullptr;
    unsigned long startedMs = 0;
    int stepIndex = 0;
    int stepsCompleted = 0;
    bool aborted = false;
};
