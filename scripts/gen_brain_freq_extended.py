#!/usr/bin/env python3
"""Generate brain_freq_extended.h with 250+ additional presets."""

from pathlib import Path

OUT = Path(__file__).resolve().parent.parent / "src/modules/others/brain_freq_extended.h"

def line(label, hz, note, carrier=0):
    carrier_part = f", {carrier:.1f}f" if carrier else ""
    safe_label = label.replace('"', '\\"')
    safe_note = note.replace('"', '\\"')
    return f'    {{"{safe_label}", {hz:.2f}f, "{safe_note}"{carrier_part}}},\n'

def emit_array(name, entries):
    lines = [f"static const BrainFreqPreset {name}[] = {{\n"]
    for e in entries:
        lines.append(line(*e))
    lines.append("};\n")
    return "".join(lines)

entries = {}

# --- Solfeggio & sacred tones (carrier = solfeggio, beat = entrainment) ---
solfeggio_carriers = [
    (174, "Pain relief, grounding anchor"),
    (285, "Tissue repair, field reset"),
    (396, "Liberation from fear"),
    (417, "Facilitating change"),
    (528, "Love frequency, DNA repair"),
    (639, "Connection, relationships"),
    (741, "Awakening intuition"),
    (852, "Spiritual order"),
    (963, "Pineal activation"),
    (111, "Cell rejuvenation"),
    (222, "Cellular matrix"),
    (333, "Ascended balance"),
    (444, "Archangelic shield"),
    (555, "DNA recode pulse"),
    (666, "Shadow integration"),
    (777, "Crown download"),
    (888, "Abundance gate"),
    (999, "Completion cycle"),
]
beats = [0.5, 1.0, 1.5, 2.0, 3.0, 4.0, 5.0, 6.0, 7.83, 8.0, 10.0, 12.0]
solf = []
for carrier, cnote in solfeggio_carriers:
    for beat in beats[:3]:
        solf.append((f"Solf {int(carrier)}@{beat:.1f}", beat, cnote, float(carrier)))
entries["kSolfeggioPresets"] = solf[:42]

# --- Rife research carriers ---
rife_base = [
    (20, "General relax"),
    (40, "Candida research"),
    (72, "Cold frequency"),
    (95, "General tonic"),
    (120, "General program"),
    (144, "Balance"),
    (155, "Harmonic sweep"),
    (200, "Detox support"),
    (212, "General"),
    (250, "General"),
    (300, "General"),
    (412, "Liver support"),
    (440, "Standard A"),
    (465, "Nervous system"),
    (522, "DNA"),
    (528, "Love"),
    (580, "Immune"),
    (600, "General"),
    (625, "General"),
    (650, "General"),
    (700, "General"),
    (727, "Classic Rife"),
    (787, "Classic Rife"),
    (800, "General"),
    (802, "Classic Rife"),
    (880, "Classic Rife"),
    (900, "General"),
    (950, "General"),
    (1000, "High harmonic"),
    (1050, "Upper sweep"),
    (1100, "Upper sweep"),
    (1150, "Upper sweep"),
    (1200, "Upper sweep"),
    (1500, "High band"),
    (1800, "High band"),
    (2000, "High band"),
    (2128, "High band"),
    (2180, "High band"),
    (2217, "High band"),
    (2489, "High band"),
    (2720, "High band"),
    (3000, "High band"),
    (5000, "Very high"),
    (10000, "Very high"),
]
rife = []
for i, (carrier, note) in enumerate(rife_base):
    beat = 0.5 + (i % 12) * 0.75
    rife.append((f"Rife {carrier}", beat, note, float(carrier)))
entries["kRifePresets"] = rife[:44]

# --- Chakras ---
chakras = [
    ("Root", 194.18, "Muladhara grounding", 396.0),
    ("Sacral", 210.42, "Svadhisthana flow", 417.0),
    ("Solar Plexus", 126.22, "Manipura power", 528.0),
    ("Heart", 136.10, "Anahata openness", 639.0),
    ("Throat", 141.27, "Vishuddha expression", 741.0),
    ("Third Eye", 221.23, "Ajna vision", 852.0),
    ("Crown", 172.06, "Sahasrara unity", 963.0),
]
chakra = []
for name, planet_hz, note, solf in chakras:
    for beat in [4.0, 6.0, 7.83, 10.0, 12.0]:
        chakra.append((f"{name} {beat:.0f}", beat, note, solf))
    chakra.append((f"{name} deep", 1.5, f"{note} — delta anchor", solf))
entries["kChakraPresets"] = chakra[:42]

# --- EEG bands ---
eeg = []
bands = [
    ("Delta deep", 0.5, "Deep dreamless sleep"),
    ("Delta", 1.0, "Healing, unconscious"),
    ("Delta light", 2.0, "Deep trance edge"),
    ("Theta deep", 3.5, "Hypnagogic gateway"),
    ("Theta", 4.5, "Meditation, creativity"),
    ("Theta high", 6.0, "REM threshold"),
    ("Alpha low", 7.5, "Relaxed awareness"),
    ("Alpha", 10.0, "Calm focus"),
    ("Alpha high", 12.0, "Light meditation"),
    ("SMR", 14.0, "Sensorimotor rhythm"),
    ("Beta low", 15.0, "Relaxed alertness"),
    ("Beta", 18.0, "Active thinking"),
    ("Beta mid", 22.0, "Engaged focus"),
    ("Beta high", 27.0, "High alertness"),
    ("Gamma low", 30.0, "Binding perception"),
    ("Gamma", 40.0, "Peak cognition"),
    ("Gamma high", 50.0, "Hyper-synchrony"),
    ("Hypergamma", 80.0, "Extreme synchrony"),
    ("Lambda", 100.0, "Reported mystical"),
    ("Epsilon", 0.25, "Extreme slow"),
]
for label, hz, note in bands:
    eeg.append((label, hz, note))
# sub-harmonics and offsets
for base_label, base_hz, base_note in bands[:15]:
    for off in [0.25, 0.5]:
        eeg.append((f"{base_label}+{off}", base_hz + off, f"{base_note} — fine tune"))
entries["kEegPresets"] = eeg[:42]

# --- Body & organs ---
body_parts = [
    ("Adrenal", 8.0, "Stress gland pulse"),
    ("Thyroid", 12.5, "Metabolic tempo"),
    ("Pineal", 7.83, "Circadian gate"),
    ("Pituitary", 9.0, "Master gland"),
    ("Heart", 1.2, "Cardiac coherence"),
    ("Lungs", 11.0, "Breath rhythm"),
    ("Liver", 6.5, "Detox cycle"),
    ("Kidney", 5.8, "Filtration pulse"),
    ("Stomach", 4.2, "Digestive wave"),
    ("Colon", 3.8, "Gut motility"),
    ("Pancreas", 7.0, "Glucose rhythm"),
    ("Spleen", 6.2, "Immune reservoir"),
    ("Bladder", 5.0, "Pelvic floor"),
    ("Spine base", 2.5, "Sacral anchor"),
    ("Spine mid", 6.0, "Thoracic flow"),
    ("Spine crown", 10.5, "Cervical lift"),
    ("Blood", 9.5, "Circulation"),
    ("Bone", 3.0, "Skeletal resonance"),
    ("Muscle", 14.0, "Motor tone"),
    ("Nerve", 18.0, "Axon firing"),
    ("Skin", 13.0, "Peripheral sense"),
    ("Eye", 16.0, "Visual cortex"),
    ("Ear", 11.5, "Auditory cortex"),
    ("Jaw", 8.5, "TMJ tension"),
    ("Neck", 7.5, "Cervical strain"),
    ("Shoulder", 9.8, "Trapezius knot"),
    ("Chest", 10.2, "Pectoral tight"),
    ("Lower back", 4.8, "Lumbar ache"),
    ("Hip", 5.5, "Pelvic tilt"),
    ("Knee", 6.8, "Joint awareness"),
    ("Ankle", 7.2, "Ground contact"),
    ("Hand", 12.2, "Fine motor"),
    ("Foot", 4.5, "Plantar pulse"),
    ("Immune", 8.8, "Defense rhythm"),
    ("Lymph", 6.6, "Drainage wave"),
    ("Fascia", 5.2, "Connective web"),
    ("Meridian LI", 7.0, "Large intestine"),
    ("Meridian LU", 9.0, "Lung channel"),
    ("Meridian HT", 1.5, "Heart channel"),
    ("Meridian SP", 4.0, "Spleen channel"),
    ("Meridian KI", 3.5, "Kidney channel"),
    ("Meridian GB", 11.0, "Gallbladder"),
]
entries["kBodyPresets"] = [(n, h, no) for n, h, no in body_parts[:42]]

# --- Trance, sleep, consciousness ---
trance = [
    ("Deep sleep", 0.8, "N3 slow wave"),
    ("Sleep onset", 1.5, "Hypnic jerk zone"),
    ("Power nap", 3.0, "Quick recharge"),
    ("Lucid prep", 5.0, "Dream awareness"),
    ("Astral edge", 5.5, "OBE threshold"),
    ("Waking dream", 6.5, "Hypnagogic"),
    ("Shamanic", 4.8, "Journey drum"),
    ("Monroe Focus 10", 6.3, "Mind awake body asleep"),
    ("Monroe Focus 12", 7.0, "Expanded awareness"),
    ("Monroe Focus 15", 5.0, "No time"),
    ("Monroe Focus 21", 4.5, "Bridge to other"),
    ("Gateway CHEC", 6.0, "Consciousness exploration"),
    ("Hemi-Sync", 7.83, "Bilateral balance"),
    ("Holosync", 4.0, "Meditation push"),
    ("NSR", 10.0, "Natural stress relief"),
    ("Zen sit", 8.0, "Zazen stillness"),
    ("Vipassana", 9.0, "Insight sit"),
    ("Transcendental", 7.0, "Mantra dive"),
    ("Yoga nidra", 2.0, "Psychic sleep"),
    ("NSDR", 3.5, "Non-sleep deep rest"),
    ("Flow state", 20.0, "In the zone"),
    ("Runner high", 22.0, "Endorphin wave"),
    ("Creative burst", 18.5, "Idea flood"),
    ("Study focus", 16.0, "Retention mode"),
    ("Exam calm", 14.5, "Test composure"),
    ("Public speak", 15.5, "Stage presence"),
    ("Social ease", 11.0, "Conversation flow"),
    ("Empath open", 8.5, "Feeling others"),
    ("Psychic shield", 13.0, "Boundary up"),
    ("Grounding", 7.83, "Earth anchor"),
    ("Centering", 9.5, "Core stability"),
    ("Shielding", 12.0, "Aura harden"),
    ("Cleansing", 10.5, "Field clear"),
    ("Charging", 15.0, "Energy up"),
    ("Releasing", 6.0, "Let go"),
    ("Forgiveness", 5.5, "Grudge melt"),
    ("Gratitude", 10.0, "Heart open"),
    ("Compassion", 8.0, "Loving kindness"),
    ("Inner child", 4.0, "Soft memory"),
    ("Shadow work", 6.66, "Dark mirror"),
    ("Integration", 7.5, "Parts unite"),
    ("Ascension", 33.0, "Upper pull"),
]
entries["kTrancePresets"] = trance[:42]

# --- Extended symptoms (+42) ---
ext_symptoms = [
    ("Dry mouth", 8.2, "Cotton tongue"),
    ("Excess saliva", 6.7, "Drool reflex"),
    ("Yawning wave", 2.8, "Uncontrollable yawns"),
    ("Sneeze urge", 14.5, "Phantom allergen"),
    ("Cough tickle", 13.2, "Throat scratch"),
    ("Chest tight", 11.5, "Band around ribs"),
    ("Short breath", 17.2, "Air hunger"),
    ("Sigh loop", 9.3, "Deep sigh repeat"),
    ("Hiccup", 12.1, "Diaphragm spasm"),
    ("Bloating", 4.1, "Gas pressure"),
    ("Acid reflux", 5.9, "Burn rise"),
    ("Hunger pang", 7.6, "Empty stomach"),
    ("Thirst", 10.8, "Dry need"),
    ("Feverish", 15.8, "Heat without temp"),
    ("Cold sweat", 6.9, "Clammy skin"),
    ("Flush face", 16.2, "Cheek burn"),
    ("Pale drain", 5.3, "Blood leave face"),
    ("Eye twitch", 19.5, "Lid flutter"),
    ("Jaw clench", 13.8, "Grind urge"),
    ("Tooth ache", 11.2, "Phantom dental"),
    ("Ear pop", 10.5, "Pressure shift"),
    ("Nose stuff", 8.9, "Congestion feel"),
    ("Leg restless", 12.6, "RLS urge"),
    ("Muscle cramp", 14.8, "Charley horse"),
    ("Joint ache", 9.7, "Arthritis tint"),
    ("Back spasm", 7.4, "Lumbar seize"),
    ("Neck stiff", 10.1, "Can't turn"),
    ("Shoulder pinch", 11.9, "Trap knot"),
    ("Hand numb", 8.4, "Pins needles"),
    ("Foot asleep", 6.1, "Tingling sole"),
    ("Bladder urge", 5.6, "Bathroom now"),
    ("Bowel urge", 4.4, "Sudden need"),
    ("Libido spike", 22.0, "Sudden arousal"),
    ("Libido drop", 3.2, "Flat desire"),
    ("Menstrual cramp", 6.5, "Pelvic ache"),
    ("Hot flash", 18.5, "Heat surge"),
    ("Night sweat", 7.1, "Drench sleep"),
    ("Allergy itch", 13.5, "Histamine itch"),
    ("Histamine", 14.2, "Mast cell feel"),
    ("Inflammation", 9.2, "Swollen sense"),
    ("Fatigue crash", 2.2, "Sudden wipe"),
    ("Adrenal dump", 17.8, "Aftershock tired"),
]
entries["kExtSymptomPresets"] = ext_symptoms

# --- Extended emotions (+42) ---
ext_emotions = [
    ("Joy", 25.0, "Bright lift"),
    ("Bliss", 35.0, "Peak content"),
    ("Content", 11.0, "Enough feeling"),
    ("Serenity", 9.0, "Still water"),
    ("Peace", 8.0, "No conflict"),
    ("Hope", 12.5, "Tomorrow ok"),
    ("Trust", 10.5, "Safe enough"),
    ("Courage", 16.0, "Face it"),
    ("Pride", 19.0, "Chest swell"),
    ("Shame", 5.8, "Want to hide"),
    ("Embarrass", 14.8, "Face hot"),
    ("Humiliation", 6.2, "Shrinking"),
    ("Disgust", 11.8, "Recoil"),
    ("Contempt", 15.2, "Cold scorn"),
    ("Resentment", 12.2, "Old anger"),
    ("Bitterness", 8.8, "Sour memory"),
    ("Envy", 13.2, "Want theirs"),
    ("Spite", 15.8, "Petty revenge"),
    ("Schadenfreude", 18.0, "Glad they fell"),
    ("Awe", 20.5, "Vast wonder"),
    ("Wonder", 17.5, "Child eyes"),
    ("Curiosity", 16.5, "Must know"),
    ("Boredom", 6.5, "Nothing sticks"),
    ("Restlessness", 21.0, "Need move"),
    ("Anticipation", 18.5, "Something coming"),
    ("Surprise", 24.0, "Didn't expect"),
    ("Shock", 26.0, "System jolt"),
    ("Relief", 11.5, "Weight off"),
    ("Gratitude", 10.0, "Thankful"),
    ("Tenderness", 8.5, "Soft heart"),
    ("Longing", 7.8, "Missing ache"),
    ("Nostalgia", 6.8, "Past glow"),
    ("Melancholy", 5.9, "Sweet sad"),
    ("Wistful", 7.3, "If only"),
    ("Vulnerable", 6.4, "Exposed"),
    ("Defensive", 14.5, "Walls up"),
    ("Stubborn", 13.8, "Won't bend"),
    ("Rebellious", 19.5, "Break rules"),
    ("Obedient", 9.8, "Follow order"),
    ("Submissive", 5.4, "Yield control"),
    ("Dominant", 17.2, "Take lead"),
    ("Playful", 23.0, "Mischief"),
]
entries["kExtEmotionPresets"] = ext_emotions

total_new = sum(len(v) for v in entries.values())
assert total_new >= 250, total_new

parts = [
    "#pragma once\n",
    "// Auto-generated by scripts/gen_brain_freq_extended.py — do not edit by hand.\n",
    "// Requires BrainFreqPreset from brain_freq_data.h\n\n",
]
for name, arr in entries.items():
    parts.append(emit_array(name, arr))

parts.append(f"// Total extended presets: {total_new}\n")

OUT.write_text("".join(parts), encoding="utf-8")
print(f"Wrote {total_new} presets to {OUT}")
