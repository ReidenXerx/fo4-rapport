# Changelog

## 0.2.36 (2026-12-26)
- Mod-added voice types (America Rising 2's Enclave women, for one) now borrow a default voice for Overture's dialogue lines instead of showing only a subtitle.

## 0.2.35 (2026-12-22)
- Controller: every key is now also an MCM button. Face someone and use Scene choice > Change their orientation now / Change their persona now.
- The debug scene triggers are back as buttons on a Debug page in the MCM.

## 0.2.34 (2026-12-20)
- The manual's Controls page (Wiki Framework) now lists every key, the debug keys too, and what works on a controller.

## 0.2.33 (2026-12-20)
- Rapport can run two NPC scenes at once: MCM > Scene choice > NPC scenes at once, or MaxConcurrentScenes in Rapport.ini. One stays the default.

## 0.2.32 (2026-12-20)
- A scene Rapport runs now ends 20 s after it reaches its climax pose, instead of holding the pose until the animation ends. A scene that moves on from the climax carries on. MCM > Scene choice > Climax pose lasts; 0 restores the old behaviour.

## 0.2.31 (2026-12-03)
- An in-game manual for Wiki Framework (F1): what Rapport does, its keys, every setting with your current values, and compatibility. Without Wiki Framework it does nothing.

## 0.2.30 (2026-11-22)

- After a scene, the wardrobe no longer puts a character's skin back on as clothing, which took off their body outfit (mods that give the player or companions their own skin, like Unique Player).
- It also never puts an item back if anything the character wore before the scene sits in one of its slots.

## 0.2.29 (2026-11-17)

- Any AAF scene with a child among its actors is stopped as it begins, whoever started it: another mod, the AAF menu or the player. No setting turns this off.

## 0.2.28 (2026-11-15)

- The installer no longer stops when AAF, LooksMenu or Anatomy is installed but not yet ticked, as happens mid-way through a collection install.

## 0.2.27 (2026-11-12)

- Fast travel waits while an AAF scene runs nearby, and briefly after it ends, instead of crashing. Opening the Pip-Boy there wraps the scene up; HoldFastTravel = 0 in Rapport.ini turns it off.
- New MCM options (Aftermath): turn sweat off, and set how many layers each mark gets (1-3).

## 0.2.26 (2026-11-09)

- Sex scenes other mods start between NPCs now follow Rapport's rules: nobody is paired against their orientation, and never a child. A scene that breaks them stops as it begins.
- ForeignScenesFollowRules = 0 in Rapport.ini turns it off.

## 0.2.25 (2026-11-08)

- Private spots: when a crowd can see them, a pair walks to a nearby spot out of sight before their scene. Scenes at home and between raiders still play where they are.
- PrivateSpots = 0 in Rapport.ini turns it off; PrivateSpotReach sets how far they may walk (400 by default).

## 0.2.24 (2026-11-05)

- A scene stops when one of its actors dies, is knocked down, starts fighting, or gets pulled into your conversation.
- Walking up to a load door ends the scenes nearby early, so the door rarely makes you wait.
- Actors are dressed again after their scene: shy ones at once, the rest within a minute or so.
- Fixed faces, overlays and scene stops that were sometimes lost on their way to AAF.

## 0.2.23 (2026-10-28)

- Doors wait a few seconds for a nearby scene to end instead of crashing. Walk away or open the Pip-Boy to cancel; HoldDoors = 0 in Rapport.ini turns it off.

## 0.2.22 (2026-10-25)

- New MCM settings (Bodies & faces > Sounds): scene moan volume, on top of the game's Voice slider, and how far away moans carry (about 21 m by default, silent beyond).
- The same two for Anatomy's body sounds (slaps, wet and mouth sounds), with Anatomy Engine 1.2.30.
- Rapport no longer switches off Papyrus logging that you turned on yourself.

## 0.2.21 (2026-10-25)

- Fixed "nobody in front of you" from Rapport's and Overture's debug keys on some games while someone stood right there.

## 0.2.20 (2026-10-10)

- Strap-on and toy scenes are no longer silent: when the Anatomy Engine measures no body contact, the animation pack's own moans play instead of being muted.

## 0.2.19 (2026-10-08)

- Servitrons join autonomy: paired by the abdomen they wear (woman or man), never with none, and open to anyone.

## 0.2.18 (2026-10-08)

- Servitrons speak Overture's lines in a human voice for now: a woman's with the female abdomen, a man's with the male one.

## 0.2.17 (2026-10-08)

- Servitron support: a Servitron has no working mouth, so the scenes Rapport picks never use hers (no kissing or oral on her side); she can still receive, and use her hands and body.

## 0.2.16 (2026-10-07)

- Free camera now works: it takes over AAF's own scene fly-cam and turns on from first person too (in 0.2.14 it could stay off).
- Commonwealth Camera's Camera Lag is incompatible with the free camera: turn it off, or the mouse cannot turn the camera.
- A yes from someone you are talking to is no longer refused because a greeting scene still holds them.

## 0.2.14 (2026-10-07)

- New: a free camera in every AAF scene you are in, on at the first animation; when the scene ends you get your previous first- or third-person view back. FreeCamera = 0 in Rapport.ini turns it off.

## 0.2.13 (2026-10-07)

- Pausing or photo mode no longer counts toward a scene's time, so a long photo session can't end a scene early.
- Bystanders react once the scene begins, not while the pair is still walking over.
- Climax positions get the climax face even without a climax tag; gentle scenes skip spanking and bondage positions.

## 0.2.12 (2026-10-05)

- Faces no longer start on the calm waiting look when the scene opens straight into sex: they begin at the act's own face.

## 0.2.11 (2026-10-05)

- Aftermath now lands after PenisToEither, StrapOnToEither, handjob, footjob, titjob and rimming positions.
- Children and creatures in other mods' scenes get no moans.
- The climax face waits for the climax animation instead of a timer; bound, gagged and strangled positions count as rough.

## 0.2.10 (2026-10-05)

- Faces and aftermath recognise more acts in any AAF scene: fisting, toys, footjobs, titjobs, spanking, missionary/cowgirl and more.
- A scene you step through by hand leaves the waiting face as soon as it moves on.

## 0.2.9 (2026-10-04)

- Sweat looks like damp skin instead of pale specks, and fades out before the neck and wrists.

## 0.2.8 (2026-10-04)

- Sweat no longer leaves faint patches on the skin around the droplets.

## 0.2.7 (2026-10-04)

- Sweat follows the scene's light: it no longer glows in the dark.

## 0.2.6 (2026-10-02)

Released together with the Anatomy Engine 1.2.3.

- **Our faces win.** With the Anatomy Engine 1.2.3, the face Rapport holds during a scene beats the
  animation's and any other mod's: its own blink, and the mouth goes to lip sync only while one of
  Rapport's lines is actually playing, then straight back to the face. A moan line from another mod
  that Rapport silenced no longer moves the lips.
- **Anatomy and the Anatomy Engine are required** (owner). The installer refuses to run without
  `Anatomy.esp`, and if the engine's `cbp.dll` does not start, Rapport tells you in a message box once
  a session and in `Rapport.log`. Rapport's faces, moans and body sounds all run through them.
- **Sweat shows at last.** Rapport's three sweat overlays never loaded: LooksMenu only reads overlay
  templates from a folder named after the plugin file (`F4EE\Overlays\Rapport.esp\`), and Rapport's
  was named `Rapport`. The templates also said "both sexes" in a way LooksMenu reads as women only;
  there is now one per sex. Found by the Complexion bud in LooksMenu's own source. An old
  `F4EE\Overlays\Rapport\` folder from earlier versions is ignored and can be deleted.
- **Only our sounds while "Anatomy's sex sounds" is on.** Mods that make AAF actors *say* moans as
  dialogue during scenes (AAF topicData: UAP Moans, Atomic Lust's voices) played on top of Rapport's
  moans, because Anatomy's mute covers only the animations' own sound events. Rapport now reads every
  topicData file AAF loads and silences that dialogue while the switch is on; turn it off and they
  play as before. The base game's, its DLCs' and our own dialogue are never touched. (Sounds other
  mods play from scripts are the Anatomy Engine's side.)

## 0.2.5 (2026-09-30)

- **No more holstered pistols during sex.** With Visible Favorites installed, the weapon it shows on
  someone's hip or back stayed on through every AAF scene: the mod draws it straight onto the
  skeleton, not as clothing, so AAF's undressing never reached it. Rapport now hides those displays on
  everyone in an AAF scene, its own or any other mod's, and puts back exactly what it hid when the
  scene ends. Without Visible Favorites nothing changes.
- **Scene moans of our own, for both partners.** 443 voiced takes, by sex and persona (romantic,
  reticent, vulgar, mercantile each sound like themselves), in six kinds: a breath, short, medium and
  long moans, a gasp on a hard thrust, and the climax. Their length follows the stroke tempo Anatomy
  measures (faster strokes, shorter moans); anal and rough or BDSM scenes give the one receiving a
  painful-pleasure set; a full mouth makes no sound; every playback varies its pitch and loudness a
  little. The climax plays on a position tagged for one, and now also on the 66 positions here that
  only play in a tree's Climax or Orgasm branch. Played through Anatomy (its sound override).
- **A switch for Anatomy's sex sounds** (MCM, Bodies & faces, Sounds; ON by default). On, Anatomy
  mutes the animation packs' own sounds during scenes and Rapport's moans and Anatomy's body sounds
  play instead. It needs an Anatomy build that offers it; with an older one the switch does nothing.
- **Nobody is left naked after a broken scene.** AAF puts clothes back only when a scene ends
  properly. Rapport now notes what each actor wears going into any AAF scene, keeps it in the save,
  and puts back whatever is still missing once AAF lets go of them - after an AAF restart, a scene
  that never ended, or a save made mid-scene. Never over anything they wear now, never an item they
  no longer carry, and AAF's own redress always goes first.
- **Rapport alone starts no scene.** Without Chemistry, scenes start only when you or another mod
  asks. The stand-in that started scenes by itself without Chemistry is gone (0.2.4 players: set
  `DryRun = 1` in `Rapport.ini` for the same).
- **Same-sex pairs prefer their own animations.** When no m/m or f/f tree fits, AAF's free pick now
  skips F/M positions if a matching m/m (or f/f) one exists; when none does, AAF picks from
  everything as before, so a scene is never empty.
- **Change someone's orientation or persona in game.** Two MCM hotkeys (Scene choice, "The person
  in front of you"; unbound until you bind them): face anyone and press. Orientation goes straight,
  bi, gay, then back to their own; persona goes romantic, reticent, vulgar, mercantile, then back
  to their own. A notification names the result. The choice is kept in that save only - a new
  game starts from everyone's own - and wins over the hash and over personas.json. Romanceable
  companions stay open to you whatever you choose. Their voice, face and moans follow the new
  persona, and so do Chemistry and Overture: both read it live (checked with each, 2026-10-01).
- **Every feature is on by default**: the Narrator's "why nothing happened", "relationship turns"
  and "bystanders react" now start on, like everything else.
- The debug trigger "nobody in front of you" now writes why to `Rapport.log`: the nearest actors,
  their distance and angle, and what ruled each out.

## 0.2.4 (2026-09-30)

- **Aftermath lasts 4 game hours by default** (it was 12), and its length is now on the MCM: a new
  Aftermath page, 1 to 48 game hours. A new length applies from the next scene.

## 0.2.3 (2026-09-27)

- **One DLL for the old-gen game and the Anniversary Edition.** Rapport now runs on Fallout 4
  1.10.163 (F4SE 0.6.23) and on the Anniversary Edition 1.11.x (F4SE 0.7.9), through
  [Runtime Database](https://www.nexusmods.com/fallout4/mods/108394). **Runtime Database is now
  required on both**: without its `f4rd-runtime.bin`, Rapport cannot find the game's code and the
  game stops at launch. Every class Rapport reads is checked once per session before it is used;
  if one does not match, Rapport turns itself off for that session and `Rapport.log` names it. Tested on
  AE 1.11.240; on 1.10.163 it awaits your reports; next-gen 1.10.984 is untested.
- **The day's rest after a scene can no longer be skipped.** When the game clock stepped back,
  the gap since a pair's last scene came out negative and read as
  "rested", so the same two could start again at once. A negative gap now counts as "just now",
  and `Rapport.log` notes the clock stepping back.
- **Rapport_Moisturizer.esp is a light plugin** and no longer takes a load-order slot. Rapport.esp
  stays a regular plugin: its dialogue and voice files need ids a light plugin cannot hold.

## 0.2.2 (2026-09-26)

- **Nothing starts during the game's opening.** From character creation through pre-war
  Sanctuary and Vault 111, nobody is a candidate and no scene starts, for any mod built on
  Rapport. It all begins when you step out of the vault. Alternate starts that skip the opening
  are unaffected, and so is MS Skip Prewar Sanctuary: it drops you in the vault, and scenes
  begin when you leave it. This fixes the report of frozen Vault 111 dwellers pairing up.
- **Nobody unconscious, restrained, bleeding out or frozen is paired**, and a scene is never
  started with them, whoever asks.
- **Start now.** If an unusual alternate start means nothing ever started, the "Start now" button
  on the first MCM page (Rapport's, Chemistry's or Overture's) starts everything in that save.

**For addon authors:** `Rapport:Core.ApiVersion()` is 202. New: `OpeningRunning()` (True while
the game's opening holds everything back) and `StartStoryNow()` (the player's "start now", kept
in the save). `RequestScene` refuses during the opening, and refuses anyone unconscious,
restrained or bleeding out.

## 0.2.1 (2026-09-25)

- **Scenes don't start inside the furniture.** Before one of Rapport's scenes starts, Rapport
  checks the spot AAF would use. If a table, a shelf or clutter is in the way, it finds a clear,
  level spot on the floor that the actors can walk to, within a few steps, and hands AAF that spot
  instead. In a cramped room with nothing fully clear, it picks the spot with the least in the way.
  Scenes on furniture (beds, chairs) are left to AAF, and so are scenes you start from the AAF menu.
  Every decision is one line in `Rapport.log`.
- **Faces that live** (with Anatomy installed). Everything below plays through Anatomy's plugin;
  without it, the faces are the same as before.
  - They look into each other's eyes: 4 to 7 seconds at a time, more often as it builds. The look
    at the moment of climax is long, and there are eye rolls at the peaks.
  - The face changes with the look: pleading, a smirk, a shy half-smile, a knowing smile, by the
    kind of person they are.
  - How deep it goes shows in the face, differently for each person: a romantic melts, a vulgar
    one narrows her eyes on him, a reticent one winces and hides it, and men grimace.
  - A face no longer holds still for minutes: every 15-30 seconds it drifts to a sibling (eyes
    shut in bliss, a bitten lip, a gasp) and back.
- **Anatomy's settings in Rapport's MCM.** A new "Bodies & faces" page holds Anatomy's switches
  and sliders (aim, shape, lip fit, the face's reactions, head size), so face and body settings
  live in one place. Rapport passes them to Anatomy's plugin. Without Anatomy the page does
  nothing.
- **Addon settings read reliably.** MCM's own settings store sometimes answered as if a mod's
  settings file were missing, so an addon ran on its built-in numbers (Overture with scenes
  switched off). Rapport now reads MCM settings from the files, and addons read theirs through it:
  `Core.ModSettingFloat`, `ModSettingInt` and `ModSettingBool`.
- **Dialogue in a borrowed voice.** When an addon's conversation line (Overture's) has no
  recording in the speaker's own voice, a named NPC like Mayor McDonough used to answer in
  subtitles only. Now the line is looked up again in the closest voice that addon did record,
  chosen by the same voice fingerprints as the barks (the Mayor gets MaleRough). This only
  happens for the addon's own lines, and only when the file is missing. The game's lines and
  every other mod's lines are left alone. Voices that must stay silent (children, robots,
  creatures) still do.
- **Sexual orientation.** Every NPC is straight, bi or gay. Seven in ten are straight, two in
  ten bi and one in ten gay, and the same person is always the same, on every machine and
  every save. Rapport never pairs two people who would not want each other. There's no
  bond that bends this. The companions you can romance are open to you whatever your sex,
  just as in the base game, and have an orientation of their own toward everyone else. A
  character's orientation can be set by hand in `personas.json`
  (`"orientation": "straight" | "bi" | "gay"`, `"playersexual": true`). Scenes started from
  the AAF menu are never refused over it. A scene another mod asks Rapport for is: the
  request is refused, and `LastRefusal()` says who would not want whom. Addons read it
  through `OrientationOf` and `Attracted`.

- **Names for the nameless.** The first time a mod built on Rapport introduces someone who
  has no name of their own (a Settler, a Drifter, a Diamond City Resident), they get a first
  name and a surname. The same person always gets the same name, and it survives saves. People
  with real names keep them, and so does anyone who has ever been your companion. Rapport tells
  a name from a label by counting records, and writes what it decided to `Rapport-labels.txt`
  next to its log. If it gets one wrong for your load order, list the name under `"keep"` or
  `"label"` in `names.json`. There's a switch in MCM; `names.json` can also replace the name
  lists.
- **The Narrator says "you".** Lines about your own moments say "you and Dottie", never your
  name in the third person.
- **The Narrator speaks for addons too.** A mod can now narrate its own moments in its own
  words ("addon moments", on by default, a switch in MCM). Overture uses it to say how a
  conversation went, and why.
- **Scenes with the player.** The player never speaks a scene line: they have no persona, and
  their side stays their own. The NPC still says theirs. A scene the player asked for is narrated
  in the NPC's voice. If it fails after it was accepted, the Narrator says so instead of leaving a
  yes hanging. And a mod can hold the one scene slot for the player's own request, so autonomy
  can't take it in the moment between the yes and the scene.
- **Lovers.** A mod can declare two people lovers (Overture does, for you and the NPC). They're
  kept in your save, a death ends it, and so does falling out.
- **Fixes.**
  - The MCM menu never saved anything: MCM rejected every setting because its name lacked a
    type letter. Every setting now registers and keeps its value.
  - A body morph AAF sometimes leaves behind after a scene (it keeps body mods away from
    that NPC) is now removed from everyone Rapport had in a scene. If AAF's morph was all
    they had, body mods give them their body again after the next save and load. Rapport
    never rebuilds a body itself.
  - Right after a load, Rapport no longer offers pairs or counts onlookers from the place
    you just left.
  - After AAF refused a scene, Rapport lost track of every scene that followed, until the next
    load. They played, but wrote no bond and no history, and the slot looked busy for thirteen
    minutes at a time. The refused request is now dropped at once.
  - An NPC who had just started talking to you, or to someone else, could be picked for a scene
    in the seconds between Rapport's scan and the request. Rapport now checks again at the moment
    it asks.
  - Your own scene history no longer ages out of the save after a month without a scene.
  - Pausing the game mid-scene, for example in a photo mode like ScreenArcherMenu, could make
    Rapport decide its scene had stopped responding once you unpaused, and end it. Time spent
    paused no longer counts, and Rapport says once in its log that the game is paused.
  - A face or a glance from the place you just left can no longer land on someone after a load.

**For addon authors:** `Rapport:Core.ApiVersion()` is 201. New: `NarrateLine` (your own
narrator line, with `{first}` and `{second}` for the names), `Introduce` (names a nameless
NPC, returns the name), `ObserversNear` (how many people could see an actor),
`ReservePlayerScene` and `PlayerHoldsSlot` (the player's priority lane), and `SetLovers` /
`AreLovers` / `LoverOf` / `LoverCount` / `LoverAt` (lovers by your mod's word, kept apart from the
engine's spouses), and the
bridge's `OnPlayerSceneRecorded` event (a scene with the player has ended and been recorded).
`NarrateLine` fills `{they}`, `{them}` and `{their}` for you, in any casing. Check for 201 before calling them: Rapport 0.2.0 doesn't have them. `RequestScene` now also refuses a pair where someone is dead, not loaded, in an ambient conversation or talking to the player (the player's own request excepted), and a pause never refuses a pair with the player in it.

## 0.2.0

**People have relationships now, NPCs talk, and you can see why things happen.**

- **Voiced scenes.** The two in a scene say something as it starts, in one of four personas
  (mercantile, romantic, vulgar, reticent) and in the voice their character already uses.
  211 lines across 32 voice types. NPCs with unique voices borrow the closest voice we
  recorded, matched by voice fingerprint.
- **Bystanders react.** People nearby turn their heads. If they can see it, or hear it
  through a wall, they may comment.
- **Relationships.** Every pair who has interacted has a bond from -1 to +1. It starts from
  the game's own relationships (spouses, family, friends, co-workers), and each scene
  together raises it. It is kept in your save, and a death clears it. Blood relatives and
  partners are recorded, and so is an affair when someone who is spoken for strays.
- **Personas and faithfulness.** Every NPC has a persona and a faithfulness, fixed per NPC
  and stable across load orders. `personas.json` can pin a persona by hand. Ivy is vulgar.
- **The Narrator (optional, on by default).** A HUD line saying who is about to have a scene
  and why, then the score part by part. In MCM you can also turn on near misses,
  relationship turns and bystanders, and read the recent history.
- **MCM menu.** Scene choice, voices and the Narrator. Changes apply within 20 seconds.
  MCM stays optional.
- **Only your part of the world.** Nobody in a cell you have left is scored, counted as a
  witness, or started in a scene the game is no longer running. Only people count as
  onlookers: brahmin and turrets no longer do. Settlement life (WorkshopParent and the
  Sanctuary group) no longer keeps settlers out of scenes.
- **Fixes.**
  - A save loaded mid-scene no longer blocks every later request.
  - No AAF call is made during a loading screen, which crashed Scaleform.

**Saves:** 0.1.x saves load fine; their pair history starts with a bond of 0. A save made
on 0.2.0 loaded with 0.1.x loses the relationship table, so don't downgrade.

**For addon authors:** see `docs/relationship-api.md`. There is `Rapport:Core.ApiVersion()`
(this release is 200), `Rapport:Relations.BondBetween` / `AddBondBetween`, and
`NarrateBonus` / `NarrateNearMiss` so the Narrator can explain your mod's decisions too.

## 0.1.1

**Diagnostics were shipping enabled. They are off now.**

`debug.json` ships with `active: "debug"` because that is the right default on a
development machine, and the release packaging copied the config folder verbatim — so
the 0.1.0 archive carried it. That profile turns on **Papyrus tracing**, which slows the
script engine, and writes to your `Fallout4Custom.ini`.

If you installed 0.1.0, updating fixes it. Nothing you need to do by hand; the config is
replaced with `active: "off"`.

Packaging now forces the shipped copy to `off` and **reads it back**, refusing to build a
release that would ship diagnostics on — and checks the file has no byte-order mark,
because the first version of that fix added one and a BOM is not JSON to the plugin's
parser.

No gameplay changes.

## 0.1.0

First release.
