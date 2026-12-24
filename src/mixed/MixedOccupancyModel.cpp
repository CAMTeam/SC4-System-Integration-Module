#include "MixedOccupancyModel.h"

#include <algorithm>
#include <cmath>
#include <iterator>

namespace
{
	// Below this many commuters the game sends all of them to one job wealth.
	constexpr uint16_t kFewCommuters = 50;
}

namespace MixedOccupancyModel
{
	OccupantClass ClassOf(uint32_t developerType)
	{
		switch (developerType)
		{
		case kResidentialLowWealth: case kResidentialMediumWealth: case kResidentialHighWealth:
			return OccupantClass::Residential;
		case kServicesLowWealth: case kServicesMediumWealth: case kServicesHighWealth:
		case kOfficeMediumWealth: case kOfficeHighWealth:
			return OccupantClass::Commercial;
		case kIndustrialAgriculture: case kIndustrialProcessing: case kIndustrialManufacturing: case kIndustrialHighTech:
			return OccupantClass::Industrial;
		default:
			return OccupantClass::None;
		}
	}

	OccupantClass ClassOfPurpose(uint32_t purpose)
	{
		switch (purpose)
		{
		case kPurposeResidence:
			return OccupantClass::Residential;
		case kPurposeServices: case kPurposeOffice:
			return OccupantClass::Commercial;
		case kPurposeAgriculture: case kPurposeProcessing: case kPurposeManufacturing: case kPurposeHighTech:
			return OccupantClass::Industrial;
		default: // Tourism, Other
			return OccupantClass::None;
		}
	}

	OccupantClass ClassOfZone(uint32_t zoneType)
	{
		if (zoneType < kZoneFirstResidential || zoneType > kZoneLastIndustrial) return OccupantClass::None;
		if (zoneType < kZoneFirstCommercial) return OccupantClass::Residential;
		return zoneType < kZoneFirstIndustrial ? OccupantClass::Commercial : OccupantClass::Industrial;
	}

	uint32_t WealthOf(uint32_t developerType)
	{
		switch (developerType)
		{
		case kIndustrialAgriculture: return 1;
		case kIndustrialProcessing: case kIndustrialManufacturing: return 2;
		case kIndustrialHighTech: return 3;
		default: return (developerType >> 4) & 0xF; // R and C types carry their wealth in this digit
		}
	}

	void ClassMix::Add(uint32_t developerType, uint16_t capacity)
	{
		if (capacity != 0) present[static_cast<int>(ClassOf(developerType))] = true;
	}

	bool ClassMix::IsMixed(uint32_t purpose) const
	{
		const bool unknownType = present[static_cast<int>(OccupantClass::None)];
		if (unknownType || ClassOfPurpose(purpose) == OccupantClass::None) return false;
		return std::count(std::begin(present), std::end(present), true) >= 2;
	}

	bool SecondaryCensus::Accepts(uint32_t developerType) const
	{
		const OccupantClass occupantClass = ClassOf(developerType);
		return occupantClass != primary && occupantClass != OccupantClass::None;
	}

	void SecondaryCensus::Consider(uint32_t developerType, float weighted, bool populated)
	{
		Candidate& current = best[static_cast<int>(ClassOf(developerType))];
		const bool better = populated == current.populated ? weighted > current.weighted : populated;
		if (!current.valid || better) current = Candidate{ developerType, weighted, populated, true };
	}

	const SecondaryCensus::Candidate& SecondaryCensus::Best(OccupantClass occupantClass) const
	{
		return best[static_cast<int>(occupantClass)];
	}

	uint32_t ResidentialBandKey(uint32_t developerType, int32_t band)
	{
		return ((WealthOf(developerType) + 0x210) << 4) + band;
	}

	uint32_t ResidentialTotalKey(uint32_t developerType)
	{
		return (WealthOf(developerType) << 4) + 0x1001;
	}

	uint32_t JobKey(uint32_t developerType)
	{
		return developerType + 1;
	}

	int32_t CensusBand(float cellEducation, float bandScale)
	{
		// The game keeps only the low byte of the education before scaling it.
		const uint8_t education = static_cast<uint8_t>(static_cast<int32_t>(cellEducation));
		return std::clamp(static_cast<int32_t>(education * bandScale + 1.0f), 1, 4);
	}

	uint16_t CountCommuters(uint16_t population, float workforceShare)
	{
		const double commuters = static_cast<double>(population) * workforceShare;
		const uint32_t count = std::max<uint32_t>(1, static_cast<uint32_t>(std::floor(commuters)));
		return static_cast<uint16_t>(std::min<uint32_t>(count, 0xFFFF));
	}

	void SplitCommuters(uint16_t commuters, const float (&split)[kJobWealthCount], uint8_t pick, float percentScale,
		uint16_t (&trips)[kJobWealthCount])
	{
		if (commuters >= kFewCommuters)
		{
			for (int i = 0; i < kJobWealthCount; ++i)
			{
				trips[i] = static_cast<uint16_t>(std::lround(static_cast<double>(commuters) * split[i]));
			}
			return;
		}
		uint8_t cumulative = 1;
		for (int i = 0; i < kJobWealthCount; ++i)
		{
			cumulative = static_cast<uint8_t>(cumulative + static_cast<uint8_t>(std::lround(split[i] * percentScale)));
			if (pick < cumulative)
			{
				trips[i] = commuters;
				return;
			}
		}
	}

	uint16_t CountFreight(uint32_t industrialPopulation, float freightFactor)
	{
		const double freight = std::ceil(static_cast<double>(industrialPopulation) * freightFactor);
		return static_cast<uint16_t>(std::clamp(freight, 0.0, 65535.0));
	}
}
