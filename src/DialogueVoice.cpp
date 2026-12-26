#include "DialogueVoice.h"

#include "FaceAuthority.h"
#include "Moans.h"
#include "Voices.h"

namespace RP::DialogueVoice
{
	namespace
	{
		// 1.10.163, measured 2026-09-25 (capstone over Fallout4.exe): the only call to the voice
		// path builder, and the builder itself. Rapport refuses every other runtime at load.
		constexpr std::uintptr_t kCallSite = 0xCA1CCB;
		constexpr std::uintptr_t kBuilder = 0x6135D0;
		constexpr std::size_t    kPathSize = 0x104;   // the caller's buffer (memset 0x104 before the call)
		constexpr std::string_view kPrefix = "Data\\Sound\\Voice\\";

		// (response, path out, voice type, the response's topic data, the INFO) -> built.
		using Build_t = bool(void*, char*, RE::BGSVoiceType*, void*, RE::TESTopicInfo*);
		REL::Relocation<Build_t> g_build;

		// Plugins whose dialogue AAF plays during scenes (topicData sources), lowercase. Written once at
		// data ready, before any line is spoken; read-only after g_topicsReady.
		std::unordered_set<std::string> g_scenePlugins;
		std::atomic_bool                g_topicsReady{ false };
		constexpr std::string_view      kMuted = "Data\\Sound\\Voice\\Rapport.esp\\_muted\\line.wav";

		[[nodiscard]] std::string LowerText(std::string_view a_text)
		{
			std::string out{ a_text };
			for (auto& c : out) {
				c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
			}
			return out;
		}

		std::mutex                      g_saidLock;
		std::unordered_set<std::string> g_said;   // one log line per voice type AND line

		// Per line, not per voice type: the first run logged the Mayor's wordless "..." greeting and
		// then nothing, so whether his next line borrowed could not be read (2026-09-25).
		void SayOnce(const RE::BGSVoiceType* a_voice, std::string_view a_path, std::string_view a_what)
		{
			const auto id = a_voice ? a_voice->GetFormID() : 0u;
			const auto file = a_path.substr(a_path.find_last_of('\\') + 1);
			{
				std::scoped_lock lock{ g_saidLock };
				if (g_said.size() > 4096 || !g_said.insert(std::format("{:08X}{}", id, file)).second) {
					return;
				}
			}
			logger::info("dialogue voice: {:08X} ({}) line {} - {}", id, a_voice ? a_voice->GetFormEditorID() : "?", file,
				a_what);
		}

		// The plugin folder of a path the builder made, or "" if it is not that shape.
		[[nodiscard]] std::string_view PluginOf(std::string_view a_path)
		{
			if (a_path.size() <= kPrefix.size() || _strnicmp(a_path.data(), kPrefix.data(), kPrefix.size()) != 0) {
				return {};
			}
			const auto rest = a_path.substr(kPrefix.size());
			const auto end = rest.find('\\');
			return end == std::string_view::npos ? std::string_view{} : rest.substr(0, end);
		}

		// The engine names the .wav and loads the .fuz or .xwm beside it.
		[[nodiscard]] bool HasAudio(std::string_view a_path)
		{
			std::error_code ec;
			std::filesystem::path path{ a_path };
			for (const auto* ext : { ".fuz", ".xwm", ".wav" }) {
				path.replace_extension(ext);
				if (std::filesystem::exists(path, ec)) {
					return true;
				}
			}
			return false;
		}

		// Female, male or unknown (-1) by the BODY: AAF's gender override keywords (AAF.esm
		// 0x0121BC female, 0x0121BB male) -- a Servitron wears one with her abdomen, and her
		// record says male whatever she wears. Without a keyword, the record's sex.
		// Female, male or unknown (-1) by the BODY worn (Compat::RoleSex): a Servitron's record
		// says male whatever she wears.
		[[nodiscard]] int BodySex(RE::Actor* a_actor)
		{
			const auto sex = RP::Compat::RoleSex(a_actor);
			return sex < 0 ? -1 : sex;
		}

		// Who is saying this line: the actor talking to the player whose voice type it is. The
		// voice path builder is told the voice type, not the speaker; dialogue is the player's,
		// so the speaker is among the simulated actors flagged talking to the player.
		[[nodiscard]] RE::Actor* SpeakerWith(const RE::BGSVoiceType* a_voice)
		{
			auto* lists = RE::ProcessLists::GetSingleton();
			if (!lists) {
				return nullptr;
			}
			for (const auto& handle : lists->highActorHandles) {
				auto  ptr = handle.get();
				auto* actor = ptr.get();
				auto* npc = actor ? actor->GetNPC() : nullptr;
				if (npc && actor->talkingToPlayer && npc->voiceType == a_voice) {
					return actor;
				}
			}
			return nullptr;
		}

		bool Thunk(void* a_response, char* a_path, RE::BGSVoiceType* a_voice, void* a_topic, RE::TESTopicInfo* a_info)
		{
			const bool built = g_build(a_response, a_path, a_voice, a_topic, a_info);
			if (!built || !a_path || !*a_path || !a_voice) {
				return built;
			}
			try {
				const std::string_view path{ a_path };
				// A scene sound from another mod while ours are on: no file, no sound.
				if (g_topicsReady.load() && !g_scenePlugins.empty() && FaceAuthority::GetSingleton().SoundOverride() &&
					g_scenePlugins.contains(LowerText(PluginOf(path)))) {
					// Only while Anatomy is measuring contact and Rapport voices it: a strap-on or a
					// toy gives no body events, and muting the pack then left the scene silent.
					if (Moans::GetSingleton().BodyHeardWithin(20000)) {
						SayOnce(a_voice, path, "muted - an AAF scene topic, and Anatomy's sex sounds are on");
						strcpy_s(a_path, kPathSize, kMuted.data());
						return built;
					}
					SayOnce(a_voice, path, "kept - no body contact from Anatomy for 20 s (a strap-on or a toy?), so the pack voices it");
					return built;
				}
				auto&                  voices = Voices::GetSingleton();
				if (!voices.IsDialoguePlugin(PluginOf(path)) || HasAudio(path)) {
					return built;
				}
				auto as = voices.DialogueBorrow(a_voice->GetFormID());
				if (const auto [female, male] = voices.DialogueBySex(a_voice->GetFormID()); female || male) {
					// By the body worn (owner, 2026-10-08: Servitrons borrow a human voice for now,
					// a woman's with the female abdomen). Unknown speaker: the female one.
					auto*      speaker = SpeakerWith(a_voice);
					const auto sex = speaker ? BodySex(speaker) : 1;
					as = sex == 0 ? (male ? male : female) : (female ? female : male);
				}
				if (!as) {
					// A mod's voice type the maps never measured: the sex default, as barks get.
					if (auto* speaker = SpeakerWith(a_voice)) {
						as = voices.DialogueDefault(a_voice->GetFormID(), speaker, BodySex(speaker));
					}
				}
				auto*      borrowed = as ? RE::TESForm::GetFormByID<RE::BGSVoiceType>(as) : nullptr;
				if (!borrowed) {
					SayOnce(a_voice, path, "no file of its own and nothing to borrow - subtitle only");
					return built;
				}
				char alt[kPathSize]{};
				if (!g_build(a_response, alt, borrowed, a_topic, a_info) || !HasAudio(alt)) {
					SayOnce(a_voice, path, std::format("borrows {} but that has no file here either - subtitle only",
											   borrowed->GetFormEditorID()));
					return built;
				}
				SayOnce(a_voice, path, std::format("speaks it as {}", borrowed->GetFormEditorID()));
				strcpy_s(a_path, kPathSize, alt);
			} catch (const std::exception& e) {
				logger::error("dialogue voice: {} - the engine's own path kept", e.what());
			}
			return built;
		}
	}

	void LoadSceneTopics()
	{
		const auto attr = [](std::string_view a_element, std::string_view a_name) -> std::string {
			const auto key = std::string{ " " } + std::string{ a_name } + "=\"";
			const auto at = a_element.find(key);
			if (at == std::string_view::npos) {
				return {};
			}
			const auto from = at + key.size();
			const auto to = a_element.find('"', from);
			return to == std::string_view::npos ? std::string{} : std::string{ a_element.substr(from, to - from) };
		};
		const auto excluded = [](const std::string& a_plugin) {
			static constexpr std::array<std::string_view, 9> kKeep{ "fallout4.esm", "rapport.esp", "rapport_moisturizer.esp",
				"overture.esp", "chemistry.esp", "anatomy.esp", "silhouette.esp", "aaf.esm", "aafthemes.esl" };
			return a_plugin.starts_with("dlc") || a_plugin.starts_with("cc") ||
			       std::ranges::find(kKeep, std::string_view{ a_plugin }) != kKeep.end();
		};
		std::unordered_set<std::string> plugins;
		std::size_t                     files = 0;
		std::error_code                 ec;
		for (const auto& entry : std::filesystem::directory_iterator{ "Data\\AAF", ec }) {
			const auto name = LowerText(entry.path().filename().string());
			if (!name.ends_with(".xml") || name.find("topicdata") == std::string::npos) {
				continue;
			}
			std::ifstream file{ entry.path(), std::ios::binary };
			if (!file) {
				continue;
			}
			++files;
			const std::string text{ std::istreambuf_iterator<char>{ file }, std::istreambuf_iterator<char>{} };
			std::string fallback;
			if (const auto at = text.find("<defaults"); at != std::string::npos) {
				fallback = attr(std::string_view{ text }.substr(at, text.find('>', at) - at), "source");
			}
			for (auto at = text.find("<topic "); at != std::string::npos; at = text.find("<topic ", at + 1)) {
				const auto element = std::string_view{ text }.substr(at, text.find('>', at) - at);
				auto       source = attr(element, "source");
				if (source.empty()) {
					source = fallback;
				}
				if (auto plugin = LowerText(source); !plugin.empty() && !excluded(plugin)) {
					plugins.insert(std::move(plugin));
				}
			}
		}
		g_scenePlugins = std::move(plugins);
		g_topicsReady.store(true);
		std::string named;
		for (const auto& plugin : g_scenePlugins) {
			named += (named.empty() ? "" : ", ") + plugin;
		}
		logger::info("dialogue voice: {} AAF topicData file(s); scene dialogue from [{}] is silent while Anatomy's sex "
					 "sounds are on",
			files, named.empty() ? "nothing" : named);
	}

#ifdef RP_RUNTIME_DATABASE
	namespace
	{
		// Runtime Database: the response set-up that owns the call, and the builder it calls, by
		// Address Library id. OG ids from anatomy-specialist's addrlib.py (0xCA1BF0 is 755245,
		// 0x6135D0 is 506618). AE ids proven 2026-09-26:
		//   builder 2208307 -- the only function in AE 1.11.240 that references "Data\Sound\Voice"
		//     (as OG's 0x6135D0 is the only one in OG), same prologue and argument order, same
		//     0xFE light-form test, same vtable call at +0x1D0, the path appended in 0x104 steps
		//     (the caller's buffer); f4rd-runtime.bin holds it (1.11.240 0x694A90, NG 0x640DD0);
		//   owner 2227131 -- the builder's only direct caller in AE (the call at 0xBAE70D, inside
		//     0xBAE620), as 0xCA1CCB is OG's only one; f4rd-runtime.bin holds it too.
		constexpr std::uint64_t kOwnerOG = 755245;
		constexpr std::uint64_t kBuilderOG = 506618;
		constexpr std::uint64_t kOwnerAE = 2227131;
		constexpr std::uint64_t kBuilderAE = 2208307;

		// Where the call is, and where it must go, or nothing. Every step REPORTS a miss:
		// a plain REL::ID would stop the game on an unknown id.
		[[nodiscard]] std::optional<std::pair<std::uintptr_t, std::uintptr_t>> Locate()
		{
			if (REL::Module::get().is_og()) {
				// OG is one executable, measured (capstone, 2026-09-25): its offsets stand, and the
				// byte check below still runs. resolve_callsites WOULD find the call too -- the owner is
				// split (a 71-byte first .pdata chunk, the call in the chained one), but RD follows the
				// chain to the root and scans every chunk of it (logical_function_scopes, read
				// 2026-09-26) -- yet that path has not run on OG, and the measured one has.
				const auto base = REL::Module::get().base();
				return std::pair{ base + kCallSite, base + kBuilder };
			}
			const REL::ID owner{ kOwnerOG, kOwnerAE };
			const REL::ID builder{ kBuilderOG, kBuilderAE };
			const auto    target = REL::IDDatabase::get().resolve(builder);
			if (!target) {
				logger::warn("dialogue voice: the voice path builder has no address on this game version ({}) - "
							 "not hooked, so unrendered voices stay subtitle-only",
					REL::id_resolve_status_text(target.status));
				return std::nullopt;
			}
			const auto calls = REL::resolve_callsites(owner, builder);
			if (calls.rvas.size() != 1) {
				logger::warn("dialogue voice: found {} calls to the voice path builder where one was expected ({}) - "
							 "not hooked, so unrendered voices stay subtitle-only",
					calls.rvas.size(), REL::id_resolve_status_text(calls.status));
				return std::nullopt;
			}
			const auto base = REL::Module::get().base();
			return std::pair{ base + calls.rvas.front(), base + *target.rva };
		}
	}
#endif

	void Install()
	{
#ifdef RP_RUNTIME_DATABASE
		const auto located = Locate();
		if (!located) {
			return;
		}
		const auto [siteAddress, builderAddress] = *located;
#else
		const REL::Relocation<std::uintptr_t> site{ REL::Offset(kCallSite) };
		const REL::Relocation<std::uintptr_t> builder{ REL::Offset(kBuilder) };
		const auto                            siteAddress = site.address();
		const auto                            builderAddress = builder.address();
#endif
		// Checked again byte by byte, whichever way the addresses were found: a direct
		// E8 call whose target is the builder, or no hook.
		const auto*  bytes = reinterpret_cast<const std::uint8_t*>(siteAddress);
		std::int32_t rel = 0;
		std::memcpy(&rel, bytes + 1, sizeof(rel));
		if (bytes[0] != 0xE8 || siteAddress + 5 + rel != builderAddress) {
			logger::warn("dialogue voice: the call at +{:X} is not the voice path builder this build knows - "
						 "not hooked, so unrendered voices stay subtitle-only",
				siteAddress - REL::Module::get().base());
			return;
		}
		auto& trampoline = F4SE::GetTrampoline();
		g_build = trampoline.write_call<5>(siteAddress, Thunk);
		logger::info("dialogue voice: hooked the voice path builder - dialogue plugins' lines borrow a voice "
					 "when the speaker's own has no file");
	}
}
