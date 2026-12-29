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
