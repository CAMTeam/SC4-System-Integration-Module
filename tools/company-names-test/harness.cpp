// Test of src/query/CompanyNameModel.h without the game. See README.md.
#include "CompanyNameModel.h"

#include <cstdio>
#include <map>
#include <set>

namespace
{
	using namespace CompanyNameModel;
	int failures = 0;

	void Check(bool ok, const char* what)
	{
		std::printf("%s  %s\n", ok ? "ok  " : "FAIL", what);
		if (!ok) ++failures;
	}

	struct Result { Names names; std::set<uint32_t> missing; };

	// `keys`: property -> LTEXT of the building; `texts`: LTEXT -> name.
	Result ReadBuilding(const std::map<uint32_t, int>& keys, const std::map<int, std::string>& texts)
	{
		Result result;
		result.names = Read(
			[&](uint32_t property) { const auto it = keys.find(property); return it == keys.end() ? std::optional<int>() : it->second; },
			[&](int key) { const auto it = texts.find(key); return it == texts.end() ? std::optional<std::string>() : it->second; },
			[&](const Token& token) { result.missing.insert(token.property); });
		return result;
	}

	bool Shows(const Names& names, std::string_view token, std::string_view text)
	{
		const std::string* const name = Find(names, token);
		return name && *name == text;
	}

	void TestNames()
	{
		const std::map<int, std::string> texts = { { 1, "Maxis Corporation" }, { 2, "SINGO" }, { 3, "" } };
		const Result all = ReadBuilding({ { 0x14ED080B, 1 }, { 0xF1159F61, 1 }, { 0x295DD526, 2 } }, texts);
		Check(Shows(all.names, "manufacturer_name", "Maxis Corporation"), "manufacturer from its property");
		Check(Shows(all.names, "construction_company_name", "Maxis Corporation"), "construction company from its property");
		Check(Shows(all.names, "service_company_name", "SINGO"), "service company from its property");
		Check(all.missing.empty(), "nothing reported when every text exists");

		const Result none = ReadBuilding({}, texts);
		Check(Shows(none.names, "manufacturer_name", ""), "no property: empty name, not the token");
		Check(none.missing.empty(), "no property is not an error");

		const Result missing = ReadBuilding({ { 0x14ED080B, 9 }, { 0x295DD526, 3 } }, texts);
		Check(Shows(missing.names, "manufacturer_name", ""), "missing text: empty name");
		Check(missing.missing == std::set<uint32_t>{ 0x14ED080B }, "only the missing text is reported, not the empty one");
	}

	void TestLabels()
	{
		const Names names{ "Maxis Corporation", "", "SINGO" };
		const Label* const manufacturer = FindLabel("manufacturer_label");
		const Label* const construction = FindLabel("construction_company_label");
		const Label* const service = FindLabel("service_company_label");
		const Label* const jobs = FindLabel("civic_jobs_label");
		Check(manufacturer && construction && service && jobs, "the four labels are ours");
		if (!manufacturer || !construction || !service || !jobs) return;
		Check(IsShown(*manufacturer, names), "label of a company with a name");
		Check(!IsShown(*construction, names), "no label for a company without a name");
		Check(IsShown(*service, names), "each label looks at its own company");
		Check(IsShown(*jobs, Names{}), "the label of the jobs needs no company");
		Check(FindLabel("manufacturer_name") == nullptr, "a name is not a label");
		Check(Find(names, "manufacturer_label") == nullptr, "a label is not a name");
		Check(FindLabel("city") == nullptr, "a label that is not ours is left to the game");
	}

	void TestOtherTokens()
	{
		const Names names{ "a", "b", "c" };
		for (const char* token : { "", "city", "manufacturer", "manufacturer_name2", "Manufacturer_Name", "company_name.ID_01" })
		{
			Check(Find(names, token) == nullptr, "a token that is not ours is left to the game");
		}
	}
}

int main()
{
	TestNames();
	TestLabels();
	TestOtherTokens();
	std::printf("failures: %d\n", failures);
	return failures == 0 ? 0 : 1;
}
