"""Generate Rapport's MCM menu from the files that already hold the defaults.

    python scripts/build-mcm.py

Writes data/MCM/Config/Rapport/config.json (the pages) and settings.ini (what MCM
shows as the default). The defaults are READ from scoring.json, barks.json, narrator.json
and names.json, never
typed here, so the menu cannot drift from what the plugin does without MCM: there is
one source for every number. Re-run after changing either json.

The plugin reads the player's choices from Data/MCM/Settings/Rapport.ini under the
same section names and the typed keys MCM writes, stripping the prefix to find the
json key (src/McmSettings.cpp), and reloads within one 20s pass of a slider moving.
"""
import json
import pathlib

ROOT = pathlib.Path(__file__).resolve().parent.parent
DATA = ROOT / "data" / "F4SE" / "Plugins" / "Rapport"
OUT = ROOT / "data" / "MCM" / "Config" / "Rapport"

scoring = json.loads((DATA / "scoring.json").read_text(encoding="utf-8"))
barks = json.loads((DATA / "barks.json").read_text(encoding="utf-8"))
observers = barks["observers"]
narrator = json.loads((DATA / "narrator.json").read_text(encoding="utf-8"))
names = json.loads((DATA / "names.json").read_text(encoding="utf-8"))
anatomy = json.loads((DATA / "anatomy.json").read_text(encoding="utf-8"))
aftermath = json.loads((DATA / "aftermath.json").read_text(encoding="utf-8"))

# (section, key, source, label, help, min, max, step)  - step None = switch
PAGES = [
    ("Scene choice", [
        ("text", "How Rapport scores a pair. With Chemistry installed, Chemistry makes the decision and adds its "
                 "own bonuses on top of this score. Rapport never starts a scene by itself: without Chemistry, "
                 "scenes start only when you or another mod asks for one."),
        ("section", "Starting"),
        ("button", "Start now", "Rapport and the mods built on it wait until you leave Vault 111. If an "
         "alternate start mod means they never started, press this: they start now, in this save.",
         {"type": "CallGlobalFunction", "script": "Rapport:Core", "function": "StartNow", "params": []}),
        ("section", "The person in front of you"),
        ("hotkey", "RapportCycleOrientation", "Change their orientation", "Face someone and press it: straight, "
         "bi, gay, then back to their own. Kept in this save only; a new game starts from everyone's own. "
         "Romanceable companions stay open to you whatever you choose."),
        ("hotkey", "RapportCyclePersona", "Change their persona", "Face someone and press it: romantic, reticent, "
         "vulgar, mercantile, then back to their own. Their voice, face, moans and every mod built on Rapport "
         "follow it. Kept in this save only."),
        # Dudu 12-22: every mod gamepad friendly. MCM hotkeys cannot hold a pad button, so each key also has a
        # button: face them, open this menu, press it. ActorInFront reads the player's heading, not the screen.
        ("button", "Change their orientation now", "For a controller: face someone, open this menu and press it. "
         "Same as the key above.",
         {"type": "CallGlobalFunction", "script": "Rapport:Core", "function": "CycleOrientation", "params": []}),
        ("button", "Change their persona now", "For a controller: face someone, open this menu and press it. "
         "Same as the key above.",
         {"type": "CallGlobalFunction", "script": "Rapport:Core", "function": "CyclePersona", "params": []}),
        ("section", "The bar"),
        ("Scoring", "minimumScore", scoring, "Score needed (debug hotkeys)",
         "The score the best pair must reach before the debug hotkeys' 'start the best pair' trigger takes it. "
         "Chemistry has its own bar and ignores this one.", 0.0, 5.0, 0.05),
        ("section", "Who counts as a pair"),
        ("Scoring", "maxPairDistance", scoring, "Furthest apart", "Two people further apart than this (game units) "
         "are never paired.", 256, 4096, 64),
        ("Scoring", "proximity", scoring, "Closeness weight", "What standing close together is worth. It falls "
         "off with the square of distance.", 0.0, 3.0, 0.05),
        ("Scoring", "sharedFaction", scoring, "Same faction", "Bonus when both belong to a shared faction.",
         0.0, 2.0, 0.05),
        ("Scoring", "interior", scoring, "Indoors", "Bonus for being indoors.", 0.0, 2.0, 0.05),
        ("Scoring", "night", scoring, "Night", "Bonus at night.", 0.0, 2.0, 0.05),
        ("section", "Privacy"),
        ("Scoring", "observerRadius", scoring, "Onlooker radius", "Anyone within this distance of the pair "
         "counts as watching.", 300, 3000, 50),
        ("Scoring", "observerTolerance", scoring, "Free onlookers", "Onlookers who cost nothing. The crowd "
         "penalty starts after this many. Chemistry uses the same number.", 0, 10, 1),
        ("Scoring", "perObserver", scoring, "Crowd penalty", "Cost per onlooker past the free ones, before the "
         "curve below.", 0.0, 1.0, 0.05),
        ("Scoring", "observerFalloff", scoring, "Crowd curve", "How steeply the crowd penalty climbs: 1 is a "
         "straight line, higher punishes big crowds harder.", 1.0, 3.0, 0.1),
        ("Scoring", "playerNear", scoring, "Player watching", "Cost when the player is nearby. 0 by default: "
         "the player is not a factor.", 0.0, 2.0, 0.05),
        ("section", "Two at once"),
        # Dudu 12-20: 1 by default, a setting allows 2. Rapport.ini MaxConcurrentScenes does the same.
        ("Scoring", "scenesAtOnce", scoring, "NPC scenes at once", "1 or 2. With 2, a second pair may start while "
         "the first plays; it gets Rapport's faces, moans, aftermath and door/travel holds, but no scene stages, "
         "opening lines or private spot. Your own scenes always take the first slot.", 1, 2, 1),
        ("section", "How it ends"),
        # alasdairn 12-20 (yushino550's report): a scene stops holding its climax pose.
        ("Scoring", "climaxHoldSeconds", scoring, "Climax pose lasts (s)", "Once a scene Rapport runs reaches its "
         "climax pose, it ends this many seconds later. A scene that moves on from the climax to another pose "
         "carries on. 0 lets the animation end it.", 0.0, 120.0, 5.0),
    ]),
    # The debug triggers (R-23) as buttons, for a controller and for testers; the same ten are hotkeys in
    # keybinds.json. The hand-made Debug page was lost when this generator took config.json over.
    ("Debug", [
        ("text", "Scenes on demand, for testing. Forced skips the score, cooldowns and privacy; real obeys them and "
                 "says which one refused. Adults only either way. Face the one you mean, open this menu, press a "
                 "button. Each is also a hotkey (\"Rapport debug\" in MCM's hotkey list)."),
        ("section", "With the person you face"),
    ] + [("button", f"{label} - {kind.lower()}", help_,
          {"type": "CallGlobalFunction", "script": "Rapport:DebugTriggers", "function": f"{fn}{kind}", "params": []})
         for label, fn, help_ in (
             ("A scene with me", "SceneWithMe", "You and the person you face."),
             ("A scene for them", "SceneForThem", "The person you face and their best partner nearby."),
         ) for kind in ("Forced", "Real")] + [
        ("section", "The best pair nearby"),
    ] + [("button", f"{label} - {kind.lower()}", "The best-ranked pair of this kind nearby. The one you face is one "
          "of the two when they fit.",
          {"type": "CallGlobalFunction", "script": "Rapport:DebugTriggers", "function": f"Pair{fn}{kind}", "params": []})
         for label, fn in (("Woman and woman", "FF"), ("Woman and man", "FM"), ("Man and man", "MM"))
         for kind in ("Forced", "Real")]),
    ("Voices", [
        ("section", "Scene lines"),
        ("Barks", "enabled", barks, "Pair lines", "The two in a scene say something as it starts.", None, None, None),
        ("Barks", "responderDelaySeconds", barks, "Answer after (s)", "How long the second one waits before "
         "answering.", 1.0, 15.0, 0.5),
        ("section", "Bystanders"),
        ("Observers", "enabled", observers, "Bystander comments", "People who see or hear a scene turn their "
         "head and may comment.", None, None, None),
        ("Observers", "radius", observers, "Notice radius", "How far away a bystander can notice a scene.",
         200, 3000, 50),
        ("Observers", "hearRadius", observers, "Hearing radius", "Within this distance a bystander hears it "
         "through walls. Never more than the notice radius.", 0, 3000, 50),
        ("Observers", "chance", observers, "Chance to comment", "Each bystander who notices rolls once per "
         "scene.", 0.0, 1.0, 0.05),
        ("Observers", "startAfterSeconds", observers, "Start after (s)", "No comments in the first seconds of "
         "a scene.", 0, 120, 1),
        ("Observers", "gapSeconds", observers, "Gap between comments (s)", "So two bystanders never talk over "
         "each other.", 0, 60, 1),
        ("Observers", "cooldownSeconds", observers, "Per-person cooldown (s)", "How long before the same "
         "bystander comments again.", 0, 1800, 30),
    ]),
    ("Narrator", [
        ("text", "A line on the HUD saying who is about to have a scene and why, then the numbers behind it. "
                 "It covers every mod that uses Rapport, anywhere in the loaded area."),
        ("section", "Narrator"),
        ("Narrator", "enabled", narrator, "Narrator", "Show narration at all.", None, None, None),
        ("Narrator", "numbers", narrator, "Show the numbers", "A second line with the score, part by part.",
         None, None, None),
        ("section", "What to narrate"),
        ("Narrator", "sceneStarts", narrator, "A scene starts", "Who, and why now.", None, None, None),
        ("Narrator", "nearMisses", narrator, "Why nothing happened", "Now and then, a likely pair that was passed "
         "over and why. Rate-limited.", None, None, None),
        ("Narrator", "relationshipTurns", narrator, "Relationship turns", "A first time together, or a bond "
         "crossing a line: getting close, close, inseparable, fallen out.", None, None, None),
        ("Narrator", "bystanders", narrator, "Bystanders react", "Someone noticed, or heard.", None, None, None),
        ("Narrator", "addonLines", narrator, "Addon moments", "What a mod built on Rapport has to say in its own "
         "words: how a conversation went, and why.", None, None, None),
        ("section", "Names"),
        ("Names", "enabled", names, "Names for the nameless", "Someone with no name of their own - a settler, a "
         "drifter - gets one the first time a mod introduces them, and keeps it.", None, None, None),
        ("section", "History"),
        ("button", "Show recent narration", "The last entries, with the time in the world.",
         {"type": "CallGlobalFunction", "script": "Rapport:Narrator", "function": "ShowHistory", "params": []}),
        ("section", "Pacing"),
        ("Narrator", "nearMissCooldownSeconds", narrator, "Between 'why not' lines (s)", "At most one near miss "
         "this often, across all pairs.", 30, 1800, 30),
        ("Narrator", "pairMissCooldownSeconds", narrator, "Same pair again after (s)", "How long before the same "
         "two are narrated as a near miss again.", 60, 7200, 60),
    ]),
    # Owner 2026-09-29: the aftermath's length on the menu, 4 game hours by default.
    ("Aftermath", [
        ("text", "What a scene leaves on the people in it (needs Commonwealth Moisturizer). A new length applies "
                 "from the next scene; a mark already on someone keeps the time it was given."),
        ("section", "Length"),
        ("Aftermath", "hours", aftermath, "How long it stays (game hours)", "Game hours, so sleeping or waiting "
         "counts. 4 by default.", 1, 48, 1),
        # 0.2.27 (344fda9) added these two to config.json by hand; kept here so a rebuild keeps them.
        ("section", "Look"),
        ("Aftermath", "layers", aftermath, "Mark layers", "How many layers of each mark go on: 3 as shipped, 1 for "
         "a lighter look. Applies from the next scene.", 1, 3, 1),
        ("Aftermath", "sweat", {"sweat": True}, "Sweat", "Skin grows flushed and sweaty as a scene builds. Off: no "
         "sweat goes on (works without Moisturizer).", None, None, None),
    ]),
    # Anatomy's cbp.dll (fo4-anatomy): the owner's "one place" for face and body knobs, 2026-09-25.
    # Rapport sends these as 'RFAK'; with Anatomy not installed they do nothing.
    ("Bodies & faces", [
        ("text", "Anatomy's body and face work, set here. These reach Anatomy's plugin by message; without "
                 "Anatomy installed they change nothing."),
        ("section", "What it does"),
        ("Anatomy", "aim", anatomy, "Aim", "The penis finds the opening it is meant for.", None, None, None),
        ("Anatomy", "shape", anatomy, "Shape", "A slimmer shaft and a fuller head, per man.", None, None, None),
        ("Anatomy", "lipFit", anatomy, "Lips fit", "Lips close around what is between them.", None, None, None),
        ("Anatomy", "faceReaction", anatomy, "Face reacts during oral", "Brows, cheeks and nose react while "
         "something is in the mouth.", None, None, None),
        ("Anatomy", "deepFace", anatomy, "Deeper, stronger face", "The face moves toward its deep version as the "
         "penis goes deeper - in the mouth, the vagina or the anus.", None, None, None),
        ("section", "Tuning"),
        ("Anatomy", "lipClearance", anatomy, "Lip clearance", "Room left between the lips and the shaft.",
         0.0, 0.2, 0.01),
        ("Anatomy", "lipSpeed", anatomy, "Lip speed", "How fast the lips follow (1 = the default rate).",
         0.25, 3.0, 0.05),
        ("Anatomy", "shaftScale", anatomy, "Shaft thickness", "Below about 0.7 the aim's collision gets thin.",
         0.6, 1.2, 0.01),
        ("Anatomy", "headMin", anatomy, "Head size, smallest", "Each man's head size is chosen between these two.",
         1.0, 2.0, 0.05),
        ("Anatomy", "headMax", anatomy, "Head size, largest", "If this is below the smallest, the smallest is "
         "used for both.", 1.0, 2.0, 0.05),
        ("Anatomy", "reactScale", anatomy, "Face reaction strength", "0 turns the reaction off, 2 doubles it.",
         0.0, 2.0, 0.05),
        # Roadmap item 3 (owner, 2026-09-30): ONE switch for the whole sound override. Sent as 'RFAU',
        # and only to an Anatomy that says its mute hooked on this game (hello bit 10).
        ("section", "Sounds"),
        ("Anatomy", "soundOverride", anatomy, "Anatomy's sex sounds", "Anatomy mutes the animation packs' own "
         "sounds during scenes - their moans too - and makes the body sounds itself from what it measures; Rapport's own moans play only while this is on. "
         "Off: the packs sound as they always have.", None, None, None),
        # cityofinvid / alasdairn, Discord 10-25: Rapport's moans follow the Voice slider (kept at max for
        # Ivy) and carried through Vault 81. Rapport's own, never sent to Anatomy as knobs; Moans::Send.
        ("Anatomy", "moanVolume", anatomy, "Scene moan volume", "Rapport's moans, on top of the game's Voice "
         "slider: 1 as shipped, 0 silent, 2 double.", 0.0, 2.0, 0.05),
        ("Anatomy", "moanRange", anatomy, "Moans heard up to (units)", "They fade as you walk away and are "
         "silent beyond this. 1500 is about 21 metres.", 300.0, 6000.0, 100.0),
        # Anatomy Engine 1.2.30 (fo4-ocbpc a75a331) reads these two from this ini itself, every 2 s:
        # its slaps, wet and mouth sounds get the same controls as the moans (alasdairn, 10-25).
        ("Anatomy", "bodyVolume", anatomy, "Scene body sound volume", "Anatomy's slaps, wet and mouth sounds: "
         "1 as shipped, 0 silent, 2 double.", 0.0, 2.0, 0.05),
        ("Anatomy", "bodyRange", anatomy, "Body sounds heard up to (units)", "They fade as you walk away and are "
         "silent beyond this. 1500 is about 21 metres.", 300.0, 6000.0, 100.0),
    ]),
]


def mcm_id(key, kind):
    """MCM reads a setting's TYPE from the FIRST LETTER of its id.

    i = int, f = float, b = bool, s = string. A plain word registers as nothing,
    and MCM says so once per setting in MCM.log and then carries on -- which is
    why Rapport shipped a menu where 23 of its 28 settings never registered and
    nobody noticed. The other five registered by the accident of their first
    letter: sharedFaction, startAfterSeconds and sceneStarts as STRINGS and
    interior as an INT, all wrong, and bystanders as a bool -- the one setting
    in the menu that worked. Measured by MCM's own count: 1794 settings
    registered before the fix, 1817 after, 23 more.

    The C++ that reads the player's ini strips this prefix again, so a player who
    already changed a setting under the old bare key keeps their value.
    """
    return kind + key[0].upper() + key[1:]


def fmt(value):
    if isinstance(value, bool):
        return "1" if value else "0"
    if isinstance(value, int):
        return str(value)
    return f"{float(value):.6f}"


pages, ini = [], {}
for title, rows in PAGES:
    content = []
    for row in rows:
        if row[0] == "text":
            content.append({"type": "text", "text": row[1]})
            continue
        if row[0] == "section":
            content.append({"type": "section", "text": row[1]})
            continue
        if row[0] == "button":
            content.append({"type": "button", "text": row[1], "help": row[2], "action": row[3]})
            continue
        if row[0] == "hotkey":
            content.append({"id": row[1], "text": row[2], "type": "hotkey", "help": row[3]})
            continue
        section, key, source, label, help_, lo, hi, step = row
        if key not in source:
            raise SystemExit(f"{key} is not in the json it is supposed to come from - the menu would lie")
        value = source[key]
        if step is None:
            kind = "b"
        else:
            integral = all(isinstance(v, int) and not isinstance(v, bool) for v in (lo, hi, step)) and \
                isinstance(value, int)
            kind = "i" if integral else "f"
        # settings.ini is what REGISTERS a setting -- MCM types it from the ini KEY -- and a
        # control's id only points at one. So the ini key and the id must be the same typed
        # name. The first fix (56e1060) typed only the ids: MCM.log went on listing the same
        # 23 bare keys as unknown, and every control now pointed at a setting nobody had
        # registered.
        mid = mcm_id(key, kind)
        ini.setdefault(section, {})[mid] = fmt(value)
        if kind == "b":
            content.append({"type": "switcher", "id": f"{mid}:{section}",
                            "text": label, "help": help_,
                            "valueOptions": {"sourceType": "ModSettingBool"}})
            continue
        content.append({"type": "slider", "id": f"{mid}:{section}",
                        "text": label, "help": help_,
                        "valueOptions": {"min": lo, "max": hi, "step": step,
                                         "sourceType": "ModSettingInt" if kind == "i" else "ModSettingFloat"}})
    pages.append({"pageDisplayName": title, "content": content})

config = {"modName": "Rapport", "displayName": "Rapport", "minMcmVersion": 1,
          "pluginRequirements": ["Rapport.esp"], "pages": pages}

OUT.mkdir(parents=True, exist_ok=True)
(OUT / "config.json").write_text(json.dumps(config, indent=2) + "\n", encoding="utf-8")
lines = ["; GENERATED by scripts/build-mcm.py from scoring.json, barks.json, narrator.json, names.json, anatomy.json and aftermath.json - edit "
         "those, not this."]
for section, keys in ini.items():
    lines.append(f"[{section}]")
    lines += [f"{k}={v}" for k, v in keys.items()]
    lines.append("")
(OUT / "settings.ini").write_text("\n".join(lines), encoding="utf-8")
print(f"wrote {OUT / 'config.json'} and settings.ini: "
      f"{sum(len(k) for k in ini.values())} settings across {len(pages)} pages")
