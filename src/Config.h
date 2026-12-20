#pragma once

#include "Pairing.h"

namespace RP
{
	// Read once at startup from Data/F4SE/Plugins/Rapport.ini.
	// Nothing here is read again at runtime, so a tick never pays for I/O.
	struct Config
	{
		std::uint32_t tickSeconds{ 20 };        // scheduler cadence, clamped to [10, 30]
		std::uint32_t warmupSeconds{ 60 };      // silence after a load before the first tick
		float         frameBudgetMs{ 0.25f };   // budget for one main-thread slice
		float         scanRadius{ 4096.0f };    // units around the player
		std::uint32_t maxConcurrentScenes{ 1 };
		float         sceneSeconds{ 30.0f };


		// NOT a length. A scene runs for as long as the animation's author made it:
		// a position tree walks its own stages and exits through its own Finish
		// branch, and cutting that short is how a climax gets lost.
		//
		// This is the deadlock breaker, and it has to exist because AAF does not
		// end a scene that has no tree -- the duration it is given is ignored, and
		// the actors stay flagged busy until somebody calls StopScene. So a scene
		// that has run this long is not a long scene, it is a stuck one.
		// An EMERGENCY STOP, not a length. See Rapport.ini for the reasoning and the
		// measurement 600 is chosen against.
		float         maxSceneSeconds{ 600.0f };

		// How long one of OUR scenes may hold its climax pose before Rapport ends it
		// (alasdairn 12-20, yushino550's report: a staged sequence held its last stage,
		// the climax, for 4.5 minutes). The clock starts when an animation is a climax
		// one and restarts when the scene moves on to one that is not, so a tree that
		// climaxes mid-way and carries on is left alone. 0 = never, as before.
		// scoring.json "climaxHoldSeconds", MCM > Scene choice; re-read with the weights.
		float         climaxHoldSeconds{ 20.0f };

		// scoring.json "scenesAtOnce", MCM > Scene choice (Dudu 12-20: 1 by default, a setting
		// allows 2). Rapport.ini's MaxConcurrentScenes does the same; either one at 2 allows two.
		std::uint32_t scenesAtOnce{ 1 };
		[[nodiscard]] std::uint32_t ScenesAtOnce() const noexcept { return (std::max)(maxConcurrentScenes, scenesAtOnce); }

		// How long an actor AAF refused as busy is left out of the running. AAF's
		// busy flag outlives our request -- it is cleared by the scene ending, and
		// a scene we never started never ends -- so without this the scheduler
		// offers the same unusable person on every tick. One run burned four
		// consecutive ticks on Johnny Friendly that way.
		float         busyBackoffSeconds{ 300.0f };

		// How long the bridge must have been listening to AAF's scene events before
		// it is willing to call a busy flag STALE and take it off.
		//
		// A scene that started before we connected has an OnSceneInit we never saw,
		// so its actors look exactly like stale ones. This window is what separates
		// the two. 0 disables the release entirely and restores the old behaviour:
		// never touch a flag we did not set.
		float         staleFlagGraceSeconds{ 120.0f };

		// Freeze the face against EVERYTHING else while an expression is on.
		//
		// AAF's AddMFGBlock is the one lever never pulled. The fight is not with
		// the animation pack -- across the whole install there are ten mfgSet
		// references and the pack playing here has one -- it is with the ENGINE's
		// own facial idle, which writes the same morphs to blink, breathe and
		// talk. Two writers on one morph is the flicker.
		//
		// UNPROVEN, and the evidence cuts both ways: RemoveMFGBlock is known to
		// release a lock="true" morph (docs/FEATURES.md), which says block and
		// lock are the same mechanism -- and lock demonstrably did NOT win the
		// jaw. So this may do nothing. It is a switch rather than a decision.
		//
		// The cost if it DOES work: a blocked face cannot blink or talk for the
		// length of the scene. During sex that is arguably correct; it would be
		// wrong anywhere else, which is why the block goes on with the expression
		// and comes off with it.
		bool          blockAnimationFaces{ true };

		// R-22: faces and skin heat on AAF scenes Rapport did not start (the AAF menu's,
		// other mods'). Off leaves those faces to whatever else sets them; the aftermath
		// stays on regardless, because the takeover (A-11) switched off the listeners that
		// would otherwise have given those scenes theirs.
		bool          foreignFaces{ true };

		// How long after a scene an actor is left out of the running, in GAME
		// hours. This is the stand-in's policy, not the framework's: the ledger
		// records when a scene happened and takes no view on what is too soon.
		// Chemistry will own this number, and this one goes away with the
		// stand-in that reads it.
		float         cooldownHours{ 24.0f };

		// Drop an actor's record once nothing has happened to them for this many
		// GAME hours and they have no overlay standing. A long playthrough would
		// otherwise carry every settler who ever met anyone. 0 keeps everything.
		float         pruneHours{ 720.0f };

		// The way out. With this set, the next load takes every overlay Rapport
		// applied back off, clears every face it set, and empties the ledger --
		// then says so and reminds you to turn it off again. It exists because an
		// overlay this mod applied must never be something only this mod can
		// remove.
		bool          panicClear{ false };

		// The scenario the STAND-IN names. Rapport does not choose a scenario --
		// an addon does (A-24) -- and the scheduler's act-on-it branch is only
		// standing in for Chemistry until Chemistry exists. This setting, and the
		// stand-in that reads it, both go away with it. Empty runs a scene as a
		// single animation, as before.
		std::string   standInScenario{ "athome" };

		// How often the Papyrus bridge asks whether there is a scene to start.
		// Almost every ask returns nothing, so this is a doorbell, not a scan.
		float         pollSeconds{ 3.0f };

		// The free camera in the player's AAF scenes (FreeCam). On by default.
		bool          freeCamera{ true };

		// A load door waits for the AAF scenes in the player's cell to end (DoorHold). On by default.
		bool          holdDoors{ true };
		// Fast travel waits while an AAF scene runs where the player is, and a little after
		// (DoorHold's travel hold; Fo4-mcp 11-09: fast travel next to a scene crashed). On.
		bool          holdFastTravel{ true };
		// Seconds the door still waits after the scenes have ended: AAF's own teardown.
		float         doorSettleSeconds{ 1.0f };
		// A running scene whose member dies, goes down, fights or is pulled into the player's
		// conversation is asked to stop (SceneGuard). On by default.
		bool          guardScenes{ true };
		// Another mod's NPC-controlled scene of NPCs only follows Rapport's rules -- orientation
		// (R-27) and adults only -- or is asked to stop (owner, 11-09: "all mods that pair npcs
		// do it only using rapport"). On by default.
		bool          foreignScenesFollowRules{ true };

		// A pair more people can see than the crowd tolerance walks to a spot fewer can, before
		// the scene (Placement::PrivateSpot; owner go, 11-05). On by default.
		bool          privateSpots{ true };
		// How far, in units, that walk may go. AAF gives its walk walk_timeout seconds (10 as
		// shipped) before it starts the animation wherever they are.
		float         privateSpotReach{ 400.0f };

		// ---- the AAF watchdog ------------------------------------------------
		// How long AAF gets to come back on its own before Rapport restarts it.
		// A normal load has it answering within a couple of seconds; this is
		// generous on purpose, because restarting a framework that was merely slow
		// is worse than waiting.
		float         aafReviveGraceSeconds{ 60.0f };

		// Between restarts. The restart is asynchronous -- it ends in a call into a
		// Scaleform menu and the answer comes back whenever the SWF is ready -- so
		// asking again too soon proves nothing and risks interleaving two inits.
		float         aafReviveRetrySeconds{ 12.0f };

		// How many restarts before giving up and saying so. 0 turns the watchdog
		// off entirely.
		std::uint32_t aafReviveAttempts{ 3 };

		// True by default on purpose: a fresh install watches and reports, and
		// starts nothing until someone turns it on deliberately.
		// Ask AAF what it matches for each tag a stage tries, alongside trying it.
		// Doubles the AAF traffic during a scene, so it is a diagnosis rather than
		// a feature -- but while ChangePosition refuses everything, it is the only
		// thing that can tell our call apart from AAF's view of the actors.
		// Drive facial expressions at all.
		//
		// Every set Rapport ships locks its morphs -- jaw open at 100, brows and
		// cheeks at 100 -- and so does every one of the 131 sets the installed
		// packs ship. The engine's own facial idle writes those same morphs for
		// blinking, breathing and talking, and two writers on a locked morph
		// contend continuously even though Rapport applies a set only ten times in
		// a scene. Reported in game as the chin and eyes flickering.
		//
		// Turn it off to find out whether the flicker is ours: with faces off, a
		// glitch that remains is somebody else's.
		bool          driveFaces{ true };

		// Asks AAF, per stage, what it thinks it has for that stage's tags, and
		// once per stage the same question with no filter as a baseline.
		//
		// Off by default. The answer this once recorded -- "every tagged query came
		// back 0, so AAF's tag matching is what does not work" -- was RETRACTED on
		// 2026-09-22: the same questions asked through the `query` dev verb come
		// back non-zero for six tags of seven, so tag matching works and the 0s
		// were something about the old probe that nobody has identified.
		// ChangePosition, which those numbers were collected to explain, is gone.
		//
		// Kept rather than deleted because it is the only probe that can tell a
		// CONTENT gap from a matching failure on an install whose packs are not
		// this one's -- the female/female hole is exactly that shape. It costs one
		// or two of the eight per-poll orders on every stage, so it is opt-in.
		bool          diagnoseStageTags{ false };

		bool          dryRun{ true };
		bool          verbose{ false };

		// ---- the dev command channel ----------------------------------------
		// Both default OFF, and the second is deliberately a SEPARATE flag rather
		// than a level of the first: opening a channel that reports plugin state
		// and opening one that runs arbitrary console commands are different
		// decisions, and nobody should make the second by accident while making
		// the first.
		bool          devMailbox{ false };
		bool          devConsole{ false };

		[[nodiscard]] static Config& GetSingleton() noexcept;

		void Load();

		// Needs the data handler, so this runs when the game's data is ready —
		// never at plugin load, when no plugin is resolvable yet.
		void LoadRaces();
		void LoadScoring();

		[[nodiscard]] const PairWeights& Weights() const noexcept { return _weights; }

		[[nodiscard]] bool IsRaceAllowed(const RE::TESRace* a_race) const noexcept
		{
			return a_race && _allowedRaces.contains(a_race);
		}

		[[nodiscard]] std::size_t AllowedRaceCount() const noexcept { return _allowedRaces.size(); }

		// scoring.json "ambientQuests": quests whose aliases hold people as part of
		// ordinary life (a settlement, a finished quest's standing group), so they
		// never count as "a quest is directing this actor". By editor id.
		[[nodiscard]] bool IsAmbientQuest(std::string_view a_editorID) const
		{
			return !a_editorID.empty() && std::ranges::find(_ambientQuests, a_editorID) != _ambientQuests.end();
		}

		[[nodiscard]] static std::filesystem::path IniPath();
		[[nodiscard]] static std::filesystem::path RacesPath();
		[[nodiscard]] static std::filesystem::path ScoringPath();

	private:
		std::unordered_set<const RE::TESRace*> _allowedRaces;
		PairWeights                            _weights{};
		std::vector<std::string>               _ambientQuests;
	};
}
