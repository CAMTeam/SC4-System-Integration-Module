// SC4 SIM: the company name tokens of the building query windows, without any game code, so they can be tested without
// the game (tools/company-names-test). Used by CompanyNames.cpp.
#pragma once
#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>

namespace CompanyNameModel
{
	struct Token
	{
		std::string_view name; // as written in the text, without the two '#'
		uint32_t property;     // Uint32 x 3: Type, Group and Instance of the LTEXT with the name (New_Properties.xml)
	};

	inline constexpr std::array<Token, 3> kTokens = { {
		{ "manufacturer_name", 0x14ED080B },         // Manufacturer Name Key
		{ "construction_company_name", 0xF1159F61 }, // Construction Company Name Key
		{ "service_company_name", 0x295DD526 },      // Service Company Name Key
	} };

	// The names of the queried building, in the order of kTokens.
	using Names = std::array<std::string, kTokens.size()>;

	// The name for a token, or nullptr if the token is not one of ours and belongs to the game or to another DLL.
	inline const std::string* Find(const Names& names, std::string_view token)
	{
		for (size_t i = 0; i < kTokens.size(); ++i)
		{
			if (kTokens[i].name == token) return &names[i];
		}
		return nullptr;
	}

	// The labels in front of the names, "Manufactured by" and so on, for windows without a text in every language: the
	// caption of a UI file is read only in the base group of its LTEXT (AGENTS.md, 5.6). The LTEXTs are those of
	// CAM_Power_Query_Locale_<code>.dat (tools/power-query, which checks that the IDs are the same).
	inline constexpr uint32_t kLabelGroup = 0x1F8B8F87;
	inline constexpr size_t kNoCompany = kTokens.size();
	struct Label
	{
		std::string_view name; // as written in the text, without the two '#'
		uint32_t instance;     // LTEXT in kLabelGroup
		size_t company;        // index in kTokens: the label is shown only if that company has a name. Or kNoCompany.
	};
	inline constexpr std::array<Label, 4> kLabels = { {
		{ "manufacturer_label", 0xCE63AFA9, 0 },
		{ "construction_company_label", 0x08C23FE0, 1 },
		{ "service_company_label", 0x2D2525FB, 2 },
		{ "civic_jobs_label", 0xAAD764FD, kNoCompany },
	} };

	// The label for a token, or nullptr if the token is not one of ours.
	inline const Label* FindLabel(std::string_view token)
	{
		for (const Label& label : kLabels)
		{
			if (label.name == token) return &label;
		}
		return nullptr;
	}

	inline bool IsShown(const Label& label, const Names& names)
	{
		return label.company == kNoCompany || !names[label.company].empty();
	}

	// Reads the three names of a building. The callbacks:
	//   readKey(property):     std::optional of the LTEXT key, empty if the building does not have the property;
	//   loadText(key):         std::optional of the text in the game's language, empty if there is no such LTEXT;
	//   reportMissing(token):  the building names an LTEXT that does not exist.
	// A name that cannot be read is empty, so the window shows nothing instead of the token.
	template <typename ReadKey, typename LoadText, typename ReportMissing>
	Names Read(ReadKey readKey, LoadText loadText, ReportMissing reportMissing)
	{
		Names names;
		for (size_t i = 0; i < kTokens.size(); ++i)
		{
			const auto key = readKey(kTokens[i].property);
			if (!key) continue;
			const std::optional<std::string> text = loadText(*key);
			if (text) names[i] = *text;
			else reportMissing(kTokens[i]);
		}
		return names;
	}
}
