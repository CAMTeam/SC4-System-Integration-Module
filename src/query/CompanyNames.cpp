////////////////////////////////////////////////////////////////////////////
//
// SC4 SIM: company names in the building query windows.
//
// A text of the game can show a property of an exemplar without Lua, but only a number: #d:<property># and
// #m:<property># are resolved by a function (0x0078EAC0, source: disasm of 1.1.641) that refuses strings, and that the
// game adds only while it prepares the name and description of an item, not for the query windows. So the manufacturer
// of a building could only be shown with a Lua table, one entry per company, and every window had to name its company.
//
// This module adds three tokens for the texts and captions of a building query window:
//
//   #manufacturer_name#          property 0x14ED080B, Manufacturer Name Key
//   #construction_company_name#  property 0xF1159F61, Construction Company Name Key
//   #service_company_name#       property 0x295DD526, Service Company Name Key
//
// and four labels, translated in every language of the game, for the windows of tools/power-query:
//
//   #manufacturer_label#, #construction_company_label#, #service_company_label#   empty if the building has no such name
//   #civic_jobs_label#
//
// Each property is the key (Type, Group, Instance) of an LTEXT, like the game's User Visible Name Key (0x8A416A99), so
// the name can be translated and one window can serve many buildings. The name may contain other tokens, such as #city#.
//
// How it works: sc4-query-ui-hooks tells its subscribers when a building query opens and closes. Before the window is
// built, the three names of the building are read and a callback for unknown tokens is added to the game's string
// detokenizer; after the window is shown the callback is removed. The names are read as the game reads a User Visible
// Name Key (0x00603220 and 0x00603040, source: disasm): the LTEXT of the game's language, else the one of the base
// group, then the detokenizer for the tokens inside it. No game code is patched and no address is used.
//
// Confidence: probable. The interfaces are those of gzcom-dll that sc4-query-ui-hooks uses for its own tokens; not yet
// tested in the game.
//
////////////////////////////////////////////////////////////////////////////

#include "CompanyNames.h"
#include "CompanyNameModel.h"
#include "SimLog.h"
#include "QueryUIHooks/cIBuildingQueryDialogHookTarget.h"
#include "QueryUIHooks/cIBuildingQueryHookServer.h"

#include "cIGZCOM.h"
#include "cIGZMessage2.h"
#include "cIGZString.h"
#include "cISC4App.h"
#include "cISC4Occupant.h"
#include "cISCPropertyHolder.h"
#include "cISCStringDetokenizer.h"
#include "cRZAutoRefCount.h"
#include "cRZBaseString.h"
#include "GZServPtrs.h"
#include "SCPropertyUtil.h"
#include "StringResourceKey.h"
#include "StringResourceManager.h"

#include <Windows.h>
#include <cwctype>
#include <filesystem>
#include <optional>
#include <string>

EXTERN_C IMAGE_DOS_HEADER __ImageBase;

namespace
{
	constexpr uint32_t kMsgPostCityInit = 0x26D31EC1;
	constexpr uint32_t kMsgPreCityShutdown = 0x26D31EC2;

	bool enabled = true;

	cISCStringDetokenizer* Detokenizer()
	{
		cISC4AppPtr app;
		return app ? app->GetStringDetokenizer() : nullptr;
	}

	std::optional<std::string> LoadName(cISCStringDetokenizer& detokenizer, const StringResourceKey& key)
	{
		cRZAutoRefCount<cIGZString> text;
		if (!StringResourceManager::GetLocalizedString(key, text)) return std::nullopt;
		cRZBaseString name;
		// False means that some token is unknown: the others are resolved anyway, and the game keeps that text too.
		detokenizer.Detokenize(*text, name);
		return std::string(name.ToChar());
	}

	CompanyNameModel::Names ReadNames(cISCStringDetokenizer& detokenizer, cISC4Occupant* occupant)
	{
		const cISCPropertyHolder* const properties = occupant ? occupant->AsPropertyHolder() : nullptr;
		if (!properties) return {};
		return CompanyNameModel::Read(
			[&](uint32_t property) -> std::optional<StringResourceKey>
			{
				StringResourceKey key;
				if (SCPropertyUtil::GetPropertyValue(properties, property, key))
				{
					// 0, 0 is "no name": PIM-X writes it as a placeholder (New_Properties.xml).
					if (key.groupID == 0 && key.instanceID == 0) return std::nullopt;
					return key;
				}
				if (properties->HasProperty(property))
				{
					SimLog::Write(SimLog::Level::Warning, "CompanyNames: property 0x%08X of the queried building is not an LTEXT key "
						"(Uint32 x 3: 0x2026960B, Group, Instance).", property);
				}
				return std::nullopt;
			},
			[&](const StringResourceKey& key) { return LoadName(detokenizer, key); },
			[](const CompanyNameModel::Token& token)
			{
				SimLog::Write(SimLog::Level::Warning, "CompanyNames: the text of property 0x%08X of the queried building does not exist.",
					token.property);
			});
	}

	bool missingLabelLogged = false;

	// Empty when the text is missing, so the window does not show the token.
	void WriteLabel(const CompanyNameModel::Label& label, const CompanyNameModel::Names& names, cIGZString& value)
	{
		value.FromChar("");
		if (!CompanyNameModel::IsShown(label, names)) return;
		cRZAutoRefCount<cIGZString> text;
		if (StringResourceManager::GetLocalizedString(StringResourceKey(CompanyNameModel::kLabelGroup, label.instance), text))
		{
			value.FromChar(text->ToChar());
		}
		else if (!missingLabelLogged)
		{
			missingLabelLogged = true; // once is enough: every query asks for the same labels
			SimLog::Write(SimLog::Level::Warning, "CompanyNames: label 0x%08X 0x%08X not found: CAM_Power_Query_Locale_en.dat is missing.",
				CompanyNameModel::kLabelGroup, label.instance);
		}
	}

	// The game calls it for a token that it does not know. True: the token is ours and `value` is its text.
	bool ReplaceToken(cIGZString const& token, cIGZString& value, void* context)
	{
		const auto* const names = static_cast<const CompanyNameModel::Names*>(context);
		const std::string_view tokenName(token.Data(), token.Strlen());
		if (const CompanyNameModel::Label* const label = CompanyNameModel::FindLabel(tokenName))
		{
			WriteLabel(*label, *names, value);
			return true;
		}
		const std::string* const name = CompanyNameModel::Find(*names, tokenName);
		if (!name) return false;
		value.FromChar(name->c_str());
		return true;
	}

	class QueryTarget final : public cIBuildingQueryDialogHookTarget
	{
	public:
		bool QueryInterface(uint32_t riid, void** ppvObj) override
		{
			if (riid == GZIID_cIBuildingQueryHookTarget || riid == GZIID_cIGZUnknown)
			{
				*ppvObj = static_cast<cIBuildingQueryDialogHookTarget*>(this);
				AddRef();
				return true;
			}
			return false;
		}
		uint32_t AddRef() override { return ++refCount; }
		uint32_t Release() override { return refCount > 0 ? --refCount : 0; }

		void BeforeDialogShown(cISC4Occupant* occupant) override
		{
			cISCStringDetokenizer* const detokenizer = Detokenizer();
			if (!detokenizer) return;
			names = ReadNames(*detokenizer, occupant);
			detokenizer->AddUnknownTokenReplacementMethod(&ReplaceToken, &names, true);
		}

		void AfterDialogShown(cISC4Occupant*) override
		{
			if (cISCStringDetokenizer* const detokenizer = Detokenizer())
			{
				detokenizer->AddUnknownTokenReplacementMethod(&ReplaceToken, &names, false);
			}
		}

	private:
		uint32_t refCount = 0;
		CompanyNameModel::Names names; // the callback's context: valid as long as the DLL
	};

	QueryTarget queryTarget;
	bool registered = false;

	bool GetHookServer(cRZAutoRefCount<cIBuildingQueryHookServer>& server)
	{
		cIGZCOM* const com = GZCOM();
		return com && com->GetClassObject(GZCLSID_cIBuildingQueryHookServer, GZIID_cIBuildingQueryHookServer, server.AsPPVoid());
	}

	void Register()
	{
		cRZAutoRefCount<cIBuildingQueryHookServer> server;
		registered = GetHookServer(server) && server->AddNotification(&queryTarget);
		if (registered) SimLog::Write(SimLog::Level::Info, "CompanyNames: company name tokens available in the building queries.");
		else SimLog::Write(SimLog::Level::Warning, "CompanyNames: SC4QueryUIHooks.dll not found: the building queries show no company names.");
	}

	void Unregister()
	{
		if (!registered) return;
		cRZAutoRefCount<cIBuildingQueryHookServer> server;
		if (GetHookServer(server)) server->RemoveNotification(&queryTarget);
		registered = false;
	}
}

void CompanyNames::OnStart()
{
	wchar_t modulePath[MAX_PATH]{};
	if (GetModuleFileNameW(reinterpret_cast<HMODULE>(&__ImageBase), modulePath, MAX_PATH) == 0) return;
	const std::filesystem::path ini = std::filesystem::path(modulePath).replace_filename(L"SC4SIM.ini");

	wchar_t value[16]{};
	GetPrivateProfileStringW(L"CompanyNames", L"Enabled", L"true", value, 16, ini.c_str());
	std::wstring text(value);
	for (wchar_t& c : text) c = static_cast<wchar_t>(std::towlower(c));
	enabled = !(text == L"false" || text == L"0" || text == L"no" || text == L"off");
	if (!enabled) SimLog::Write(SimLog::Level::Info, "CompanyNames: off.");
}

void CompanyNames::DoMessage(cIGZMessage2* message)
{
	if (!enabled) return;
	const uint32_t type = message->GetType();
	if (type == kMsgPostCityInit) Register();
	else if (type == kMsgPreCityShutdown) Unregister();
}
