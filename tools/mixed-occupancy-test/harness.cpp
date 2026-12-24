// Test of src/mixed/MixedOccupancyModel.cpp without the game. See README.md.
#include "MixedOccupancyModel.h"

#include <cstdint>
#include <cstdio>
#include <initializer_list>

using namespace MixedOccupancyModel;

namespace
{
	int failures = 0;

	void Check(bool ok, const char* what)
	{
		std::printf("%s  %s\n", ok ? "ok  " : "FAIL", what);
		if (!ok) ++failures;
	}

	struct Entry { uint32_t type; uint16_t capacity; };

	bool IsMixed(uint32_t purpose, std::initializer_list<Entry> entries)
	{
		ClassMix mix;
		for (const Entry& entry : entries) mix.Add(entry.type, entry.capacity);
		return mix.IsMixed(purpose);
	}

	void TestClasses()
	{
		Check(ClassOf(kResidentialMediumWealth) == OccupantClass::Residential, "R$$ is residential");
		Check(ClassOf(kOfficeHighWealth) == OccupantClass::Commercial, "CO$$$ is commercial");
		Check(ClassOf(kIndustrialAgriculture) == OccupantClass::Industrial, "I-A is industrial");
		Check(ClassOf(0x3310) == OccupantClass::None, "CO$ is not a developer type of the game");
		Check(WealthOf(kServicesHighWealth) == 3 && WealthOf(kIndustrialProcessing) == 2 && WealthOf(kIndustrialHighTech) == 3,
			"wealth of CS$$$, I-D and I-HT");
		Check(ClassOfZone(3) == OccupantClass::Residential && ClassOfZone(4) == OccupantClass::Commercial
			&& ClassOfZone(9) == OccupantClass::Industrial && ClassOfZone(0) == OccupantClass::None
			&& ClassOfZone(10) == OccupantClass::None, "class of the zone types");
	}

	void TestMix()
	{
		constexpr uint32_t kResidence = kPurposeResidence, kTourism = 4;
		for (uint32_t purpose : { kPurposeAgriculture, kPurposeProcessing, kPurposeManufacturing, kPurposeHighTech })
		{
			Check(IsMixed(purpose, { { kIndustrialManufacturing, 80 }, { kServicesMediumWealth, 10 } }), "industry and shops are mixed");
		}
		Check(IsMixed(kPurposeOffice, { { kOfficeMediumWealth, 80 }, { kResidentialMediumWealth, 9 }, { kIndustrialManufacturing, 5 } }),
			"the three classes together are mixed");
		Check(IsMixed(kResidence, { { kResidentialMediumWealth, 80 }, { kServicesMediumWealth, 10 } }), "flats and shops are mixed");
		Check(!IsMixed(kResidence, { { kResidentialMediumWealth, 80 }, { kResidentialHighWealth, 10 } }), "one class is not mixed");
		Check(!IsMixed(kResidence, { { kResidentialMediumWealth, 80 }, { kServicesMediumWealth, 0 } }), "a zero capacity does not count");
		Check(!IsMixed(kResidence, { { kResidentialMediumWealth, 80 }, { kServicesMediumWealth, 10 }, { 0x3310, 5 } }),
			"an unknown type excludes the building");
		Check(!IsMixed(kTourism, { { kResidentialMediumWealth, 80 }, { kServicesMediumWealth, 10 } }), "Tourism is never mixed");
	}

	void TestCensus()
	{
		SecondaryCensus census(OccupantClass::Residential);
		Check(!census.Accepts(kResidentialLowWealth) && !census.Accepts(0x3310) && census.Accepts(kServicesMediumWealth),
			"only the secondary classes enter the census");
		census.Consider(kServicesMediumWealth, 10.0f, false);
		census.Consider(kOfficeMediumWealth, 30.0f, false);
		Check(census.Best(OccupantClass::Commercial).type == kOfficeMediumWealth, "an empty class counts its largest type");
		census.Consider(kServicesMediumWealth, 10.0f, true);
		census.Consider(kOfficeMediumWealth, 40.0f, false);
		Check(census.Best(OccupantClass::Commercial).type == kServicesMediumWealth, "the type that moved in wins");
		Check(!census.Best(OccupantClass::Industrial).valid, "no industry, no candidate");

		constexpr float kScale = 0.0199601f; // 0x00AB0E84
		Check(CensusBand(0.0f, kScale) == 1 && CensusBand(100.0f, kScale) == 2 && CensusBand(255.0f, kScale) == 4, "education bands");
		Check(ResidentialBandKey(kResidentialMediumWealth, 3) == 0x2123, "band key of R$$");
		Check(JobKey(kServicesMediumWealth) == 0x3121 && JobKey(kIndustrialHighTech) == 0x4401, "job keys of CS$$ and I-HT");
		Check(ResidentialTotalKey(kResidentialMediumWealth) == 0x1021, "total key of R$$");
	}

	void TestTrips()
	{
		Check(CountCommuters(100, 0.455f) == 45, "commuters are rounded down");
		Check(CountCommuters(1, 0.1f) == 1, "at least one commuter");
		Check(CountFreight(10, 0.25f) == 3, "freight is rounded up");
		Check(CountFreight(0xFFFFF, 1.0f) == 0xFFFF, "freight is limited to 16 bits");

		const float split[3] = { 0.5f, 0.25f, 0.25f };
		uint16_t many[3] = {};
		SplitCommuters(100, split, 0, 100.0f, many);
		Check(many[0] == 50 && many[1] == 25 && many[2] == 25, "50 commuters or more follow the split");
		uint16_t few[3] = {};
		SplitCommuters(49, split, 60, 100.0f, few);
		Check(few[0] == 0 && few[1] == 49 && few[2] == 0, "fewer than 50 go to the job wealth picked by the lot");
		uint16_t none[3] = {};
		SplitCommuters(49, split, 200, 100.0f, none);
		Check(none[0] + none[1] + none[2] == 0, "a pick beyond the split gives no trips, as in the game");
	}
}

int main()
{
	TestClasses();
	TestMix();
	TestCensus();
	TestTrips();
	std::printf("failures: %d\n", failures);
	return failures == 0 ? 0 : 1;
}
