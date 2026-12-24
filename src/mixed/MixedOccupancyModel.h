// SC4 SIM: the rules and formulas of the mixed occupancy, without any game code, so they can be tested without the
// game (tools/mixed-occupancy-test). MixedOccupancy.cpp reads the game and applies them.
// Confidence: probable. The formulas are read from the disassembly; the addresses are in docs/mixed-occupancy.md.
#pragma once
#include <cstdint>

namespace MixedOccupancyModel
{
	// The twelve developer types of the game (cISC4BuildingDevelopmentSimulator::DeveloperType in gzcom-dll).
	constexpr uint32_t kResidentialLowWealth = 0x1010;
	constexpr uint32_t kResidentialMediumWealth = 0x1020;
	constexpr uint32_t kResidentialHighWealth = 0x1030;
	constexpr uint32_t kServicesLowWealth = 0x3110;
	constexpr uint32_t kServicesMediumWealth = 0x3120;
	constexpr uint32_t kServicesHighWealth = 0x3130;
	constexpr uint32_t kOfficeMediumWealth = 0x3320;
	constexpr uint32_t kOfficeHighWealth = 0x3330;
	constexpr uint32_t kIndustrialAgriculture = 0x4100;
	constexpr uint32_t kIndustrialProcessing = 0x4200; // dirty industry
	constexpr uint32_t kIndustrialManufacturing = 0x4300;
	constexpr uint32_t kIndustrialHighTech = 0x4400;

	// The Purpose values (0x27812833) that can be mixed (cISC4BuildingOccupant::PurposeType).
	constexpr uint32_t kPurposeResidence = 1;
	constexpr uint32_t kPurposeServices = 2;
	constexpr uint32_t kPurposeOffice = 3;
	constexpr uint32_t kPurposeAgriculture = 5;
	constexpr uint32_t kPurposeProcessing = 6;
	constexpr uint32_t kPurposeManufacturing = 7;
	constexpr uint32_t kPurposeHighTech = 8;

	// The R, C and I zones, three in a row for each class (cISC4ZoneManager::ZoneType).
	constexpr uint32_t kZoneFirstResidential = 1;
	constexpr uint32_t kZoneFirstCommercial = 4;
	constexpr uint32_t kZoneFirstIndustrial = 7; // agriculture
	constexpr uint32_t kZoneLastIndustrial = 9;

	enum class OccupantClass { None, Residential, Commercial, Industrial };
	constexpr int kClassCount = 4;

	// None for anything but the twelve types above.
	OccupantClass ClassOf(uint32_t developerType);
	// `purpose` is the building's Purpose property. None for Tourism and Other.
	OccupantClass ClassOfPurpose(uint32_t purpose);
	// `zoneType` is cISC4ZoneManager::ZoneType. None for the zones that are not R, C or I.
	OccupantClass ClassOfZone(uint32_t zoneType);
	// The wealth the game gives a developer type (GetWealth, 0x00695840): 1 to 3, fixed for industry.
	uint32_t WealthOf(uint32_t developerType);

	// The classes with room in a building.
	class ClassMix
	{
	public:
		void Add(uint32_t developerType, uint16_t capacity);
		// At least two classes among R, C and I, nothing else, and a purpose of one of those classes.
		bool IsMixed(uint32_t purpose) const;

	private:
		bool present[kClassCount]{}; // by OccupantClass; None = a type the game does not know
	};

	// Picks the types of a mixed lot that the game leaves out of the demand census. Within one class only one type can
	// move in, so each secondary class counts one: the type already living there, else the one with the largest
	// capacity x desirability. Counting two types of a class would count the same room twice.
	class SecondaryCensus
	{
	public:
		struct Candidate
		{
			uint32_t type = 0;
			float weighted = 0.0f; // capacity x desirability
			bool populated = false;
			bool valid = false;
		};

		explicit SecondaryCensus(OccupantClass primary) : primary(primary) {}

		bool Accepts(uint32_t developerType) const;
		// Only for a type that Accepts.
		void Consider(uint32_t developerType, float weighted, bool populated);
		const Candidate& Best(OccupantClass occupantClass) const;

	private:
		OccupantClass primary;
		Candidate best[kClassCount]{}; // by OccupantClass
	};

	// Census keys of a residential type (PerformCensus, 0x006A5B7F-0x006A5BA6): one per education band, one in total.
	uint32_t ResidentialBandKey(uint32_t developerType, int32_t band);
	uint32_t ResidentialTotalKey(uint32_t developerType);
	// Census key of the jobs of a commercial or industrial type.
	uint32_t JobKey(uint32_t developerType);
	// Education band of a cell, 1 to 4.
	int32_t CensusBand(float cellEducation, float bandScale);

	// Trips of UpdateTrafficVolume (0x006C27E0).
	constexpr int kJobWealthCount = 3;
	uint16_t CountCommuters(uint16_t population, float workforceShare);
	// Writes the commuters of each job wealth to `trips`, which starts at zero. `pick` is the lot's random byte.
	void SplitCommuters(uint16_t commuters, const float (&split)[kJobWealthCount], uint8_t pick, float percentScale,
		uint16_t (&trips)[kJobWealthCount]);
	uint16_t CountFreight(uint32_t industrialPopulation, float freightFactor);
}
