#pragma once

#include <Arduino.h>

enum BrainFreqCategory : uint8_t {
    CAT_SYMPTOMS = 0,
    CAT_EMOTIONS,
    CAT_SENSORY,
    CAT_MIND,
    CAT_EXT_SYMPTOMS,
    CAT_EXT_EMOTIONS,
    CAT_SOLFEGGIO,
    CAT_RIFE,
    CAT_CHAKRA,
    CAT_EEG,
    CAT_BODY,
    CAT_TRANCE,
    CAT_COUNT
};

struct BrainFreqPreset {
    const char *label;
    float hz;
    const char *note;
    float carrierHz; // 0 = pick automatically from beat Hz
};

static const char *kCategoryNames[] = {
    "Symptoms",
    "Emotions",
    "Sensory",
    "Mind",
    "More Symptoms",
    "More Emotions",
    "Solfeggio",
    "Rife",
    "Chakras",
    "EEG Waves",
    "Body",
    "Trance",
};

// Physical & psychosomatic symptom induction
static const BrainFreqPreset kSymptomPresets[] = {
    {"Nausea",           3.33f,  "Stomach churn, motion sickness feel"},
    {"Vertigo",          7.00f,  "Balance loss, room spin"},
    {"Head pressure",    12.00f, "Sinus-like cranial squeeze"},
    {"Disorientation",   4.50f,  "Where-am-I drift"},
    {"Hallucinations",   18.98f, "Reported visual field anomalies"},
    {"Ghost sighting",   19.00f, "Peripheral shadow flicker"},
    {"Anxiety spike",    17.00f, "Sudden unease, chest tightness"},
    {"Panic flush",      17.50f, "Adrenal surge, shallow breath"},
    {"Tinnitus",         22.00f, "Persistent ear ring"},
    {"Migraine aura",    8.70f,  "Visual zigzag, head throb"},
    {"Heavy drowsiness", 2.00f,  "Eyelids sink, limbs heavy"},
    {"Insomnia",         14.50f, "Alert when you need sleep"},
    {"Heart flutter",    1.20f,  "Pulse awareness, skipped beat feel"},
    {"Stomach knot",     5.20f,  "Gut clench, appetite drop"},
    {"Skin crawl",       13.80f, "Crawling sensation on arms"},
    {"Tremor",           11.00f, "Fine hand shake feel"},
    {"Brain zap",        20.50f, "Electric jolt sensation"},
    {"Static shock",     23.00f, "Micro-jolt tingle"},
    {"Vertigo spin",     8.30f,  "Inner ear swirl"},
    {"Dry eyes",         19.20f, "Gritty blink urge"},
    {"Jaw pop",          10.40f, "TMJ click feel"},
    {"Spine tingle",     6.60f,  "Ascending shiver"},
    {"Pulse in ears",    1.80f,  "Heartbeat in canal"},
};

// Emotional state push
static const BrainFreqPreset kEmotionPresets[] = {
    {"Fear",             4.50f,  "Primal dread, hypervigilance"},
    {"Dread",            6.66f,  "Slow-building doom"},
    {"Sadness",          6.00f,  "Low mood, withdrawal"},
    {"Grief",            5.50f,  "Acute loss, tear pressure"},
    {"Anger",            13.50f, "Hot irritation, snap-ready"},
    {"Rage",             14.00f, "Aggressive edge"},
    {"Euphoria",         40.00f, "Brief lift, manic tint"},
    {"Calm",             10.00f, "Alpha-like ease"},
    {"Love",             7.83f,  "528 Hz solfeggio — warmth, bonding", 528.0f},
    {"Apathy",           5.00f,  "Flat affect, don't care"},
    {"Paranoia",         16.50f, "They're watching"},
    {"Irritability",     15.50f, "Everything grates"},
    {"Loneliness",       7.20f,  "Hollow social ache"},
    {"Jealousy",         12.80f, "Comparison sting"},
    {"Guilt",            6.80f,  "Weight on conscience"},
    {"Mania",            38.00f, "Racing thoughts, no brake"},
    {"Despair",          4.20f,  "Hopeless sink"},
    {"Affection",        9.20f,  "Warm closeness"},
    {"Homesick",         6.30f,  "Place you miss"},
    {"Homesick ache",    5.70f,  "Distance weight"},
    {"Triumph",          28.00f, "Victory swell"},
    {"Relief wash",      11.80f, "Tension release"},
    {"Crush",            13.30f, "Butterfly rush"},
    {"Homesick calm",    8.10f,  "Safe memory glow"},
};

// Sensory distortion & phantom percepts
static const BrainFreqPreset kSensoryPresets[] = {
    {"Visual snow",      18.50f, "Static overlay on vision"},
    {"Auditory whispers", 11.50f, "Muffled voices at edge of hearing"},
    {"Body vibration",   7.83f,  "Schumann-like full-body hum"},
    {"Ear ringing",      21.00f, "High persistent tone"},
    {"Phantom touch",    9.00f,  "Something brushed your skin"},
    {"Deja vu",          7.20f,  "This already happened"},
    {"Time drag",        3.50f,  "Seconds feel stretched"},
    {"Time rush",        25.00f, "Clock runs too fast"},
    {"Color bleed",      18.20f, "Edges smear, trails linger"},
    {"Depth warp",       16.00f, "Room feels wrong-sized"},
    {"Taste metallic",   14.20f, "Copper mouth, no cause"},
    {"Smell burn",       8.50f,  "Phantom smoke or ozone"},
    {"Chills",           6.40f,  "Cold wave down spine"},
    {"Pressure ears",    11.80f, "Pop without altitude change"},
    {"Float sensation",  4.80f,  "Body lighter than bed"},
    {"Ground tilt",      7.40f,  "Floor feels off-level"},
    {"Synesthesia",      17.80f, "Sound becomes color"},
    {"Afterimage",       19.80f, "Ghost shape linger"},
    {"Tunnel vision",    15.60f, "Peripheral fade"},
    {"Hyperacusis",      24.50f, "Normal sounds too loud"},
    {"Derealization",    5.50f,  "World feels fake"},
    {"Body map blur",    8.20f,  "Limbs feel wrong-sized"},
    {"Motion after",     12.40f, "Still see movement"},
};

// Cognitive & consciousness effects
static const BrainFreqPreset kMindPresets[] = {
    {"Confusion",        13.00f, "Can't track the thread"},
    {"Brain fog",        5.50f,  "Thinking through mud"},
    {"Hyperfocus",       20.00f, "Locked on one thing"},
    {"Memory slip",      4.00f,  "Names and faces vanish"},
    {"Hypnagogic drift", 4.80f,  "Awake but dreaming"},
    {"Dissociation",     6.30f,  "Watching yourself from outside"},
    {"Racing thoughts",  22.50f, "Unstoppable inner monologue"},
    {"Blank mind",       2.50f,  "Nothing in the head"},
    {"Suggestibility",   7.50f,  "Ideas stick easier"},
    {"Intrusive loop",   15.00f, "Same thought on repeat"},
    {"Decision freeze",  9.50f,  "Can't pick, paralyzed"},
    {"False memory",     6.90f,  "Sure it happened — maybe not"},
    {"Out-of-body",      5.80f,  "Floating above the scene"},
    {"Lucid edge",       7.00f,  "Almost aware you're dreaming"},
    {"Depersonalize",    6.10f,  "You don't feel like you"},
    {"Stupor",           1.50f,  "Heavy mental shutdown"},
    {"Flow edge",        19.50f, "Almost in the zone"},
    {"Analysis loop",    16.80f, "Overthinking spiral"},
    {"Creative block",   7.80f,  "Ideas won't come"},
    {"Eureka flash",     31.00f, "Sudden insight pop"},
    {"Mental fatigue",   3.80f,  "Cognitive battery dead"},
    {"Reading trance",   9.20f,  "Words absorb you"},
    {"Math focus",       21.50f, "Numbers lock in"},
};

struct BrainFreqCatalog {
    const BrainFreqPreset *presets;
    uint16_t count;
};

#include "brain_freq_extended.h"

static const BrainFreqCatalog kCatalog[] = {
    {kSymptomPresets,     sizeof(kSymptomPresets) / sizeof(kSymptomPresets[0])    },
    {kEmotionPresets,     sizeof(kEmotionPresets) / sizeof(kEmotionPresets[0])    },
    {kSensoryPresets,     sizeof(kSensoryPresets) / sizeof(kSensoryPresets[0])    },
    {kMindPresets,        sizeof(kMindPresets) / sizeof(kMindPresets[0])        },
    {kExtSymptomPresets,  sizeof(kExtSymptomPresets) / sizeof(kExtSymptomPresets[0])},
    {kExtEmotionPresets,  sizeof(kExtEmotionPresets) / sizeof(kExtEmotionPresets[0])},
    {kSolfeggioPresets,   sizeof(kSolfeggioPresets) / sizeof(kSolfeggioPresets[0])  },
    {kRifePresets,        sizeof(kRifePresets) / sizeof(kRifePresets[0])        },
    {kChakraPresets,      sizeof(kChakraPresets) / sizeof(kChakraPresets[0])      },
    {kEegPresets,         sizeof(kEegPresets) / sizeof(kEegPresets[0])           },
    {kBodyPresets,        sizeof(kBodyPresets) / sizeof(kBodyPresets[0])        },
    {kTrancePresets,      sizeof(kTrancePresets) / sizeof(kTrancePresets[0])      },
};

static inline uint16_t brainFreqTotalPresets() {
    uint16_t total = 0;
    for (uint8_t i = 0; i < CAT_COUNT; i++) total += kCatalog[i].count;
    return total;
}
