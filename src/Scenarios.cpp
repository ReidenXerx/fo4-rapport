#include "Scenarios.h"

#include "PapyrusLink.h"
#include "Aftermath.h"
#include "Barks.h"
#include "Expressions.h"
#include "Config.h"
#include "TreeIndex.h"

namespace
{
	[[nodiscard]] std::string Lower(std::string_view a_text)
	{
		std::string out{ a_text };
		std::ranges::transform(out, out.begin(), [](unsigned char c) {
			return static_cast<char>(std::tolower(c));
		});
		return out;
	}

	// One pair, either order: the lower form id in the high half.
	[[nodiscard]] std::uint64_t PairKey(std::uint32_t a_first, std::uint32_t a_second)
	{
		const auto low = (std::min)(a_first, a_second);
		const auto high = (std::max)(a_first, a_second);
		return (static_cast<std::uint64_t>(low) << 32) | high;
	}

	[[nodiscard]] std::string_view Trim(std::string_view a_text)
	{
		const auto first = a_text.find_first_not_of(" \t\r\n");
		if (first == std::string_view::npos) {
			return {};
		}
		const auto last = a_text.find_last_not_of(" \t\r\n");
		return a_text.substr(first, last - first + 1);
	}

	// "A, B ,C" -> {"a","b","c"}. Empty entries dropped, so a trailing comma or a
	// deliberately empty exclude list costs nothing.
	[[nodiscard]] std::vector<std::string> Split(std::string_view a_list)
	{
		std::vector<std::string> out;
		std::string              current;
		for (const char c : a_list) {
			if (c == ',') {
				if (!current.empty()) {
					out.push_back(Lower(current));
					current.clear();
				}
			} else if (c != ' ' && c != '\t') {
				current.push_back(c);
			}
		}
		if (!current.empty()) {
			out.push_back(Lower(current));
		}
		return out;
	}

	// A Servitron (Servitron.esm, Nexus 32801) has a robot head and no working mouth
	// (owner, 2026-10-08). Her race, looked up softly: without the plugin nobody matches.
	[[nodiscard]] bool Mouthless(std::uint32_t a_formID)
	{
		static const RE::TESForm* servitron = [] {
			auto* handler = RE::TESDataHandler::GetSingleton();
			return handler ? handler->LookupForm(0xF99, "Servitron.esm"sv) : nullptr;
		}();
		const auto* actor = servitron ? RE::TESForm::GetFormByID<RE::Actor>(a_formID) : nullptr;
		return actor && actor->race == servitron;
	}

	// The acts that would need a mouthless partner's mouth, as AAF tags them (exact, from
	// the install's census). With a man she is the f of f_m, so only the acts on HER
	// mouth go; with a woman nobody can tell whose mouth a tag means, so every mouth act
	// goes. She can still receive, and use her hands and her body.
	[[nodiscard]] std::string MouthExcludes(std::uint32_t a_first, std::uint32_t a_second, std::string_view a_composition)
	{
		if (!Mouthless(a_first) && !Mouthless(a_second)) {
			return {};
		}
		std::string out =
			"Kissing,SEUKissing,MouthToMouth,Blowjob,PenisToMouth,MouthToPenis,TongueToPenis,Fellatio,Deepthroat,"
			"Irrumatio,69,StrapOnToMouth,StickToMouth,AnusToMouth,Swallow,Oral,Rimjob,RimJob,Rimming,Analingus,"
			"MouthToAnus,TongueToAnus";
		if (a_composition != "f_m") {
			out += ",MouthToVagina,TongueToVagina,Cunnilingus,VaginaToMouth,VaginaToFace,FaceSitting,Licking,"
				   "LickTease,MouthToNipples";
		}
		return out;
	}

	// Can AAF play this pair's OWN kind here: a position that survived its overrides,
	// tagged with the composition (f_m / m_m / f_f), carrying any of the acts asked for
	// (none asked = any) and none of the exclusions?
	[[nodiscard]] bool OwnKindExists(std::string_view a_composition, std::string_view a_include,
		std::string_view a_exclude)
	{
		const auto        include = Split(a_include);
		const auto        exclude = Split(a_exclude);
		const std::string kind{ a_composition };
		const auto contains = [](const std::vector<std::string>& a_set, const std::string& a_tag) {
			return std::ranges::find(a_set, a_tag) != a_set.end();
		};
		for (const auto& position : RP::TreeIndex::GetSingleton().AllPositions()) {
			const auto marks = Split(position.tags);
			if (!contains(marks, kind)) {
				continue;
			}
			bool asked = include.empty();
			for (const auto& tag : include) {
				asked = asked || contains(marks, tag);
			}
			bool barred = false;
			for (const auto& tag : exclude) {
				barred = barred || contains(marks, tag);
			}
			if (asked && !barred) {
				return true;
			}
		}
		return false;
	}
}

namespace RP
{
	Scenarios& Scenarios::GetSingleton() noexcept
	{
		static Scenarios singleton;
		return singleton;
	}

	std::filesystem::path Scenarios::ConfigPath()
	{
		return std::filesystem::path{ "Data" } / "F4SE" / "Plugins" / "Rapport" / "scenarios.json";
	}

	std::filesystem::path Scenarios::AAFDataPath()
	{
		return std::filesystem::path{ "Data" } / "AAF";
	}

	void Scenarios::Load()
	{
		_scenarios.clear();

		// R-25's rule as the owner set it, standing until scenarios.json says otherwise.
		_nonSexTags = "NonSex,SFW";
		_nonSexAllowedFor = { "reticent" };

		IndexInstalledTags();
		ResolveAAFExcludes();
		TreeIndex::GetSingleton().Load();

		const auto    path = ConfigPath();
		std::ifstream file{ path };
		if (!file) {
			logger::info("scenarios: no {} - scenes are single animations, as before", path.string());
			return;
		}

		nlohmann::json document;
		try {
			file >> document;
		} catch (const std::exception& e) {
			logger::error("scenarios: {} is not valid json ({}) - none are available", path.string(), e.what());
			return;
		}

		// Types checked rather than trusted: nlohmann throws on a wrong one, and a
		// throw here is inside the data-ready handler.
		if (const auto rule = document.find("nonSex"); rule != document.end() && rule->is_object()) {
			if (const auto tags = rule->find("tags"); tags != rule->end() && tags->is_string()) {
				_nonSexTags = tags->get<std::string>();
			}
			if (const auto who = rule->find("allowedFor"); who != rule->end() && who->is_array()) {
				_nonSexAllowedFor.clear();
				for (const auto& persona : *who) {
					if (persona.is_string()) {
						_nonSexAllowedFor.push_back(Lower(persona.get<std::string>()));
					}
				}
			}
		}
		{
			std::string who;
			for (const auto& persona : _nonSexAllowedFor) {
				who += who.empty() ? persona : ", " + persona;
			}
			logger::info(
				"scenarios: a scene AAF picks for (no tree) never gets a position tagged [{}], unless one of the "
				"two is {}",
				_nonSexTags, who.empty() ? "- nobody is exempt" : who);
		}

		const auto list = document.find("scenarios");
		if (list == document.end() || !list->is_array()) {
			return;
		}

		for (const auto& entry : *list) {
			Scenario scenario;
			scenario.id = entry.value("id", std::string{});
			if (scenario.id.empty()) {
				logger::warn("scenarios: an entry has no id - skipped");
				continue;
			}

			const auto stages = entry.find("stages");
			if (stages == entry.end() || !stages->is_array()) {
				logger::warn("scenarios: \"{}\" has no stages - skipped", scenario.id);
				continue;
			}

			if (const auto flag = entry.find("private"); flag != entry.end() && flag->is_boolean()) {
				scenario.goPrivate = flag->get<bool>();
			}

			for (const auto& raw : *stages) {
				Stage stage;
				stage.id = raw.value("id", std::string{});
				stage.seconds = raw.value("seconds", 30.0f);
				stage.include = raw.value("include", std::string{});
				stage.options = Split(stage.include);
				stage.exclude = raw.value("exclude", std::string{});
				stage.face = raw.value("face", std::string{});

				// Authors wrote `face`, not `intensity`, so derive it from what the
				// face they picked implies rather than making every scenario file
				// wrong at once. An explicit intensity overrides.
				stage.intensity = 2;
				if (stage.face.ends_with("_1") || stage.face.ends_with("Anticipation")) {
					stage.intensity = 1;
				} else if (stage.face.ends_with("_3") || stage.face.ends_with("Climax")) {
					stage.intensity = 3;
				}
				stage.intensity = raw.value("intensity", stage.intensity);
				stage.intensity = std::clamp(stage.intensity, 1, 3);
				stage.handover = raw.value("handover", false);
				stage.tree = raw.value("tree", false);
				stage.requireEnding = raw.value("requireEnding", true);

				// A handover stage asks AAF for nothing, so it needs no tags. Every
				// other stage does: without them there is nothing to request and the
				// stage would silently do nothing at all.
				if (stage.id.empty() || (stage.include.empty() && !stage.handover && !stage.tree)) {
					logger::warn(
						"scenarios: a stage of \"{}\" has no id or no include tags - skipped",
						scenario.id);
					continue;
				}
				scenario.stages.push_back(std::move(stage));
			}

			if (scenario.stages.empty()) {
				continue;
			}
			_scenarios.push_back(std::move(scenario));
		}

		MarkPlayableStages();

		for (const auto& scenario : _scenarios) {
			std::string shape;
			for (const auto& stage : scenario.stages) {
				if (!shape.empty()) {
					shape += " -> ";
				}
				shape += stage.playable
				             ? std::format("{} {:.0f}s", stage.id, stage.seconds)
				             : std::format("({} SKIPPED, nothing installed matches)", stage.id);
			}
			logger::info(
				"scenarios: \"{}\" = {} ({:.0f}s playable)",
				scenario.id, shape, scenario.PlayableSeconds());
		}
		logger::info(
			"scenarios: {} loaded, {} distinct tag(s) indexed from the installed packs",
			_scenarios.size(), _tags.size());
	}

	// AAF's default exclusions, as AAF itself resolves them (R-25).
	//
	// SceneSettings.excludeTags REPLACES the list rather than adding to it (AAF's
	// SceneSettings docs), and the factory hands out a sentinel, "default_excludetags",
	// that AAF resolves on its side (aaf-under-the-hood §11) and nothing can extend in
	// place. So a start that excludes anything must carry AAF's own list along, or it
	// quietly lets POSE and UTILITY positions back in.
	//
	// Every "*_settings.ini" in Data/AAF counts, and setting by setting the file with
	// the highest `priority` wins: AAF merges them that way, which is why
	// Rapport_settings.ini at 100 changes its two debug switches and nothing else. A
	// file without a priority line is 0, as in AAF.
	//
	// Blind to one thing: a value the player changed in AAF's own MCM is kept per save
	// and never reaches these files.
	void Scenarios::ResolveAAFExcludes()
	{
		_aafExcludes = "pose,utility";
		_aafExcludesFrom = "AAF's shipped default - no settings file sets it";

		bool            found = false;
		int             best = 0;
		std::error_code ec;
		for (const auto& entry : std::filesystem::directory_iterator{ AAFDataPath(), ec }) {
			if (!entry.is_regular_file(ec)) {
				continue;
			}
			const auto name = PathText(entry.path().filename());
			if (!Lower(name).ends_with("_settings.ini")) {
				continue;
			}
			std::ifstream file{ entry.path() };
			if (!file) {
				continue;
			}

			int                        priority = 0;
			std::optional<std::string> excludes;
			std::string                line;
			while (std::getline(file, line)) {
				// A file saved "UTF-8 with BOM" starts with three bytes that would turn its
				// first key -- the priority line, by AAF's own convention -- into a stranger.
				if (line.starts_with("\xEF\xBB\xBF")) {
					line.erase(0, 3);
				}
				std::string_view text{ line };
				if (const auto comment = text.find(';'); comment != std::string_view::npos) {
					text = text.substr(0, comment);
				}
				const auto equals = text.find('=');
				if (equals == std::string_view::npos) {
					continue;
				}
				const auto key = Lower(Trim(text.substr(0, equals)));
				const auto value = Trim(text.substr(equals + 1));
				if (key == "priority") {
					int parsed = 0;
					if (std::from_chars(value.data(), value.data() + value.size(), parsed).ec == std::errc{}) {
						priority = parsed;
					}
				} else if (key == "default_excludetags") {
					excludes = std::string{ value };
				}
			}
			if (excludes && (!found || priority > best)) {
				found = true;
				best = priority;
				_aafExcludes = *excludes;
				_aafExcludesFrom = std::format("{}, priority {}", name, priority);
			}
		}
		logger::info("scenarios: AAF's own exclusions are [{}] ({})", _aafExcludes, _aafExcludesFrom);
	}

	const Scenarios::Stage* Scenarios::StyleOf(std::string_view a_scenario) const
	{
		// Written by Load alone, before any scene; read-only after -- no lock, as with
		// the rest of what ExcludeTagsFor reads.
		const auto* scenario = a_scenario.empty() ? nullptr : Find(a_scenario);
		if (!scenario || std::ranges::any_of(scenario->stages, &Stage::tree)) {
			return nullptr;   // a tree scenario's tags choose its tree, never AAF's pick
		}
		const auto first = std::ranges::find_if(scenario->stages, &Stage::playable);
		return first == scenario->stages.end() ? nullptr : &*first;
	}

	bool Scenarios::OnAnyPose(std::uint64_t a_key) const
	{
		std::scoped_lock lock{ _anyPoseLock };
		return _anyPose.contains(a_key);
	}

	std::string Scenarios::ShyIn(std::uint32_t a_first, std::uint32_t a_second) const
	{
		for (const auto id : { a_first, a_second }) {
			if (id == 0 || id == 0x14) {
				continue;
			}
			const auto persona = Lower(Barks::GetSingleton().PersonaOf(id));
			if (!persona.empty() && std::ranges::find(_nonSexAllowedFor, persona) != _nonSexAllowedFor.end()) {
				return std::format("{:08X} is {}", id, persona);
			}
		}
		return {};
	}

	std::string Scenarios::ExcludeTagsFor(
		std::string_view a_given, std::uint32_t a_first, std::uint32_t a_second,
		std::string_view a_scenario) const
	{
		const auto key = PairKey(a_first, a_second);
		_filtersSentFor.store(0);
		const auto mouth = MouthExcludes(a_first, a_second, Aftermath::GetSingleton().CompositionOf(a_first, a_second));
		if (!mouth.empty() && OnAnyPose(key)) {
			// Any pose -- but never one that needs the mouth she does not have.
			const auto given = Trim(a_given);
			std::string out = given.empty() || Lower(given) == "default_excludetags" ? _aafExcludes : std::string{ given };
			out += out.empty() ? "" : ",";
			out += mouth;
			logger::info("unconstrained start: any pose for {:08X} and {:08X}, except the mouth acts - a Servitron "
						 "has no working mouth", a_first, a_second);
			_filtersSentFor.store(key);
			return out;
		}
		if (OnAnyPose(key)) {
			logger::info(
				"unconstrained start: {:08X} and {:08X} got nothing from AAF with Rapport's filters last time - any "
				"pose now, AAF's own exclusions alone (a scene never fails twice over our filters)",
				a_first, a_second);
			return {};
		}

		// Either one of them shy enough for a kiss to be the whole scene.
		const auto shy = ShyIn(a_first, a_second);
		const bool nonSex = shy.empty() && !Trim(_nonSexTags).empty();

		const auto* style = StyleOf(a_scenario);
		const auto  styleExclude = style ? Trim(style->exclude) : std::string_view{};

		// The pair's own kind, PREFERRED, never required (owner, 2026-10-01). AAF casts a man
		// into a gender-neutral slot of an F/M position, so two men got F/M scenes while m/m
		// ones existed (Discord: Sturges and his settlers). The packs tag every position
		// f_m / m_m / f_f (measured: 1593 / 517 / 270, no other spelling). So the other two
		// are excluded only when a position of the pair's own kind matches what is asked;
		// when none does, AAF picks from everything as before -- "it looks normal enough
		// and saves users from empty scenes".
		const auto  composition = Aftermath::GetSingleton().CompositionOf(a_first, a_second);
		std::string otherPairs;
		if (!composition.empty()) {
			const auto  trimmed = Trim(a_given);
			std::string excludes =
				trimmed.empty() || Lower(trimmed) == "default_excludetags" ? _aafExcludes : std::string{ trimmed };
			if (nonSex) {
				excludes += ',';
				excludes += _nonSexTags;
			}
			if (!styleExclude.empty()) {
				excludes += ',';
				excludes += styleExclude;
			}
			if (!mouth.empty()) {
				excludes += ',';
				excludes += mouth;
			}
			// The act list IncludeTagsFor sends: the style's, but nothing for a shy pair or two women.
			const auto include =
				(style && shy.empty() && composition != "f_f") ? Trim(style->include) : std::string_view{};
			if (OwnKindExists(composition, include, excludes)) {
				otherPairs = composition == "m_m" ? "f_m,f_f" : composition == "f_f" ? "f_m,m_m" : "m_m,f_f";
			} else {
				logger::info("unconstrained start: no installed {} position matches [{}] - AAF may give this pair "
							 "any kind (the fallback)",
					composition, include);
			}
		}

		if (!nonSex && styleExclude.empty() && otherPairs.empty() && mouth.empty()) {
			if (!shy.empty()) {
				logger::info("unconstrained start: {} - AAF may give them a hug or a kiss; its own exclusions stand",
					shy);
			}
			return {};
		}

		const auto given = Trim(a_given);
		const bool sentinel = given.empty() || Lower(given) == "default_excludetags";
		std::string out = sentinel ? _aafExcludes : std::string{ given };
		// A list ending in a comma ("pose,utility," in somebody's ini) must not become
		// "pose,utility,,NonSex" -- what AAF makes of an empty tag is unknown.
		const auto append = [&out](std::string_view a_tags) {
			while (!out.empty() && (out.back() == ',' || out.back() == ' ' || out.back() == '\t')) {
				out.pop_back();
			}
			if (!out.empty()) {
				out += ',';
			}
			out += a_tags;
		};
		if (nonSex) {
			append(_nonSexTags);
		}
		if (!styleExclude.empty()) {
			append(styleExclude);
		}
		if (!otherPairs.empty()) {
			append(otherPairs);
		}
		if (!mouth.empty()) {
			append(mouth);
		}
		logger::info("unconstrained start: AAF picks, excluding [{}] - {}{}{}{}{}", out,
			sentinel ? std::format("AAF's own ({})", _aafExcludesFrom) : std::string{ "the list it was given" },
			nonSex ? ", the non-sex markers" : "", styleExclude.empty() ? "" : std::format(", \"{}\"'s style", a_scenario),
			otherPairs.empty() ? "" : std::format(", not {} (a {} pair)", otherPairs, composition),
			shy.empty() ? "" : std::format(" ({}, so a hug or a kiss may still come)", shy));
		if (!mouth.empty()) {
			logger::info("unconstrained start: no mouth acts - a Servitron has no working mouth");
		}
		_filtersSentFor.store(key);
		return out;
	}

	std::string Scenarios::IncludeTagsFor(
		std::uint32_t a_first, std::uint32_t a_second, std::string_view a_scenario)
	{
		// The any-pose fallback asks for nothing -- ExcludeTagsFor, asked first, has said so.
		const auto key = PairKey(a_first, a_second);
		if (OnAnyPose(key)) {
			return {};
		}
		const auto* style = StyleOf(a_scenario);
		const auto  include = style ? Trim(style->include) : std::string_view{};
		if (include.empty()) {
			return {};
		}

		// A shy pair asks for no act either. The act list is an ALLOW-list (any of these,
		// nothing else), so asking for it would take away the hug or the kiss the shy
		// rule exists to leave possible -- the owner's "allow nonsex for ... personas that
		// could be too shy". The beds stay out: shyness changes what, not where.
		if (const auto shy = ShyIn(a_first, a_second); !shy.empty()) {
			logger::info("unconstrained start: \"{}\" asks for no act - {}, so a hug or a kiss may still come",
				a_scenario, shy);
			return {};
		}

		// A man in the pair, known rather than assumed: an actor with no NPC to ask
		// counts as unknown, and unknown asks for nothing.
		bool man = false;
		bool known = true;
		for (const auto id : { a_first, a_second }) {
			auto* actor = RE::TESForm::GetFormByID<RE::Actor>(id);
			auto* npc = actor ? actor->GetNPC() : nullptr;   // not const: GetSex() is not
			if (!npc) {
				known = false;
				continue;
			}
			man = man || RP::Compat::RoleSex(actor) == 0;   // the role worn (a Servitron's record says male)
		}
		if (!man || !known) {
			logger::info("unconstrained start: \"{}\" asks for no act - {}", a_scenario,
				known ? "two women; their positions carry other tags" : "a sex nobody could read");
			return {};
		}

		_filtersSentFor.store(key);
		logger::info("unconstrained start: \"{}\" asks AAF for any of [{}]", a_scenario, include);
		return std::string{ include };
	}

	// Reads the tags out of AAF's own XML rather than asking AAF.
	//
	// Deliberately crude -- a regex over `tags="..."` rather than an XML parse.
	// The data is flat, every pack writes it the same way, and tools/tagaudit.py
	// has been reading it this way accurately since it was written. An XML parser
	// would be more correct and would buy nothing.
	void Scenarios::IndexInstalledTags()
	{
		_tags.clear();

		const auto      folder = AAFDataPath();
		std::error_code ec;
		if (!std::filesystem::exists(folder, ec)) {
			logger::warn(
				"scenarios: {} does not exist, so no stage can be checked for content and every "
				"stage will be attempted",
				folder.string());
			return;
		}

		std::uint32_t files = 0;
		for (const auto& entry : std::filesystem::directory_iterator{ folder, ec }) {
			if (!entry.is_regular_file(ec)) {
				continue;
			}
			// PathText, not string(): string() throws on a file name the ANSI code page
			// cannot hold, and this runs inside the data-ready handler.
			const auto name = PathText(entry.path().filename());
			if (!name.ends_with(".xml") && !name.ends_with(".XML")) {
				continue;
			}

			std::ifstream file{ entry.path(), std::ios::binary };
			if (!file) {
				continue;
			}
			++files;

			std::string text{ std::istreambuf_iterator<char>{ file }, std::istreambuf_iterator<char>{} };
			for (std::size_t at = text.find("tags=\""); at != std::string::npos;
			     at = text.find("tags=\"", at + 1)) {
				const auto open = at + 6;
				const auto close = text.find('"', open);
				if (close == std::string::npos) {
					break;
				}
				for (auto& tag : Split(std::string_view{ text }.substr(open, close - open))) {
					_tags.insert(std::move(tag));
				}
			}
		}

		logger::info("scenarios: indexed {} tag(s) from {} AAF xml file(s)", _tags.size(), files);
	}

	bool Scenarios::AnyContentFor(std::string_view a_includeTags) const
	{
		// An empty index means the scan found nothing -- no AAF folder, no files,
		// no read access. That is not evidence that content is absent, so every
		// stage is attempted rather than every stage being skipped.
		if (_tags.empty()) {
			return true;
		}
		for (const auto& tag : Split(a_includeTags)) {
			if (_tags.contains(tag)) {
				return true;
			}
		}
		return false;
	}

	void Scenarios::MarkPlayableStages()
	{
		for (auto& scenario : _scenarios) {
			for (auto& stage : scenario.stages) {
				// A handover stage requests nothing, so there is nothing it could
				// fail to find. It is always playable.
				stage.playable = stage.handover || stage.tree || AnyContentFor(stage.include);
				if (!stage.playable) {
					logger::warn(
						"scenarios: \"{}\" stage \"{}\" will be skipped - nothing installed carries "
						"any of [{}]",
						scenario.id, stage.id, stage.include);
				}
			}
		}
	}

	const Scenarios::Scenario* Scenarios::Find(std::string_view a_id) const
	{
		// Without case: an addon's scenario name arrives as a BSFixedString, which the
		// engine interns case-insensitively and may hand back as "Quickie" (aaf-under-the-
		// hood §12; the debug triggers' "FM" came back as "fm").
		const auto same = [](unsigned char a, unsigned char b) { return std::tolower(a) == std::tolower(b); };
		for (const auto& scenario : _scenarios) {
			if (std::ranges::equal(scenario.id, a_id, same)) {
				return &scenario;
			}
		}
		return nullptr;
	}

	// ---- running one --------------------------------------------------------

	float Scenarios::SecondsFor(std::string_view a_id) const
	{
		const auto scenario = Find(a_id);
		return scenario ? scenario->PlayableSeconds() : 0.0f;
	}

	bool Scenarios::Begin(std::string_view a_id, std::uint32_t a_first, std::uint32_t a_second)
	{
		std::vector<Order> outgoing;
		{
			NamedLock lock{ _lock, "scenarios" };

			const auto scenario = Find(a_id);
			if (!scenario) {
				logger::warn("scenarios: nothing named \"{}\" - the scene runs as a single animation", a_id);
				return false;
			}
			if (scenario->PlayableSeconds() <= 0.0f) {
				logger::warn(
					"scenarios: \"{}\" has no stage the installed packs can fill - the scene runs as "
					"a single animation",
					a_id);
				return false;
			}

			_running = scenario;
			_first = a_first;
			_second = a_second;
			_stage = scenario->stages.size();   // EnterStage moves it to the first playable one

			// The stages are a proportion of the scene, not a number of seconds.
			//
			// AAF stages the scene now, and the chosen tree runs for as long as its
			// author made it -- 120s for the good ones. A scenario that declares 285
			// seconds of stages against a 120-second tree never reaches its last two:
			// the tree hits its Climax branch and exits, OnSceneEnded fires, and the
			// climax FACE is scheduled for a moment the scene never gets to.
			//
			// That is the same mistake the redesign was for, one layer up. The
			// clock used to cut off AAF's climax; left alone it would cut off ours.
			// So the declared seconds are read as weights and scaled onto what is
			// actually going to play. Unknown tree length falls back to 1.0, which
			// is the old behaviour and the honest answer when nothing is known.
			_stageScale = 1.0f;
			if (_chosenSeconds > 0.0f) {
				const auto declared = scenario->PlayableSeconds();
				if (declared > 0.0f) {
					_stageScale = _chosenSeconds / declared;
				}
			}

			logger::info(
				"scenario \"{}\": {:08X} and {:08X}, {} stage(s) over {:.0f}s{}",
				scenario->id, a_first, a_second, scenario->stages.size(),
				scenario->PlayableSeconds() * _stageScale,
				_stageScale == 1.0f
					? " (the tree's length is unknown, so the stages keep their own)"
					: std::format(" - the chosen tree is authored for {:.0f}s, so the stages are "
								  "scaled to {:.2f} of their declared length",
						  _chosenSeconds, _stageScale));

			EnterStage(0, outgoing);
		}
		PapyrusLink::GetSingleton().QueueOrders(outgoing);
		return true;
	}

	// Enters the first PLAYABLE stage at or after a_index. A stage nothing can
	// fill costs nothing and is stepped over here rather than being started and
	// then found empty.
	void Scenarios::EnterStage(std::size_t a_index, std::vector<Order>& a_out)
	{
		if (!_running) {
			return;
		}

		auto index = a_index;
		while (index < _running->stages.size() && !_running->stages[index].playable) {
			logger::info("scenario \"{}\": skipping \"{}\" - nothing installed fills it",
				_running->id, _running->stages[index].id);
			++index;
		}

		if (index >= _running->stages.size()) {
			logger::info("scenario \"{}\": no stages left - the scene plays out its last one", _running->id);
			_stage = _running->stages.size();
			return;
		}

		const auto& stage = _running->stages[index];
		_stage = index;
		_option = 0;
		_stageStartedAt = std::chrono::steady_clock::now();

		if (stage.tree) {
			// The tree was chosen at StartScene and the scene is walking it. There
			// is nothing to do here and nothing to decide.
			//
			// This used to run the WHOLE selection again and log what it "would"
			// pick -- a 74-entry scan with scoring and a random draw, on the
			// Papyrus poll path, inside this lock, discarded immediately. Worse
			// than wasteful: it passed the stage's own seconds as the budget and
			// never avoided furniture, so it answered a DIFFERENT question from
			// the one the start asked and then printed the answer as though it
			// were the same one. Observed live picking "Prone Bone" while the
			// scene had been correctly started on "Impregnate Cowgirl" -- two
			// trees, one scene, and a log that looked like a disagreement.
			logger::info(
				"scenario \"{}\": stage \"{}\" over {:.0f}s - the scene is on the tree chosen when "
				"it started and AAF is staging it",
				_running->id, stage.id, stage.seconds * _stageScale);
		} else if (stage.handover) {
			logger::info(
				"scenario \"{}\": stage \"{}\" over {:.0f}s - handing the ending to AAF. No "
				"position change is asked for, so a position that declares a tree walks it to its "
				"own climax",
				_running->id, stage.id, stage.seconds * _stageScale);
		} else {
			// "for 35s, any of [Kissing,...]" was wrong twice over. The clock runs
			// on the SCALED seconds -- measured live, this stage advanced after
			// 16.6s while the log said 35 -- and the tag list is not asked for
			// anything: a stage without tree=true makes no request of AAF at all.
			// Printing it read as a request that was being made and refused.
			logger::info(
				"scenario \"{}\": stage \"{}\" over {:.0f}s, face only - AAF keeps staging the "
				"tree, and these tags choose nothing from here",
				_running->id, stage.id, stage.seconds * _stageScale);

			SendCurrentOption(a_out);
		}

		// Only the OPENING face, and only while nothing better is known.
		//
		// This used to fire on every stage boundary, which now fights the act: it
		// would overwrite a correctly chosen face with the stage's guess, and Pump
		// would not put it back -- _faceApplied already matched, so the wrong face
		// would sit there until the act itself changed. Once AAF has told us what
		// is playing, the act decides and the stage only supplies the intensity.
		if (!stage.face.empty() && _faceApplied.empty()) {
			_faceApplied = stage.face;
			for (const auto formID : { _first, _second }) {
				if (formID != 0) {
					a_out.push_back(Order{ Order::Kind::kApplyExpression, formID,
						Expressions::VariantFor(stage.face, formID), {} });
				}
			}
		}
	}

	// ONE tag at a time. Over-cautious rather than wrong: includeTags is ANY-of
	// (issue #1 §10), and a single tag means the same either way.
	void Scenarios::SendCurrentOption(std::vector<Order>& a_out)
	{
		if (!_running || _stage >= _running->stages.size()) {
			return;
		}
		const auto& stage = _running->stages[_stage];
		if (_option >= stage.options.size()) {
			return;
		}

		// NO POSITION ORDER. ChangePosition does not work -- 26 refusals out of 26
		// with tags, and refused again with a position id and no filters at all --
		// so a stage no longer tries to move the scene. The tree chosen at
		// StartScene does the staging, and a stage is now a MOOD: its face, for its
		// share of the story.
		logger::info(
			"scenario \"{}\": stage \"{}\" - {}",
			_running->id, stage.id,
			stage.face.empty() ? "no face of its own" : std::format("face {}", stage.face));

		// And ask AAF what it thinks it has for that same tag. Apples to apples:
		// the answer arrives on OnAnimationQueryResult and is logged raw, so a
		// refusal can finally be read as either "AAF cannot see this content" or
		// "AAF can see it and our ChangePosition is wrong".
		if (Config::GetSingleton().diagnoseStageTags) {
			a_out.push_back(
				Order{ Order::Kind::kQueryAnimations, _first, stage.options[_option], stage.exclude });

			// And the same question with NO filter at all, once per stage. Every
			// tagged query has come back 0 -- including PenisToVagina, which 2320
			// positions carry -- and a zero is only meaningful against a baseline.
			// Non-zero here means the query works and tag matching is what fails.
			// Zero here means the query itself is wrong and its other answers said
			// nothing about the content.
			if (_option == 0) {
				a_out.push_back(Order{ Order::Kind::kQueryAnimations, _first, {}, {} });
			}
		}
	}

	// A refusal can no longer be about one of our stages, so this no longer moves
	// the story. It only records that the tree we picked was turned down.
	//
	// The bridge registers for AAF's API events on the API SINGLETON, so every
	// refusal in the game arrives here -- including other mods' -- and the refusal
	// branch carries no request id to filter on. While a stage still asked AAF for
	// positions, this walked the option list and then called EnterStage(_stage+1),
	// so six refusals from a DIFFERENT mod's failed scene silently advanced our
	// story a whole stage and lost that stage's face. A stage now asks for nothing
	// at all, which means by construction no refusal is ever about one.
	void Scenarios::OnRefused(std::string_view a_why)
	{
		NamedLock lock{ _lock, "scenarios" };

		// The one refusal that IS ours to act on: between choosing a tree and the
		// scene starting, a refusal is very likely AAF turning down the position we
		// named. Recording it lets the furniture fallback fire; it changes no
		// stage, and the worst a foreign refusal in that window can do is make the
		// next choice avoid furniture once.
		if (!_running && !_chosenPosition.empty()) {
			logger::info(
				"scenarios: a scene was refused while \"{}\" was waiting to start ({})",
				_chosenPosition, a_why);
			return;
		}

		if (_running) {
			logger::info(
				"scenario \"{}\": AAF refused something during stage \"{}\" ({}) - ignored, because "
				"a stage asks AAF for nothing and no refusal can be about one",
				_running->id,
				_stage < _running->stages.size() ? _running->stages[_stage].id : "(past the end)",
				a_why);
		}
	}

	// The entire selection, with no side effects, so the pre-flight an addon runs
	// before it stages anything asks the exact question the real start will ask.
	// Two copies of this ladder would drift, and a pre-flight that disagrees with
	// the start it is predicting is worse than having none.
	//
	// Caller holds _lock.
	Scenarios::Selection Scenarios::SelectLocked(
		std::string_view a_id,
		std::uint32_t    a_first,
		std::uint32_t    a_second,
		bool             a_avoidFurniture) const
	{
		Selection out;

		const auto scenario = Find(a_id);
		if (!scenario) {
			out.why = "no such scenario";
			return out;
		}
		out.scenario = scenario;

		// The stage that ASKED for a tree describes the ending, and a scenario that
		// asks for none gets none.
		//
		// This used to take the last stage with any include tags at all, which is a
		// different question with a different answer. "quickie" is one stage --
		// somewhere public, no time, no undressing, and no `tree` -- and its tags
		// made it the last non-empty include, so it was handed a six-stage climax
		// tree and ran for four minutes. Its thirty seconds were decorative,
		// because nothing stops a scene on the scenario's clock any more.
		//
		// Inferring a requirement from a field being non-empty is how a scenario
		// gets the opposite of what it asked for while the log reads like success.
		const Stage* ending = nullptr;
		for (auto it = scenario->stages.rbegin(); it != scenario->stages.rend(); ++it) {
			if (it->tree) {
				ending = &*it;
				break;
			}
		}
		if (!ending) {
			logger::info(
				"scenario \"{}\": no stage asks for a tree, so the scene starts unconstrained - "
				"AAF picks, and it is free to be short",
				scenario->id);
			out.unconstrained = true;
			out.why = "scenario asks for no tree";
			return out;
		}
		if (ending->include.empty()) {
			logger::warn(
				"scenario \"{}\": stage \"{}\" asks for a tree but names no tags to choose one by - "
				"starting unconstrained rather than picking arbitrarily",
				scenario->id, ending->id);
			out.unconstrained = true;
			out.why = "the ending stage names no tags";
			return out;
		}

		const auto& index = TreeIndex::GetSingleton();
		if (!index.Usable()) {
			logger::warn(
				"scenario \"{}\": no tree catalogue, so the scene starts unconstrained and its "
				"ending is whatever AAF picks",
				scenario->id);
			out.why = "no tree catalogue";
			return out;
		}

		// The budget is the WHOLE scene, not the ending stage's share of it.
		//
		// The tree starts walking the moment the scene starts and has every second
		// of it. Passing the finish stage's 120s instead of athome's 285 understated
		// the budget 2.4x, so a 150s tree scored -12 as "will be cut off" where it
		// should have scored +8 -- a 20-point swing against exactly the long,
		// well-authored trees this whole feature exists to reach, and wider than the
		// 10-point band, so they were erased rather than merely demoted.
		const auto  budget = scenario->PlayableSeconds();
		const auto  composition = Aftermath::GetSingleton().CompositionOf(a_first, a_second);
		const auto  mouth = MouthExcludes(a_first, a_second, composition);
		const auto  excludeAll = mouth.empty() ? std::string{ ending->exclude }
		                                       : std::string{ ending->exclude } + (ending->exclude.empty() ? "" : ",") + mouth;
		if (!mouth.empty()) {
			logger::info("scenario \"{}\": a Servitron is in the pair - no tree whose positions use her mouth", scenario->id);
		}
		const auto* chosen = index.Choose(
			ending->include, excludeAll, composition, ending->requireEnding,
			a_avoidFurniture, budget);

		// Nothing without furniture fits either, so take the furniture one back --
		// a scene that might not start beats no scene at all, and the refusal that
		// set this flag may have been about something else entirely.
		if (!chosen && a_avoidFurniture) {
			logger::info(
				"scenario \"{}\": nothing without furniture fits, so trying one that wants it "
				"after all",
				scenario->id);
			chosen = index.Choose(
				ending->include, excludeAll, composition, ending->requireEnding, false,
				budget);
		}

		// Last rung: stop insisting on a guaranteed climax.
		//
		// Requiring the ending is the right default and a hard requirement is the
		// wrong way to hold it. Measured on this install it recovers athome from
		// 24 candidates to 25 and tender from 22 to 24 -- small here, and the
		// point is the install where it is not: a thin pack set can leave a
		// scenario with a perfectly good match that happens not to be graded, and
		// refusing it buys nothing.
		//
		// It does NOT rescue female+female, which is what it was first proposed
		// for. Two women have 24 positions on this install and NOT ONE of them
		// enters a tree, so there is nothing for any rung to relax TO. What makes
		// f_f playable is the unconstrained path below -- no position named, AAF
		// chooses freely, Rapport still keeps the faces and the aftermath. That
		// is a content gap in AAF's packs, not something selection can fix.
		//
		// Loud, because "it finished somehow" is not what the scenario asked for
		// and the log is where that difference has to be visible.
		if (!chosen && ending->requireEnding) {
			chosen = index.Choose(
				ending->include, excludeAll, composition, false, false, budget);
			if (chosen) {
				out.relaxed = true;
				logger::warn(
					"scenario \"{}\": no {} tree on this install both matches [{}] and reaches a "
					"climax, so relaxing to \"{}\" - it will play out, but nothing guarantees it "
					"finishes",
					scenario->id, composition.empty() ? "any-pair" : composition, ending->include,
					chosen->positionID);
			}
		}

		if (!chosen) {
			// Said out loud, because a scene without a guaranteed ending is exactly
			// what the owner asked to be sure of, and silence here would read as
			// success.
			logger::warn(
				"scenario \"{}\": no {} tree reaches a climax with [{}] on this install, out of "
				"{} indexed ({} with a real ending). The scene will still run, but nothing "
				"guarantees how it finishes",
				scenario->id, composition.empty() ? "any-pair" : composition, ending->include,
				index.Size(), index.WithEnding());
			out.why = "nothing in the catalogue matches";
			return out;
		}

		out.entry = chosen;
		return out;
	}

	std::string Scenarios::PickStartFor(std::string_view a_id, std::uint32_t a_first, std::uint32_t a_second) const
	{
		if (a_id.empty()) {
			return {};
		}
		NamedLock lock{ _lock, "scenarios" };
		const auto picked = SelectLocked(a_id, a_first, a_second, false);
		return picked.entry ? picked.entry->positionID : std::string{};
	}

	std::string Scenarios::ExcludeTagsQuiet(
		std::string_view a_given, std::uint32_t a_first, std::uint32_t a_second, std::string_view a_scenario) const
	{
		const auto before = _filtersSentFor.load();
		auto       tags = ExcludeTagsFor(a_given, a_first, a_second, a_scenario);
		_filtersSentFor.store(before);
		return tags;
	}

	std::string Scenarios::ChooseSceneStart(
		std::string_view a_id, std::uint32_t a_first, std::uint32_t a_second)
	{
		// Every start the bridge makes asks this first, tree or not: whatever an earlier
		// start carried is not this one's. A tree start never sends Rapport's filters, so
		// its [034] must find nothing here to blame.
		_filtersSentFor.store(0);

		NamedLock lock{ _lock, "scenarios" };

		_chosenPosition.clear();
		_chosenSeconds = 0.0f;

		const auto picked = SelectLocked(a_id, a_first, a_second, _avoidFurniture);
		if (!picked.entry) {
			return {};
		}

		const auto* chosen = picked.entry;
		_chosenPosition = chosen->positionID;
		_chosenSeconds = chosen->seconds;
		_treeSteps = chosen->stages;
		_stepsSeen = 0;

		logger::info(
			"scenario \"{}\": starting on \"{}\" - a {}-stage tree ending in a {}{}{}. AAF stages it "
			"from here; Rapport keeps the faces and the aftermath",
			picked.scenario->id, chosen->positionID, chosen->stages,
			TreeIndex::Describe(chosen->ending),
			chosen->climaxTagged
				? ""
				: " that NO position in it is tagged for, so expect no climax face",
			chosen->LengthKnown() ? std::format(" and authored for {:.0f}s", chosen->seconds)
			                      : " of unrecorded length");
		return _chosenPosition;
	}

	// What an addon asks BEFORE it walks two actors across a room: would this
	// scenario play for this pair, and how well?
	//
	// Deliberately the same call the start makes, including its logging -- a
	// pre-flight that takes a cheaper shortcut is a pre-flight that says yes to
	// something the start then refuses.
	Scenarios::Quality Scenarios::Preflight(
		std::string_view a_id, std::uint32_t a_first, std::uint32_t a_second) const
	{
		NamedLock lock{ _lock, "scenarios" };

		const auto picked = SelectLocked(a_id, a_first, a_second, _avoidFurniture);
		if (!picked.scenario) {
			return Quality::kUnknownScenario;
		}
		if (picked.entry) {
			return picked.relaxed ? Quality::kNoGuaranteedEnding : Quality::kGood;
		}

		// A scenario that asks for no tree is not a failure -- quickie is exactly
		// that by design, and AAF picking freely is the intended behaviour. It is
		// simply a weaker promise than a chosen tree.
		return picked.unconstrained ? Quality::kUnconstrained : Quality::kNothingFits;
	}

	void Scenarios::ResolveFaceLocked(
		int a_intensity, std::string_view a_stageID, std::vector<Order>& a_out)
	{
		if (!_running) {
			return;
		}
		const auto act = Expressions::GetSingleton().LiveAct();
		const auto position = Expressions::GetSingleton().LivePosition();
		auto       want = Expressions::FaceForAct(act, position, a_intensity);
		if (want.empty()) {
			return;
		}

		// A ratchet, not a lock. After a climax the intensity never falls again --
		// but the FAMILY still follows the act, so switching to oral afterwards
		// still gets the oral face. Only the level is held.
		//
		// This exists because a tree can climax in the middle and carry on: the
		// stage's own intensity then pulls the face back down to a 1 or a 2, which
		// reads as the orgasm having un-happened. Erring expressive is the cheaper
		// mistake here, exactly as it is for an unrecognised tag.
		if (want == "Rapport_Climax"sv) {
			_climaxSeen = true;
		} else if (_climaxSeen &&
				   (want == "Rapport_Pleasure_1"sv || want == "Rapport_Pleasure_2"sv)) {
			want = "Rapport_Pleasure_3"sv;
		}

		if (want == _faceApplied) {
			return;
		}

		logger::info(
			"scenario \"{}\": stage \"{}\" is at intensity {} and AAF is playing [{}] - face {}",
			_running->id, a_stageID, a_intensity, act, want);
		_faceApplied.assign(want);
		for (const auto formID : { _first, _second }) {
			if (formID != 0) {
				// The oral face on the mouth only; the partner at this stage's pleasure.
				const auto mine = Expressions::FaceFor(_faceApplied, act, position, formID, { _first, _second },
					_climaxSeen ? 3 : a_intensity);
				a_out.push_back(Order{ Order::Kind::kApplyExpression, formID,
					Expressions::VariantFor(mine, formID), {} });
			}
		}

		// Sweat and a flush follow the face, so they inherit the climax ratchet
		// above for free: the level cannot fall back after an orgasm any more than
		// the expression can. Expressions owns which set is on, because it is also
		// what takes it off -- here and in CollectClear, one owner.
		Expressions::GetSingleton().CollectHeat(_faceApplied, _first, _second, a_out);
	}

	void Scenarios::NoteAnimationAdvanced()
	{
		std::vector<Order> outgoing;
		{
			NamedLock lock{ _lock, "scenarios" };
			if (!_running) {
				return;
			}
			if (_treeSteps == 0) {
				// No tree: stages run on the clock -- from the FIRST ANIMATION, not from
				// Begin. AAF's walk takes 8-14 s before it (aaf-under-the-hood), and timing
				// from Begin spent most of stage 0 on two people walking over.
				if (_stepsSeen == 0 && _stage == 0) {
					_stageStartedAt = std::chrono::steady_clock::now();
				}
				_stepsSeen = 1;
				return;
			}

			// The entry animation is step 0 and arrives as one of these too, so the
			// count is of steps TAKEN and the first call leaves us on stage 0.
			const auto step = _stepsSeen;
			if (_stepsSeen < _treeSteps) {
				++_stepsSeen;
			}

			// Spread the scenario's stages over the tree's steps. A 5-stage scenario
			// on a 6-step tree gives the opening stage the extra one:
			//   step 0,1 -> prelude   2 -> oral   3 -> main   4 -> build   5 -> finish
			const auto count = static_cast<std::uint32_t>(_running->stages.size());
			const auto want = static_cast<std::size_t>(
				std::min<std::uint64_t>(count - 1, static_cast<std::uint64_t>(step) * count / _treeSteps));

			logger::info(
				"scenario \"{}\": AAF took tree step {} of {} - stage {} of {}",
				_running->id, step + 1, _treeSteps, want + 1, count);

			if (want > _stage || _stage >= _running->stages.size()) {
				EnterStage(want, outgoing);
			}

			// Immediately, on this same call. The act was updated a line before this
			// one in the native, so by the time we are here _liveAct is already the
			// animation AAF has just moved to -- including its climax tag. Waiting
			// for the next poll would put the face up to three seconds behind the
			// orgasm it is meant to land on.
			const auto at = std::min<std::size_t>(_stage, _running->stages.size() - 1);
			ResolveFaceLocked(_running->stages[at].intensity, _running->stages[at].id, outgoing);
		}
		PapyrusLink::GetSingleton().QueueOrders(outgoing);
	}

	void Scenarios::NoteSceneRefused(std::string_view a_why)
	{
		// The any-pose fallback, before the furniture test's early returns. Only AAF's
		// own "nothing matched" ([034]) says anything about the filters: an actor already
		// busy, or AAF not ready, would otherwise cost the next scene its style.
		if (const auto sent = _filtersSentFor.exchange(0); sent != 0 && a_why.find("[034]") != std::string_view::npos) {
			{
				std::scoped_lock lock{ _anyPoseLock };
				_anyPose.insert(sent);
			}
			logger::warn(
				"scenarios: AAF found nothing with Rapport's filters on ({}) - this pair's next start asks for "
				"nothing and takes any pose, until a scene of theirs starts",
				a_why);
		}

		NamedLock lock{ _lock, "scenarios" };
		if (_chosenPosition.empty() || _avoidFurniture) {
			return;
		}

		// Only when the tree we picked actually wanted a room feature. A refusal
		// for any other reason says nothing about the furniture and should not
		// narrow the catalogue.
		const auto& index = TreeIndex::GetSingleton();
		if (const auto* entry = index.Find(_chosenPosition);
			entry && TreeIndex::NeedsFurniture(*entry)) {
			_avoidFurniture = true;
			logger::warn(
				"scenarios: the scene would not start on \"{}\", which needs furniture that has to "
				"be there already - the next one will ask for none",
				_chosenPosition);
		}
	}

	void Scenarios::NoteSceneStarted(std::uint32_t a_first, std::uint32_t a_second)
	{
		_filtersSentFor.store(0);
		bool back = false;
		{
			std::scoped_lock lock{ _anyPoseLock };
			back = _anyPose.erase(PairKey(a_first, a_second)) > 0;
		}
		if (back) {
			logger::info("scenarios: {:08X} and {:08X} have a scene again - their next start uses Rapport's "
						 "filters again",
				a_first, a_second);
		}

		NamedLock lock{ _lock, "scenarios" };
		_avoidFurniture = false;
	}

	float Scenarios::ChosenSeconds() const
	{
		NamedLock lock{ _lock, "scenarios" };
		return _chosenSeconds;
	}

	void Scenarios::Pump()
	{
		std::vector<Order> outgoing;
		{
			NamedLock lock{ _lock, "scenarios" };
			if (!_running) {
				return;
			}

			// PAST the last stage the scene is still running -- for a long time.
			// Measured: athome's stages finished at 128s, AAF's climax animation
			// began at 140s and the scene ended at 180s. Returning here, which is
			// what this did, abandoned the face for the whole ending, including the
			// orgasm. The story has no more stages to give, so the intensity is
			// pinned at its maximum and the act keeps driving the face.
			const bool past = _stage >= _running->stages.size();
			const int  intensity = past ? 3 : _running->stages[_stage].intensity;
			const std::string_view stageID = past ? "after the last"sv
			                                      : std::string_view{ _running->stages[_stage].id };

			// The face follows the ACT, and the act changes when AAF's tree steps --
			// which is inside a stage, not at its boundary. Resolving only on a
			// stage change is how an orgasm face arrived 63 seconds before the
			// orgasm animation and stayed on for the 103 seconds after it.
			//
			// Cheap: a tag split and a few comparisons, and it only queues an order
			// when the answer actually changed.
			ResolveFaceLocked(intensity, stageID, outgoing);

			// Only when nothing is stepping. A scene on a tree advances on AAF's
			// steps, which is exact; running the clock as well would race it and
			// win sometimes, putting the story ahead of the animation again.
			if (!past && _treeSteps == 0) {
				const auto elapsed = std::chrono::duration<float>{
					std::chrono::steady_clock::now() - _stageStartedAt
				}.count();
				if (elapsed >= _running->stages[_stage].seconds * _stageScale) {
					EnterStage(_stage + 1, outgoing);
				}
			}
		}
		PapyrusLink::GetSingleton().QueueOrders(outgoing);
	}

	void Scenarios::End()
	{
		// However the request ended -- over, refused (NoteSceneRefused has already read
		// it), abandoned by the watchdog, or a load -- what it carried dies with it.
		// _anyPose survives: it is about a PAIR, and only that pair's next scene clears it.
		_filtersSentFor.store(0);

		NamedLock lock{ _lock, "scenarios" };
		if (_running) {
			logger::info("scenario \"{}\": over", _running->id);
		}
		_running = nullptr;
		_stage = 0;
		_option = 0;
		_first = 0;
		_second = 0;

		// The chosen tree dies with the scene. Leaving it behind meant a later,
		// unrelated failure asked "did the position we chose need furniture?" and
		// got the answer for the PREVIOUS scene -- banning furniture on the
		// evidence of a scene that had started perfectly.
		//
		// _avoidFurniture deliberately survives: it is cross-scene by design, and
		// NoteSceneStarted clears it.
		_chosenPosition.clear();
		_chosenSeconds = 0.0f;
		_faceApplied.clear();
		_climaxSeen = false;
		_treeSteps = 0;
		_stepsSeen = 0;
	}
}
