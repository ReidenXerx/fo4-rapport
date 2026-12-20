#pragma once

#include "ActiveClock.h"
#include "NamedLock.h"
#include "Orders.h"

namespace RP
{
	// The join between the native scheduler and the one Papyrus script.
	//
	// Papyrus calls in; the plugin never calls out. Dispatching into the VM from
	// here crashed the game twice inside DispatchMethodCallImpl: F4SE tasks run on
	// a BSJobs job thread, and the VM packs call arguments through the per-thread
	// scrap heap. The scheduler therefore leaves a request on the counter and the
	// bridge collects it, which keeps every VM operation on the VM's own thread.
	//
	// The cost is one native call every PollSeconds that almost always returns 0.
	// That is not the polling the design rules out: no actor is touched, nothing
	// is enumerated, and the scheduler still does all the work natively.
	class PapyrusLink
	{
	public:
		[[nodiscard]] static PapyrusLink& GetSingleton() noexcept;

		static bool RegisterNatives(RE::BSScript::IVirtualMachine* a_vm);

		void OnDataReady();

		[[nodiscard]] bool Ready() const noexcept { return _bridgeReady.load(); }
		[[nodiscard]] bool Busy() const noexcept { return _sceneInFlight.load(); }
		// What an addon asks (Core.Busy): no slot left for one more scene. With
		// MaxConcurrentScenes 1 (the default) this is Busy() exactly.
		[[nodiscard]] bool SlotsFull() const;

		// Autonomy held off, so a hand-made request can actually get the slot.
		// Chemistry re-fills it within seconds of a scene ending, which makes a
		// deliberate test lose a race it never knew it was in.
		void SetAutonomyPaused(bool a_paused) noexcept { _autonomyPaused.store(a_paused); }
		[[nodiscard]] bool AutonomyPaused() const noexcept { return _autonomyPaused.load(); }

		// The player's priority lane (owner, 2026-09-23, Overture O-16: "a player's own
		// request outranks Chemistry"). Holds the one scene slot for the PLAYER and
		// a_with for a_seconds (at most 120; 0 or less lets go). While it holds, the
		// request funnel refuses every other pair -- addons and Rapport's own
		// autonomy alike; the held pair's own request clears it. A running scene is
		// never cut short. Letting go (0, negative or NaN seconds) only releases a
		// hold made for a_with: one conversation must not free another's. One hold at
		// a time: a hold for someone else replaces it, logged. The player cannot be
		// a_with.
		void ReservePlayerScene(std::uint32_t a_with, float a_seconds);
		// Empty if the door is open to this pair, else why not. Clears the hold once
		// it has expired.
		[[nodiscard]] std::string HeldFrom(std::uint32_t a_first, std::uint32_t a_second);
		// Is a live hold in place? For autonomy to skip a pass it could only lose.
		[[nodiscard]] bool PlayerHoldsSlot();
		// The held pair's request was accepted: the lane has done its job. Only
		// that pair clears it.
		void ClearReservation(std::uint32_t a_first, std::uint32_t a_second);

		// Leaves a request for the bridge to collect. False when one is already
		// outstanding or the bridge is not listening.
		// a_scenario is the addon's choice of story, or empty for a single
		// animation. Rapport does not pick one: the framework executes a scenario,
		// it does not decide that there should be one.
		// a_bypassHold: the dev command channel only. Everything else -- addons and
		// Rapport's own stand-in alike -- is refused while the player's hold names
		// another pair (microscope 2026-09-23: the stand-in used to walk round it).
		// a_why, when given, receives the refusal in words ("Drifter (33008AF6) is in
		// the middle of a conversation"); the debug triggers put it on the HUD.
		bool RequestScene(
			RE::Actor* a_first, RE::Actor* a_second, float a_duration, std::string_view a_scenario,
			bool a_bypassHold = false, std::string* a_why = nullptr);

		// Why the last request was turned down, in words; empty after one was taken.
		// For an addon that got a plain false and wants to say why -- Chemistry's
		// Decide now. Last-writer-wins: the door is shared, so it is the most recent
		// refusal, which for a caller reading it straight after its own is its own.
		[[nodiscard]] std::string LastRefusal() const;
		void                      NoteRefusal(std::string a_why);

		// The exclusion for an unconstrained start of the scene in flight (R-25), or
		// empty to leave AAF's settings alone. Scenarios::ExcludeTagsFor decides.
		[[nodiscard]] std::string SceneExcludeTags(std::string_view a_given);
		// What that start asks AAF for (a tree-less scenario's acts), or empty.
		[[nodiscard]] std::string SceneIncludeTags();

		// ---- called from Papyrus ----
		std::int32_t TakeRequest();

		// The plugin is the only part of this mod that reliably starts fresh every
		// session, so it owns the answer to "have we introduced ourselves yet?".
		// The script cannot answer it: its variables persist in the save.
		[[nodiscard]] bool NeedsHandshake() const noexcept { return !_bridgeReady.load(); }

		// A game LOAD is a new lifetime for the Papyrus half even though the plugin
		// keeps running, so the bridge must introduce itself again. Its arrays come
		// back from the save -- sometimes as None, when a struct has changed shape
		// since that save was written -- and only Connect() re-creates them.
		//
		// Before this, the plugin stayed "ready" across a load, Connect never
		// re-ran, and _inFlight was None: "Cannot add elements to a None array",
		// silently, with the request simply never starting.
		void RequireHandshake();
		[[nodiscard]] std::int32_t TakenFirstID() const noexcept { return _takenFirst; }
		[[nodiscard]] std::int32_t TakenSecondID() const noexcept { return _takenSecond; }
		[[nodiscard]] float        TakenDuration() const noexcept { return _takenDuration; }

		// Belt and braces: if the bridge stops answering, nothing else would ever
		// clear the in-flight flag.
		// Takes no length: it uses the duration of the scene ACTUALLY in flight.
		//
		// It used to be handed Config::sceneSeconds, which is the default length
		// for a plain scene and has nothing to do with a scenario's. With the
		// default of 30 that made the limit 210s, and athome asks for 285 -- so
		// every scenario scene was released mid-play, without fail, and then its
		// real ending arrived to find someone else in flight.
		void CheckWatchdog();

		// Give up on the scene in flight: forget the request, end the scenario,
		// take the faces off and hand both actors back to AAF. False when there
		// was nothing in flight, which is how the medic knows whether it actually
		// healed something or merely re-armed a clock.
		bool AbandonInFlight(std::string_view a_why);
		// The request in flight, 0 for none: the bridge's own list is reconciled
		// against it every poll.
		[[nodiscard]] std::int32_t InFlightRequest();

		// kPreLoadGame: the world this session's scene and orders belong to is being
		// left. Forget them - state only, nothing is sent to AAF.
		void OnGameLoading();

		// An addon says this request is an affair (one of them is partnered
		// elsewhere). Held until the scene STARTS; dropped with the request.
		void StageAffair(std::uint32_t a_first, std::uint32_t a_second);

		// AAF refused the scene we asked for. Fails the request in flight instead
		// of leaving it to time out thirteen minutes later. False when there was
		// nothing in flight for the refusal to be about.
		bool RefusedOurScene(std::string_view a_why);
		[[nodiscard]] std::uint32_t SilentTicks() const noexcept { return _silentTicks.load(); }
		[[nodiscard]] std::uint32_t Heals() const noexcept { return _heals.load(); }

		// The request whose scene has run for as long as we asked, or 0. AAF does
		// not enforce the duration it is given, so somebody has to, and the clock
		// belongs here: the bridge has exactly ONE timer that is known to work --
		// its poll -- and every attempt to add a second one killed the function
		// that started it. 17 polls, then the poll that called StartTimer with a
		// second id, then nothing.
		[[nodiscard]] std::int32_t SceneToStop();

		// Papyrus has asked AAF to stop it; do not ask again every three seconds.
		void NoteStopAsked();
		// Every animation our scene plays: is it a climax one? (Config::climaxHoldSeconds)
		void NoteOwnClimax(bool a_climax);

		// ---- THE SECOND SCENE (MaxConcurrentScenes 2; Dudu 12-20: "start from a and test") ----
		// A second NPC pair while the first scene runs, on the lighter path: AAF starts it with
		// the meta "Rapport,second", which the bridge never takes for its own request, so it is
		// dressed as any other mod's scene (ForeignScenes: faces, moans, aftermath, door and
		// travel holds). The plugin keeps only the slot: who, since when, and when to stop it.
		// No scenario stages, opening lines, Narrator line or private spot for it.
		std::int32_t TakeSecondRequest();                  // the bridge, on a poll that took no first request
		[[nodiscard]] std::int32_t SecondFirstID() const;
		[[nodiscard]] std::int32_t SecondSecondID() const;
		[[nodiscard]] float        SecondDuration() const;
		[[nodiscard]] std::string  SecondPosition() const;   // a tree for its scenario, or ""
		[[nodiscard]] std::string  SecondExcludeTags(std::string_view a_given) const;
		void SecondStarted(const std::vector<std::uint32_t>& a_actors);
		void SecondFailed(std::int32_t a_request, std::string_view a_why);
		void SecondRefused(std::string_view a_why);         // AAF's refusal carrying our second meta
		void SceneEndedActors(const std::vector<std::uint32_t>& a_actors);   // an OnSceneEnd carrying our second meta
		void PumpSecond();                                  // the poll: stop it, or give up on it
		[[nodiscard]] std::pair<std::uint32_t, std::uint32_t> SecondPair() const;

		// Every AAF event the bridge receives is counted here. The point is not the
		// count: it is that "no AAF event has EVER arrived" becomes a fact the log
		// states out loud, instead of an absence nobody notices. A whole night was
		// spent diagnosing three different bugs out of one silence, because a scene
		// that worked and a scene that never started produced identical logs.
		void NoteEvent(std::string_view a_name);

		// Counted on every poll. A frozen count means the bridge stopped asking --
		// which looks exactly like "the framework decided to do nothing", and this
		// run could not tell those apart.
		// A poll clears the silence AT ONCE, not at the next twenty-second tick: the
		// medic reads it every ten seconds, and a count left over from a pause told it
		// the bridge was still dead after it had come back (2026-09-25, SAM's photo mode).
		void NotePump()
		{
			_pumps.fetch_add(1);
			_silentTicks.store(0);
		}

		// WHERE the poll was, and whether anything else on a Papyrus clock still runs
		// (2026-09-25: the poll and the medic both went quiet mid-scene while AAF's
		// events kept arriving, and nothing said which of three causes it was). The
		// bridge marks each step of its poll; the medic marks each beat. The stall
		// alarm reads them back with the menus that were open.
		void NotePollStep(std::int32_t a_step);
		void NoteMedicBeat();

		// Called once per scheduler tick. The bridge polls every PollSeconds and a
		// tick is twenty seconds, so between two ticks the count MUST have moved.
		// When it has not, the bridge has gone silent and nothing timed can happen
		// -- no expression, no overlay, no scene ending, no request collected.
		//
		// This is an alarm rather than a number on the health line because the two
		// states it separates are invisible: a poll with nothing to do writes
		// exactly the same log as a poll that never happened, and three runs went
		// into telling those apart by argument.
		void CheckBridgeAlive();

		// An actor the bridge found already flagged busy by AAF. Two things follow
		// from that flag: they cannot be animated, and nothing we do clears it --
		// only a scene ending does. So the honest response is to stop offering them
		// for a while rather than to keep asking and keep being refused.
		void NoteActorBusy(std::uint32_t a_formID);

		// Is this actor on the busy bench, WITHOUT counting it as a skip.
		// IsActorBusy increments the skip diagnostic, which is right when the
		// scheduler passes somebody over and wrong when we are only asking who to
		// blame for a failure that already happened.
		[[nodiscard]] bool PeekActorBusy(std::uint32_t a_formID);

		// WHO IS GENUINELY IN AN AAF SCENE, anybody's scene and not only ours.
		//
		// AAF's OnSceneInit and OnSceneEnd are broadcast for every scene on the
		// system; the bridge has always received them and only ever looked for its
		// own. Keeping the rest is what makes "is a scene really running for this
		// actor" answerable without GetActorData -- an API call no mod other than
		// AAF itself has ever made, whose result arrives as a separate event, and
		// which would need a whole doorbell round trip to ask.
		void NoteSceneLive(std::int32_t a_sceneID);
		void NoteSceneEnded(std::int32_t a_sceneID);
		[[nodiscard]] bool AnySceneLive();

		// When the bridge last connected. An actor can be mid-scene in a scene that
		// started before we were listening, and we would never have seen its init --
		// so nothing is called stale until we have been listening long enough for
		// that to be impossible.
		void NoteBridgeConnected();
		[[nodiscard]] bool IsActorBusy(std::uint32_t a_formID);

		// The second doorbell, shared by overlays and expressions. Latched exactly
		// like the scene one so the two follow-up calls cannot see a different
		// order from the one handed out.
		void         QueueOrder(Order a_order);

		// The request whose scene is running now, or 0. For a caller holding
		// something to do LATER about a scene, to ask whether it still exists.
		[[nodiscard]] std::int32_t RunningRequest() const;
		void         QueueOrders(const std::vector<Order>& a_orders);
		std::int32_t TakeOverlayOrder();
		[[nodiscard]] std::size_t PendingOrders() const;

		// ---- orders for somebody who was not there --------------------------
		//
		// The bridge refuses to call AAF about an actor whose 3D is gone, because
		// that is what wedged it: a Papyrus stack does not return from an AAF
		// call. But a collected order is GONE once collected, so refusing it used
		// to mean dropping it -- and an actor who unloaded mid-scene kept their
		// sweat and their face until the save was reloaded.
		//
		// So a refused order comes back here instead. RequeueStranded keeps only
		// the CLEANUP kinds, which is the whole rule: a removal stays correct
		// however long it waits, an application does not. Re-applying a face
		// chosen for a scene that ended ten minutes ago would be worse than
		// dropping it.
		//
		// Nothing about this survives a save, deliberately -- _wearing does, and
		// a load clears everything from that. This only has to cover the gap
		// WITHIN a session, which is the gap _wearing cannot see.
		void RequeueStranded(Order::Kind a_kind, std::uint32_t a_formID, std::string_view a_setID, std::string_view a_extra);
		void ReissueStranded(const std::vector<std::uint32_t>& a_loaded);
		[[nodiscard]] std::size_t StrandedOrders() const;

		// The optional Moisturizer plugin's half of the same arrangement.
		std::int32_t TakeMoisturizerOrder();
		[[nodiscard]] std::int32_t       MoisturizerActorID() const noexcept { return _cmkzActor; }
		[[nodiscard]] const std::string& MoisturizerRegions() const noexcept { return _cmkzRegions; }
		[[nodiscard]] bool MoisturizerHas(char a_letter) const noexcept
		{
			return _cmkzRegions.find(a_letter) != std::string::npos;
		}
		// The order just taken, field by field: the bridge reads all four after TakeOverlayOrder,
		// voice last, and reading the voice ends the handover (see TakeOverlayOrder).
		[[nodiscard]] std::int32_t OrderActorID() const;
		[[nodiscard]] std::string  OrderSetID() const;
		[[nodiscard]] std::string  OrderExtra() const;
		[[nodiscard]] std::int32_t OrderVoice();

		// One line that says what has and has not happened. Logged periodically and
		// on anything notable.
		void LogHealth() const;

		// Asks the bridge to take AAF's busy and locked keywords off this actor.
		void Release(std::uint32_t a_formID);

		// Who a scene of ours had hold of when the save was written. Nothing else
		// can tell us, because AAF's own scene state does not survive a save and
		// the plugin starts from nothing.
		// Read under the lock. The save callback runs on the main thread while a
		// Papyrus thread can be zeroing this pair one field at a time, and a read
		// landing between the two writes records (0, second) -- which on the next
		// load releases only `second` and leaves `first` flagged busy for the rest
		// of the playthrough. That is exactly the damage this record exists to
		// prevent, failing in the one case it was built for.
		[[nodiscard]] std::pair<std::uint32_t, std::uint32_t> InFlightPair() const;
		// The same pair, only once AAF's OnSceneInit has come for it (0, 0 otherwise): DoorHold.
		[[nodiscard]] std::pair<std::uint32_t, std::uint32_t> RunningPair() const;
		// The scenario of the request in flight, or empty.
		[[nodiscard]] std::string InFlightScenario() const;
		void RestoreInFlightPair(std::uint32_t a_first, std::uint32_t a_second);

		void OnBridgeReady(bool a_aafPresent);
		// Asked by the bridge immediately before StartScene, once both actors'
		// sexes have been reported -- the tree catalogue filters by the pair's
		// composition, so it cannot be asked any earlier.
		[[nodiscard]] std::string ChooseScenePosition();

		void OnSceneStarted(std::int32_t a_request);

	private:
		// One place that lets a request go. The five fields used to be cleared by
		// hand in three teardown paths and drifted -- two of them left the scenario
		// name and the duration behind, so a late call could choose a tree for a
		// scenario that was over and a pair of form id zero.
		void ClearInFlight();

	public:
		void OnSceneEnded(std::int32_t a_request);
		void OnRequestFailed(std::int32_t a_request, std::string_view a_why);

	private:
		struct Pending
		{
			std::int32_t request{ 0 };
			std::int32_t first{ 0 };
			std::int32_t second{ 0 };
			float        duration{ 0.0f };
		};

		mutable std::timed_mutex _counter;
		Pending            _pending{};

		struct Second
		{
			std::int32_t                          request{ 0 };
			std::uint32_t                         first{ 0 };
			std::uint32_t                         second{ 0 };
			float                                 duration{ 0.0f };
			std::string                           scenario;
			bool                                  taken{ false };     // the bridge collected it
			bool                                  running{ false };   // AAF's OnSceneInit came
			std::chrono::steady_clock::time_point requestedAt{};
			ActiveClock::time_point               startedAt{};
			std::chrono::steady_clock::time_point stopAskedAt{};
			std::chrono::steady_clock::time_point firstStopAt{};
			bool                                  stopAsked{ false };
		};
		Second _secondSlot{};    // under _counter
		Second _secondTaken{};   // under _counter: latched by TakeSecondRequest for the follow-up calls

		// Latched by TakeRequest so the three follow-up calls cannot see a torn
		// or replaced request.
		std::int32_t _takenFirst{ 0 };
		std::int32_t _takenSecond{ 0 };
		float        _takenDuration{ 0.0f };

		// The pending request is cleared the moment the bridge collects it, but the
		// ledger needs the two actors when the scene ENDS -- which is minutes later
		// and several handoffs away.
		std::int32_t _inFlightFirst{ 0 };
		std::int32_t _inFlightSecond{ 0 };
		float        _inFlightDuration{ 0.0f };
		std::string  _inFlightScenario;
		// NoteAffair for the in-flight pair, committed only if the scene starts.
		std::uint64_t _stagedAffair{ 0 };
		std::int32_t _inFlightRequest{ 0 };
		ActiveClock::time_point               _sceneStartedAt{};   // a paused game is not scene time
		bool         _sceneRunning{ false };
		bool         _stopAsked{ false };
		// When our scene's current climax pose began; empty while it plays anything else.
		std::optional<ActiveClock::time_point> _climaxSince;

		// Its own lock: RequestScene refuses before it takes _counter, and a refusal
		// must not have to wait behind a request being published.
		mutable std::mutex _refusalLock;
		std::string        _lastRefusal;

		// Two queues, because two scripts drain them. Rapport's own bridge must
		// never name a Commonwealth Moisturizer type -- it would then carry an
		// unresolvable reference on every install without that mod -- so those
		// orders wait in their own queue for the optional plugin's script.
		mutable std::timed_mutex _orderLock;
		std::deque<Order>  _orders;

		// Cleanup orders waiting for their actor to come back, and the kind of the
		// order last handed out -- the bridge asks to requeue "the one you just
		// gave me", so the latch has to remember what that was.
		std::vector<Order> _stranded;
		Order::Kind        _orderKind{};
		std::deque<Order>  _cmkzOrders;
		std::int32_t       _orderActor{ 0 };
		// An order handed over and not yet fully read, and since when (TakeOverlayOrder).
		bool                                  _orderUnread{ false };
		std::chrono::steady_clock::time_point _orderTakenAt{};
		std::string        _orderSet;
		std::string        _orderExtra;
		std::int32_t       _orderVoice{ 0 };
		std::int32_t       _cmkzActor{ 0 };
		std::string        _cmkzRegions;

		std::atomic_bool          _bridgeReady{ false };
		std::atomic_bool          _sceneInFlight{ false };
		std::atomic_bool          _autonomyPaused{ false };
		mutable std::timed_mutex              _reserveLock;
		std::uint32_t                         _reservedWith{ 0 };
		std::chrono::steady_clock::time_point _reservedUntil{};
		std::atomic<std::int32_t> _nextRequest{ 1 };
		std::chrono::steady_clock::time_point _requestedAt{};

		std::atomic<std::uint32_t> _queued{ 0 };
		std::atomic<std::uint32_t> _collected{ 0 };
		std::atomic<std::uint32_t> _started{ 0 };
		std::atomic<std::uint32_t> _ended{ 0 };
		std::atomic<std::uint32_t> _failed{ 0 };
		std::atomic<std::uint32_t> _events{ 0 };
		std::atomic<std::uint32_t> _busySkips{ 0 };
		std::atomic<std::uint32_t> _pumps{ 0 };
		std::uint32_t _pumpsAtLastTick{ 0 };
		bool          _stallReported{ false };
		std::uint32_t _stallTicksSinceReport{ 0 };
		std::atomic<std::uint32_t> _pollEntries{ 0 };          // step 1 of the poll, every time
		std::uint32_t              _entriesAtLastPump{ 0 };    // _pollEntries when _pumps last moved
		std::atomic<std::int32_t>  _pollStep{ 0 };
		std::atomic<std::int64_t>  _pollStepAtMs{ 0 };
		std::atomic<std::uint32_t> _medicBeats{ 0 };
		std::atomic<std::int64_t>  _medicBeatAtMs{ 0 };
		[[nodiscard]] std::string StallEvidence() const;
		// Why the game is not running Papyrus right now, or "" when it is.
		[[nodiscard]] static std::string GamePaused();
		[[nodiscard]] static std::string OpenMenus();

		// Consecutive ticks with no poll. ONE is not enough to shout about: a save
		// or a fast travel's loading screen freezes the VM for longer than a tick,
		// and the bridge comes back on its own. Measured 2026-09-20: a 46-second
		// gap across a load tripped the alarm and healed ten seconds later.
		std::atomic<std::uint32_t> _silentTicks{ 0 };
		bool                       _pauseReported{ false };

		// How many times something was actually given up on rather than merely
		// re-armed. Logged, and the number a bug report is worth having.
		std::atomic<std::uint32_t> _heals{ 0 };

		// Written from the VM thread, read from the scheduler's main-thread slice.
		mutable std::timed_mutex _busyLock;
		mutable std::unordered_map<std::uint32_t, std::chrono::steady_clock::time_point> _busyUntil;

		// Scene ids AAF currently has running, anybody's. Not the actors: args[1]
		// holds those but Papyrus cannot unbox a Var into a Var[].
		mutable std::unordered_set<std::int32_t> _liveScenes;
		mutable std::timed_mutex _sceneLock;
		std::chrono::steady_clock::time_point _bridgeConnectedAt{};
		std::chrono::steady_clock::time_point _lastEventAt{};
	};
}
