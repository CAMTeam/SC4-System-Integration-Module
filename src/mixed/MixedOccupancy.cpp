////////////////////////////////////////////////////////////////////////////
//
// SC4 SIM: mixed occupancy (R, C and I on one lot: RC, RI, CI or RCI).
//
// A building is "mixed" when its exemplar has Allow Joint Occupancy (0x27812836) = true, its Purpose is
// Residence, Services, Office, Agriculture, Processing, Manufacturing or High Tech, and its Capacity Satisfied
// (0x27812834) lists types of at least two classes: residential (R$, R$$, R$$$), commercial (CS$, CS$$, CS$$$,
// CO$$, CO$$$) and industrial (I-A, I-D, I-M, I-HT). Every other building keeps the game's behaviour.
//
// For mixed lots the module:
//  1. replaces cSC4Lot::GetAvailableCapacity (vtable slot 52): the capacities of the classes are independent;
//     within one class the types stay exclusive, as in a building without joint occupancy;
//  2. replaces cSC4Lot::GetOccupancy (vtable slot 61): occupancy counts only the class of the building's
//     own purpose, so it never exceeds 100% and the secondary class cannot make the building decline;
//  3. wraps cSC4DemandSimulator::PerformCensus (both call sites) and adds the secondary types to the
//     census with the game's residential or job formula, so they count towards the RCI demand;
//  4. replaces cISC4TrafficSource::UpdateTrafficVolume of the lot (vtable 0x00AB1914, slot 4) for lots whose
//     travel population has a class other than their zone's: residents commute and industry ships freight
//     whatever the zone (see "hook 4" below);
//  5. extends cSC4Lot::GetJobs (vtable slot 64) with the secondary commercial and industrial jobs, so they reach
//     the lot's maximum trip capacity and commuters can end their trips there (see "hook 5" below).
// MixedTraffic=false in SC4SIM.ini turns 4 and 5 off and keeps the game's trips.
//
// The secondary types are filled by the game itself: cSC4GrowthDeveloper::DoIdle (0x006B5F20) calls
// cSC4TractDeveloper::UpdatePopulation (0x00706BC0, call at 0x006B6A65) for every growth developer and every
// tract. UpdatePopulation fills any lot whose occupant wealth equals the developer's wealth, asking the room
// through vtable slot 52, so hook 1 is enough for the CS$$ developer to fill the CS$$ jobs of an R$$ lot, with
// the game's random spread and schedule. A secondary type therefore needs the building's own wealth; the
// wealth of an industrial type is fixed by the game (WealthOf below).
// The MixedOccupancy cheat (and, with DebugLog, every month start) only writes the mixed lots to the log.
//
// The rules and formulas are in MixedOccupancyModel.cpp, which knows nothing of the game; this file holds the hooks.
// Confidence of every hook: probable (read from the disassembly, not compared with the game call by call).
//
// SimCity 4 1.1.641 only. Every address is checked against the expected original bytes before patching;
// if one does not match, nothing is installed. The reverse-engineering notes are in docs/mixed-occupancy.md.
//
////////////////////////////////////////////////////////////////////////////

#include "MixedOccupancy.h"
#include "MixedOccupancyModel.h"
#include "SimLog.h"
#include "VersionDetection.h"

#include "cIGZCheatCodeManager.h"
#include "cIGZMessage2Standard.h"
#include "cISC4App.h"
#include "cISC4BuildingDevelopmentSimulator.h"
#include "cISC4BuildingOccupant.h"
#include "cISC4City.h"
#include "cISC4DemandSimulator.h"
#include "cISC4GrowthDeveloper.h"
#include "cISC4Lot.h"
#include "cISC4LotManager.h"
#include "cISC4ResidentialSimulator.h"
#include "cISC4SimGrid.h"
#include "cISC4TrafficSimulator.h"
#include "cISC4ZoneManager.h"
#include "cRZAutoRefCount.h"
#include "cRZBaseString.h"
#include "GZServPtrs.h"
#include "SC4Tree.h"

#include <Windows.h>
#include <algorithm>
#include <cwctype>
#include <filesystem>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

EXTERN_C IMAGE_DOS_HEADER __ImageBase;

namespace
{
	using namespace MixedOccupancyModel;
	using DeveloperType = cISC4BuildingDevelopmentSimulator::DeveloperType;

	// ---------------------------------------------------------------- messages, settings

	constexpr uint32_t kMessageCheatIssued = 0x230E27AC;
	constexpr uint32_t kMessagePostCityInit = 0x26D31EC1;
	constexpr uint32_t kMessagePreCityShutdown = 0x26D31EC2;
	constexpr uint32_t kMessageSimNewMonth = 0x66956816;
	constexpr uint32_t kMixedOccupancyCheatID = 0x8E9F3622;

	bool enabled = true;
	bool debugLog = false;
	bool installed = false;
	cISC4City* city = nullptr;
	cRZAutoRefCount<cIGZCheatCodeManager> cheatManager;

	// ---------------------------------------------------------------- SimCity 4 1.1.641
	// Source of every address, slot and offset below: disasm (docs/mixed-occupancy.md).

	constexpr uint16_t kSupportedGameVersion = 641;

	// cSC4Lot vtable (0x00AB19B0): slot 52 GetAvailableCapacity, slot 61 GetOccupancy.
	constexpr uintptr_t kLotVtableGetAvailableCapacity = 0x00AB1A80;
	constexpr uintptr_t kOriginalGetAvailableCapacity = 0x006C0640;
	constexpr uintptr_t kLotVtableGetOccupancy = 0x00AB1AA4;
	constexpr uintptr_t kOriginalGetOccupancy = 0x006C0CF0;

	// cSC4DemandSimulator::PerformCensus(cellX, cellZ) and its two callers (in 0x006A7020).
	constexpr uintptr_t kPerformCensus = 0x006A5A00;
	constexpr uintptr_t kPerformCensusCallSites[] = { 0x006A7475, 0x006A74AB };

	// The game's own pointers to its simulators. The hooks read these and not cISC4City, which this module only has from
	// PostCityInit on: a hook the game calls earlier must still work.
	constexpr uintptr_t kBuildingDevelopmentSimulatorPtr = 0x00B43D68;
	constexpr uintptr_t kDemandSimulatorPtr = 0x00B43D74;
	constexpr uintptr_t kResidentialSimulatorPtr = 0x00B43DA4;
	constexpr uintptr_t kTrafficSimulatorPtr = 0x00B43DA8;

	// map<uint32_t, float>::operator[] of the demand census (cSC4DemandSimulator + 0x1C).
	constexpr uintptr_t kCensusMapSubscript = 0x006A3170;
	// float constants read by PerformCensus and UpdatePopulation.
	constexpr uintptr_t kDesirabilityScale = 0x00A823A4;   // 0.01: desirability -> 0..1
	constexpr uintptr_t kResidentialBandScale = 0x00AB0E84; // 0.01996: 0..255 -> census band 1..4

	// cSC4DemandSimulator members read by PerformCensus.
	constexpr size_t kDemandCensusMap = 0x1C;
	constexpr size_t kDemandBuildingDevSim = 0x3C;
	constexpr size_t kDemandLotManager = 0x40;
	constexpr size_t kDemandResidentialSim = 0x4C;

	// The model keeps its own IDs so that its test does not need gzcom-dll.
	static_assert(kResidentialLowWealth == static_cast<uint32_t>(DeveloperType::ResidentialLowWealth));
	static_assert(kResidentialMediumWealth == static_cast<uint32_t>(DeveloperType::ResidentialMediumWealth));
	static_assert(kResidentialHighWealth == static_cast<uint32_t>(DeveloperType::ResidentialHighWealth));
	static_assert(kServicesLowWealth == static_cast<uint32_t>(DeveloperType::CommercialServicesLowWealth));
	static_assert(kServicesMediumWealth == static_cast<uint32_t>(DeveloperType::CommercialServicesMediumWealth));
	static_assert(kServicesHighWealth == static_cast<uint32_t>(DeveloperType::CommercialServicesHighWealth));
	static_assert(kOfficeMediumWealth == static_cast<uint32_t>(DeveloperType::CommercialOfficeMediumWealth));
	static_assert(kOfficeHighWealth == static_cast<uint32_t>(DeveloperType::CommercialOfficeHighWealth));
	static_assert(kIndustrialAgriculture == static_cast<uint32_t>(DeveloperType::IndustrialAgriculture));
	static_assert(kIndustrialProcessing == static_cast<uint32_t>(DeveloperType::IndustrialProcessing));
	static_assert(kIndustrialManufacturing == static_cast<uint32_t>(DeveloperType::IndustrialManufacturing));
	static_assert(kIndustrialHighTech == static_cast<uint32_t>(DeveloperType::IndustrialHighTech));

	using PurposeType = cISC4BuildingOccupant::PurposeType;
	using ZoneType = cISC4ZoneManager::ZoneType;
	static_assert(kPurposeResidence == static_cast<uint32_t>(PurposeType::Residence));
	static_assert(kPurposeServices == static_cast<uint32_t>(PurposeType::Services));
	static_assert(kPurposeOffice == static_cast<uint32_t>(PurposeType::Office));
	static_assert(kPurposeAgriculture == static_cast<uint32_t>(PurposeType::Agriculture));
	static_assert(kPurposeProcessing == static_cast<uint32_t>(PurposeType::Processing));
	static_assert(kPurposeManufacturing == static_cast<uint32_t>(PurposeType::Manufacturing));
	static_assert(kPurposeHighTech == static_cast<uint32_t>(PurposeType::HighTech));
	static_assert(kZoneFirstResidential == static_cast<uint32_t>(ZoneType::ResidentialLowDensity));
	static_assert(kZoneFirstCommercial == static_cast<uint32_t>(ZoneType::CommercialLowDensity));
	static_assert(kZoneFirstIndustrial == static_cast<uint32_t>(ZoneType::Agriculture));
	static_assert(kZoneLastIndustrial == static_cast<uint32_t>(ZoneType::IndustrialHighDensity));

	template <typename T>
	T* GameSimulator(uintptr_t pointerAddress)
	{
		return *reinterpret_cast<T**>(pointerAddress);
	}

	cISC4BuildingDevelopmentSimulator* BuildingDevelopmentSimulator()
	{
		return GameSimulator<cISC4BuildingDevelopmentSimulator>(kBuildingDevelopmentSimulatorPtr);
	}

	// Raw call, only for the two methods this module calls whose gzcom-dll signature is not the game's.
	template <typename R, typename... Args>
	R VCall(void* object, size_t slot, Args... args)
	{
		using Fn = R(__thiscall*)(void*, Args...);
		const Fn* const vtable = *static_cast<const Fn* const*>(object);
		return vtable[slot](object, args...);
	}

	// Share of the residents of a cell who work. gzcom-dll declares cISC4ResidentialSimulator::GetCellWorkforcePercent
	// (slot 30) as returning a float; the game returns an SC4Percentage through a hidden pointer (call at 0x006A5B2A).
	// To be corrected in SC4SDK/gzcom-dll (no issue open yet).
	float WorkforceShare(cISC4ResidentialSimulator* residentialSimulator, int32_t cellX, int32_t cellZ)
	{
		constexpr size_t kGetCellWorkforcePercentSlot = 30;
		float storage = 0.0f;
		const float* const share = VCall<float*>(residentialSimulator, kGetCellWorkforcePercentSlot, &storage, cellX, cellZ);
		return share ? *share : 0.0f;
	}

	// ---------------------------------------------------------------- building profile

	using CapacityMap = SC4Map<uint32_t, uint16_t>; // developer type -> capacity
	static_assert(sizeof(SC4TreeNode<CapacityMap::value_type>) == 0x18);

	// What cISC4BuildingOccupant::BuildingProfile::capacitiesSatisfied really holds: a vector of maps, then the
	// joint occupancy flag (gzcom-dll declares four intptr_t).
	struct CapacityGroups
	{
		const CapacityMap* first;
		const CapacityMap* last;
		const CapacityMap* endOfStorage;
		bool allowJointOccupancy;

		const CapacityMap* begin() const { return first; }
		const CapacityMap* end() const { return last; }
	};
	static_assert(sizeof(CapacityGroups) == sizeof(cISC4BuildingOccupant::BuildingProfile::capacitiesSatisfied));

	const CapacityGroups& GroupsOf(const cISC4BuildingOccupant::BuildingProfile& profile)
	{
		return *reinterpret_cast<const CapacityGroups*>(profile.capacitiesSatisfied);
	}

	OccupantClass PrimaryClass(const cISC4BuildingOccupant::BuildingProfile& profile)
	{
		return ClassOfPurpose(static_cast<uint32_t>(profile.purpose));
	}

	// Calls f(developer type, capacity) for every Capacity Satisfied pair.
	template <typename F>
	void ForEachCapacity(const cISC4BuildingOccupant::BuildingProfile& profile, F&& f)
	{
		for (const CapacityMap& group : GroupsOf(profile))
		{
			for (const auto& entry : group) f(entry.first, entry.second);
		}
	}

	bool IsMixed(const cISC4BuildingOccupant::BuildingProfile& profile)
	{
		if (!GroupsOf(profile).allowJointOccupancy) return false;
		ClassMix mix;
		ForEachCapacity(profile, [&](uint32_t type, uint16_t capacity) { mix.Add(type, capacity); });
		return mix.IsMixed(static_cast<uint32_t>(profile.purpose));
	}

	// The profile of the lot's building, as cSC4Lot::GetCapacity reads it; nullptr if there is none or it is not mixed.
	const cISC4BuildingOccupant::BuildingProfile* GetMixedProfile(const cISC4Lot* lot, cISC4BuildingDevelopmentSimulator* bds)
	{
		if (!lot || !bds) return nullptr;
		const uint32_t buildingType = lot->GetBuildingType(true);
		if (buildingType == 0) return nullptr;
		const cISC4BuildingOccupant::BuildingProfile& profile = bds->GetBuildingProfile(buildingType);
		return IsMixed(profile) ? &profile : nullptr;
	}

	uint16_t GetPopulation(const cISC4Lot* lot, uint32_t type)
	{
		return lot->GetPopulation(static_cast<DeveloperType>(type));
	}

	// Desirability of the developer of `type` at the cell, 0..1, as PerformCensus and UpdatePopulation scale it.
	bool GetDesirability(cISC4BuildingDevelopmentSimulator* bds, uint32_t type, int32_t cellX, int32_t cellZ, float& result)
	{
		cISC4GrowthDeveloper* const developer = bds->GetDeveloper(static_cast<DeveloperType>(type));
		cISC4SimGrid<int16_t>* const grid = developer ? developer->GetDesirabilityMap() : nullptr;
		if (!grid) return false;
		const float scale = *reinterpret_cast<const float*>(kDesirabilityScale);
		result = std::clamp(static_cast<float>(grid->GetCellValue(cellX, cellZ)) * scale, 0.0f, 1.0f);
		return true;
	}

	// ---------------------------------------------------------------- hook 1: GetAvailableCapacity

	using GetAvailableCapacityFn = uint16_t(__thiscall*)(cISC4Lot* lot, uint32_t type, bool force);
	GetAvailableCapacityFn originalGetAvailableCapacity = nullptr;

	// Same state test as the game: occupied, or occupied/vacant when forced.
	bool StateGivesRoom(const cISC4Lot* lot, bool force)
	{
		const cISC4Lot::HabitationState state = lot->GetState();
		return state == cISC4Lot::HabitationState::Occupied || (force && state == cISC4Lot::HabitationState::Vacant);
	}

	// Another type of the same class already lives in the building. The other class never reduces the room. Within one
	// class the game's rule without joint occupancy applies: the wealth levels of a class (R$ / R$$ / R$$$,
	// CS$ / CS$$ / ...) are exclusive, the first one to move in takes the building and the others see no room, as in
	// the unmodified building.
	bool ClassIsTaken(const cISC4Lot* lot, const CapacityMap& group, uint32_t type)
	{
		return std::any_of(group.begin(), group.end(), [&](const auto& entry)
		{
			return entry.first != type && entry.second != 0 && ClassOf(entry.first) == ClassOf(type)
				&& GetPopulation(lot, entry.first) != 0;
		});
	}

	uint16_t __fastcall Hook_GetAvailableCapacity(cISC4Lot* lot, void* /*edx*/, uint32_t type, bool force)
	{
		const auto* const profile = GetMixedProfile(lot, BuildingDevelopmentSimulator());
		if (!profile) return originalGetAvailableCapacity(lot, type, force);
		if (!StateGivesRoom(lot, force)) return 0;

		// The first group that holds this type; the game compares types only within one group.
		for (const CapacityMap& group : GroupsOf(*profile))
		{
			const auto entry = group.find(type);
			if (entry != group.end()) return ClassIsTaken(lot, group, type) ? 0 : entry->second;
		}
		return 0;
	}

	// ---------------------------------------------------------------- hook 2: GetOccupancy

	// Returns an SC4Percentage (one float) through a hidden pointer.
	using GetOccupancyFn = float*(__thiscall*)(cISC4Lot* lot, float* result);
	GetOccupancyFn originalGetOccupancy = nullptr;

	float* __fastcall Hook_GetOccupancy(cISC4Lot* lot, void* /*edx*/, float* result)
	{
		const auto* const profile = GetMixedProfile(lot, BuildingDevelopmentSimulator());
		if (!profile) return originalGetOccupancy(lot, result);

		uint32_t population = 0, capacity = 0;
		ForEachCapacity(*profile, [&](uint32_t type, uint16_t typeCapacity)
		{
			if (ClassOf(type) == PrimaryClass(*profile) && typeCapacity != 0)
			{
				population += GetPopulation(lot, type);
				capacity += typeCapacity;
			}
		});
		if (capacity == 0) return originalGetOccupancy(lot, result);
		*result = std::min(1.0f, static_cast<float>(population) / static_cast<float>(capacity));
		return result;
	}

	// ---------------------------------------------------------------- hook 3: PerformCensus

	using PerformCensusFn = void(__thiscall*)(void* demandSimulator, int32_t cellX, int32_t cellZ);
	using CensusSubscriptFn = float*(__thiscall*)(void* map, const uint32_t* key);
	const PerformCensusFn originalPerformCensus = reinterpret_cast<PerformCensusFn>(kPerformCensus);

	template <typename T>
	T Member(void* object, size_t offset)
	{
		return *reinterpret_cast<T*>(static_cast<uint8_t*>(object) + offset);
	}

	void AddToCensus(void* demandSimulator, uint32_t key, float value)
	{
		void* const map = static_cast<uint8_t*>(demandSimulator) + kDemandCensusMap;
		float* const entry = reinterpret_cast<CensusSubscriptFn>(kCensusMapSubscript)(map, &key);
		if (entry) *entry += value;
	}

	// The job branch of PerformCensus (Services, Office and the four industries).
	void AddJobsToCensus(void* demandSimulator, const SecondaryCensus::Candidate& candidate)
	{
		if (candidate.valid) AddToCensus(demandSimulator, JobKey(candidate.type), candidate.weighted);
	}

	// The residential branch of PerformCensus.
	void AddResidentsToCensus(void* demandSimulator, const SecondaryCensus::Candidate& candidate, int32_t cellX, int32_t cellZ)
	{
		auto* const residentialSimulator = Member<cISC4ResidentialSimulator*>(demandSimulator, kDemandResidentialSim);
		if (!candidate.valid || !residentialSimulator) return;
		const float share = WorkforceShare(residentialSimulator, cellX, cellZ);
		const float bandScale = *reinterpret_cast<const float*>(kResidentialBandScale);
		const int32_t band = CensusBand(residentialSimulator->GetCellEQ(cellX, cellZ), bandScale);
		AddToCensus(demandSimulator, ResidentialBandKey(candidate.type, band), candidate.weighted * share);
		AddToCensus(demandSimulator, ResidentialTotalKey(candidate.type), candidate.weighted);
	}

	void __fastcall Hook_PerformCensus(void* demandSimulator, void* /*edx*/, int32_t cellX, int32_t cellZ)
	{
		originalPerformCensus(demandSimulator, cellX, cellZ);

		auto* const lotManager = Member<cISC4LotManager*>(demandSimulator, kDemandLotManager);
		auto* const bds = Member<cISC4BuildingDevelopmentSimulator*>(demandSimulator, kDemandBuildingDevSim);
		const cISC4Lot* const lot = lotManager ? lotManager->GetLot(cellX, cellZ, true) : nullptr;
		if (!lot || !lot->HasCapacity()) return;
		const auto* const profile = GetMixedProfile(lot, bds);
		if (!profile) return;

		SecondaryCensus census(PrimaryClass(*profile));
		ForEachCapacity(*profile, [&](uint32_t type, uint16_t)
		{
			float desirability = 0.0f;
			if (!census.Accepts(type) || !GetDesirability(bds, type, cellX, cellZ, desirability)) return;
			const uint16_t capacity = lot->GetCapacity(static_cast<DeveloperType>(type), false);
			census.Consider(type, static_cast<float>(capacity) * desirability, GetPopulation(lot, type) != 0);
		});
		AddResidentsToCensus(demandSimulator, census.Best(OccupantClass::Residential), cellX, cellZ);
		AddJobsToCensus(demandSimulator, census.Best(OccupantClass::Commercial));
		AddJobsToCensus(demandSimulator, census.Best(OccupantClass::Industrial));
	}

	// ---------------------------------------------------------------- hook 4: UpdateTrafficVolume (trips)
	//
	// cSC4Lot implements cISC4TrafficSource at lot + 0x1C (vtable 0x00AB1914). Slot 4, UpdateTrafficVolume
	// (0x006C27E0), turns the lot's travel population into trips, and chooses the trips by the lot's ZONE:
	//  * residential zone: commuters (trip type 0, 1 or 2 = R$, R$$, R$$$) from the travel population of the first
	//    R type that has one, n = max(1, floor(population x share)), spread over the 3 job wealths;
	//  * industrial zone: freight (trip type 3), n = ceil((I-A + I-D + I-M + I-HT) x freight factor), only with road
	//    access and without a travel designate;
	//  * commercial zone: no trips.
	// A lot keeps trips of one type only: the update erases the other types. The travel population itself
	// (cSC4Lot::AddTravelPopulation, 0x006C0BA0) already holds every type of the lot, secondary ones included.
	//
	// The hook keeps the original for every lot whose travel population only has the class of its zone. For the
	// others (residents in a C or I lot, industry in an R or C lot, or a designate that collects them) it builds
	// commuters and freight with the game's formulas and reconciles the trip list per trip type, with the game's
	// algorithm, without erasing the other type.

	constexpr uintptr_t kTrafficSourceVtableUpdateTrafficVolume = 0x00AB1924;
	constexpr uintptr_t kOriginalUpdateTrafficVolume = 0x006C27E0;
	constexpr uintptr_t kGameOperatorNew = 0x0090CF54;      // cdecl void* (size_t)
	constexpr uintptr_t kGameOperatorDelete = 0x0090CF63;   // cdecl void (void*)
	constexpr uintptr_t kTripDataCopy = 0x006C0AE0;         // thiscall (cSC4TripData* this, const cSC4TripData*): copy ctor
	constexpr uintptr_t kTripListErase = 0x006C0FA0;        // thiscall (list*, node** out, node* it): *out = next
	constexpr uintptr_t kTripListClear = 0x006C0FF0;        // thiscall (list*)
	constexpr uintptr_t kPercentScale = 0x00A80AA0;         // 100.0

	constexpr size_t kTrafficSourceOffsetInLot = 0x1C;
	constexpr size_t kTrafficSourceTripList = 0x68;          // SC4List<cSC4TripData> (lot + 0x84)
	constexpr size_t kTrafficSourceRandomByte = 0x6C;        // per-lot byte used to pick one job wealth (lot + 0x88)

	constexpr uint8_t kTripTypeFreight = 3;
	constexpr uint8_t kTripFlagPlaceholder = 2;             // cSC4TripData + 0x1E
	constexpr uint8_t kTripStatePending = 4;                // cSC4TripData + 0x1F
	constexpr uint8_t kTripStatePending2 = 5;

	// cSC4TripData (0x2C bytes): two vectors, then the trip fields. The list node is {next, prev, data}.
	struct TripData
	{
		uint32_t vector1[3];
		uint32_t vector2[3];
		uint32_t count;     // + 0x18
		uint8_t type;       // + 0x1C: 0..2 commuters of R$..R$$$, 3 freight
		uint8_t wealth;     // + 0x1D: job wealth index 0..2
		uint8_t flags;      // + 0x1E
		uint8_t state;      // + 0x1F
		uint16_t word20;
		uint16_t word22;
		uint32_t dword24;
		uint32_t dword28;
	};
	static_assert(sizeof(TripData) == 0x2C);

	struct TripNode
	{
		TripNode* next;
		TripNode* prev;
		TripData data;
	};

	struct TripList
	{
		TripNode* header;
	};

	using UpdateTrafficVolumeFn = bool(__thiscall*)(void* trafficSource);
	UpdateTrafficVolumeFn originalUpdateTrafficVolume = nullptr;
	bool mixedTraffic = true;

	void* GameNew(size_t size) { return reinterpret_cast<void*(__cdecl*)(size_t)>(kGameOperatorNew)(size); }
	void GameDelete(void* p) { reinterpret_cast<void(__cdecl*)(void*)>(kGameOperatorDelete)(p); }

	TripNode* EraseTrip(TripList* list, TripNode* node)
	{
		TripNode* next = nullptr;
		reinterpret_cast<TripNode**(__thiscall*)(TripList*, TripNode**, TripNode*)>(kTripListErase)(list, &next, node);
		return next;
	}

	// Appends a trip at the back of the list, as UpdateTrafficVolume itself does (0x006C2CAF-0x006C2D02: a 0x34-byte
	// node from the game allocator, the data copied with the cSC4TripData copy constructor, linked before the header).
	// The game's helper 0x006C1E10 inserts at the front instead, which changes the order the trips are routed in.
	void AddTrip(TripList* list, uint8_t type, uint8_t wealth, uint32_t count, uint8_t flags, uint8_t state)
	{
		TripData data{};
		data.count = count;
		data.type = type;
		data.wealth = wealth;
		data.flags = flags;
		data.state = state;
		static_assert(sizeof(TripNode) == 0x34);
		auto* const node = static_cast<TripNode*>(GameNew(sizeof(TripNode)));
		if (!node) return;
		reinterpret_cast<void(__thiscall*)(TripData*, const TripData*)>(kTripDataCopy)(&node->data, &data);
		TripNode* const header = list->header;
		node->next = header;
		node->prev = header->prev;
		header->prev->next = node;
		header->prev = node;
	}

	uint16_t TravelPopulation(const cISC4Lot* lot, uint32_t type)
	{
		return lot->GetTravelPopulation(static_cast<DeveloperType>(type));
	}

	// The game's job wealth split for commuters of `residentWealth` (1..3): three fractions. gzcom-dll declares the
	// second argument of cISC4TrafficSimulator::GetTravelStrategyPercentages (slot 26) as an SC4Vector by value; the
	// game takes a pointer to it. To be corrected in SC4SDK/gzcom-dll (no issue open yet).
	void GetJobWealthSplit(uint32_t residentWealth, float (&split)[kJobWealthCount])
	{
		constexpr size_t kGetTravelStrategyPercentagesSlot = 26;
		split[0] = split[1] = split[2] = 0.0f;
		auto* const trafficSimulator = GameSimulator<cISC4TrafficSimulator>(kTrafficSimulatorPtr);
		if (!trafficSimulator) return;
		// A game vector<float> of three zeros, allocated with the game's allocator like the original.
		struct { float* begin; float* end; float* capacity; } vec{};
		vec.begin = static_cast<float*>(GameNew(3 * sizeof(float)));
		if (!vec.begin) return;
		vec.begin[0] = vec.begin[1] = vec.begin[2] = 0.0f;
		vec.end = vec.capacity = vec.begin + 3;
		VCall<void>(trafficSimulator, kGetTravelStrategyPercentagesSlot, residentWealth, static_cast<void*>(&vec));
		if (vec.begin && vec.end - vec.begin >= 3)
		{
			split[0] = vec.begin[0];
			split[1] = vec.begin[1];
			split[2] = vec.begin[2];
		}
		if (vec.begin) GameDelete(vec.begin);
	}

	// Commuter trips per job wealth, as UpdateTrafficVolume computes them, from the first R type with a travel
	// population. Returns the trip type (0..2) or -1.
	int ComputeCommuters(const cISC4Lot* lot, void* trafficSource, uint16_t (&trips)[kJobWealthCount])
	{
		static constexpr uint32_t kResidentTypes[] = { kResidentialLowWealth, kResidentialMediumWealth, kResidentialHighWealth };
		const auto* const resident = std::find_if(std::begin(kResidentTypes), std::end(kResidentTypes),
			[&](uint32_t type) { return TravelPopulation(lot, type) != 0; });
		auto* const residentialSimulator = GameSimulator<cISC4ResidentialSimulator>(kResidentialSimulatorPtr);
		if (resident == std::end(kResidentTypes) || !residentialSimulator) return -1;

		int32_t cellX = 0, cellZ = 0;
		lot->GetLocation(cellX, cellZ);
		const float share = WorkforceShare(residentialSimulator, cellX, cellZ);
		float split[kJobWealthCount];
		GetJobWealthSplit(WealthOf(*resident), split);
		const uint8_t pick = *(static_cast<uint8_t*>(trafficSource) + kTrafficSourceRandomByte);
		const float percentScale = *reinterpret_cast<const float*>(kPercentScale);
		SplitCommuters(CountCommuters(TravelPopulation(lot, *resident), share), split, pick, percentScale, trips);
		return static_cast<int>(resident - std::begin(kResidentTypes));
	}

	uint32_t IndustrialTravelPopulation(const cISC4Lot* lot)
	{
		return TravelPopulation(lot, kIndustrialHighTech) + TravelPopulation(lot, kIndustrialManufacturing)
			+ TravelPopulation(lot, kIndustrialProcessing) + TravelPopulation(lot, kIndustrialAgriculture);
	}

	// Freight trips, as UpdateTrafficVolume computes them for an industrial lot (all on job wealth index 2).
	bool ComputeFreight(const cISC4Lot* lot, uint16_t (&trips)[kJobWealthCount])
	{
		if (!lot->HasRoadAccess() || lot->GetTravelDesignate() != nullptr) return false;
		const uint32_t industry = IndustrialTravelPopulation(lot);
		auto* const trafficSimulator = GameSimulator<cISC4TrafficSimulator>(kTrafficSimulatorPtr);
		if (industry == 0 || !trafficSimulator) return false;
		trips[2] = CountFreight(industry, trafficSimulator->GetFreightScalingFactor());
		return trips[2] != 0;
	}

	bool IsTrip(const TripNode* node, uint8_t type, uint8_t wealth)
	{
		return node->data.type == type && node->data.wealth == wealth;
	}

	uint32_t CountTrips(const TripList* list, uint8_t type, uint8_t wealth)
	{
		uint32_t count = 0;
		for (const TripNode* node = list->header->next; node != list->header; node = node->next)
		{
			if (IsTrip(node, type, wealth)) count += node->data.count;
		}
		return count;
	}

	// Gives the missing trips to the first one that waits for a route, or adds a new trip.
	void AddMissingTrips(TripList* list, uint8_t type, uint8_t wealth, uint32_t missing)
	{
		bool found = false;
		for (TripNode* node = list->header->next; node != list->header; node = node->next)
		{
			if (!IsTrip(node, type, wealth)) continue;
			found = true;
			if (node->data.state == kTripStatePending || node->data.state == kTripStatePending2)
			{
				node->data.count += missing;
				return;
			}
		}
		AddTrip(list, type, wealth, missing, 0, found ? kTripStatePending : 0);
	}

	// Takes `excess` trips away and returns how many are left to take. With onlyPending, only from the trips that wait
	// for a route (state 4).
	uint32_t RemoveTrips(TripList* list, uint8_t type, uint8_t wealth, uint32_t excess, bool onlyPending)
	{
		for (TripNode* node = list->header->next; node != list->header && excess != 0;)
		{
			if (!IsTrip(node, type, wealth) || (onlyPending && node->data.state != kTripStatePending))
			{
				node = node->next;
			}
			else if (node->data.count > excess)
			{
				node->data.count -= excess;
				return 0;
			}
			else
			{
				excess -= node->data.count;
				node = EraseTrip(list, node);
			}
		}
		return excess;
	}

	// The reconcile step of UpdateTrafficVolume for one trip type, leaving the other types alone.
	void ReconcileTrips(TripList* list, uint8_t type, const uint16_t (&trips)[kJobWealthCount])
	{
		for (uint8_t wealth = 0; wealth < kJobWealthCount; ++wealth)
		{
			const uint32_t wanted = trips[wealth];
			const uint32_t have = CountTrips(list, type, wealth);
			if (have < wanted)
			{
				AddMissingTrips(list, type, wealth, wanted - have);
			}
			else if (have > wanted)
			{
				const uint32_t excess = RemoveTrips(list, type, wealth, have - wanted, true);
				RemoveTrips(list, type, wealth, excess, false);
			}
		}
	}

	template <typename F>
	void EraseTripsIf(TripList* list, F&& condition)
	{
		for (TripNode* node = list->header->next; node != list->header;)
		{
			node = condition(node->data) ? EraseTrip(list, node) : node->next;
		}
	}

	// The lot makes no trips: what the game leaves in the list depends on the zone.
	void ClearTrips(TripList* list, OccupantClass zoneClass)
	{
		if (zoneClass == OccupantClass::Commercial)
		{
			// The game makes no trips in a commercial zone and leaves the list alone: only the commuter and freight
			// trips this update made earlier go away.
			EraseTripsIf(list, [](const TripData& trip)
			{
				return !(trip.flags & kTripFlagPlaceholder) && trip.type <= kTripTypeFreight;
			});
			return;
		}
		// Elsewhere the game keeps a single placeholder trip.
		const TripNode* const first = list->header->next;
		if (first != list->header && (first->data.flags & kTripFlagPlaceholder)) return;
		reinterpret_cast<void(__thiscall*)(TripList*)>(kTripListClear)(list);
		AddTrip(list, zoneClass == OccupantClass::Residential ? 0 : kTripTypeFreight, 0, 1, kTripFlagPlaceholder, 0);
	}

	void UpdateMixedTraffic(const cISC4Lot* lot, void* trafficSource, OccupantClass zoneClass)
	{
		TripList* const list = reinterpret_cast<TripList*>(static_cast<uint8_t*>(trafficSource) + kTrafficSourceTripList);
		if (!list->header) return;

		uint16_t commuters[kJobWealthCount] = {}, freight[kJobWealthCount] = {};
		int commuterType = -1;
		bool hasFreight = false;
		if (lot->IsInLivableState())
		{
			commuterType = ComputeCommuters(lot, trafficSource, commuters);
			hasFreight = ComputeFreight(lot, freight);
		}
		const bool hasCommuters = commuterType >= 0 && (commuters[0] | commuters[1] | commuters[2]) != 0;
		if (!hasCommuters && !hasFreight)
		{
			ClearTrips(list, zoneClass);
			return;
		}

		// Drop the placeholder and the trip types this lot no longer makes.
		EraseTripsIf(list, [&](const TripData& trip)
		{
			const bool wanted = (hasCommuters && trip.type == commuterType) || (hasFreight && trip.type == kTripTypeFreight);
			return (trip.flags & kTripFlagPlaceholder) || !wanted;
		});
		if (hasCommuters) ReconcileTrips(list, static_cast<uint8_t>(commuterType), commuters);
		if (hasFreight) ReconcileTrips(list, kTripTypeFreight, freight);
	}

	// The game handles the class of the zone; residents or industry in a zone of another class need the mixed update.
	bool NeedsMixedUpdate(const cISC4Lot* lot, OccupantClass zoneClass)
	{
		if (zoneClass == OccupantClass::None) return false;
		const bool residents = TravelPopulation(lot, kResidentialLowWealth) || TravelPopulation(lot, kResidentialMediumWealth)
			|| TravelPopulation(lot, kResidentialHighWealth);
		return (residents && zoneClass != OccupantClass::Residential)
			|| (IndustrialTravelPopulation(lot) != 0 && zoneClass != OccupantClass::Industrial);
	}

	bool __fastcall Hook_UpdateTrafficVolume(void* trafficSource, void* /*edx*/)
	{
		if (mixedTraffic)
		{
			const auto* const lot = reinterpret_cast<const cISC4Lot*>(static_cast<uint8_t*>(trafficSource) - kTrafficSourceOffsetInLot);
			const OccupantClass zoneClass = ClassOfZone(static_cast<uint32_t>(lot->GetZoneType()));
			if (NeedsMixedUpdate(lot, zoneClass))
			{
				UpdateMixedTraffic(lot, trafficSource, zoneClass);
				return true;
			}
		}
		return originalUpdateTrafficVolume(trafficSource);
	}

	// ---------------------------------------------------------------- hook 5: GetJobs (commute destinations)
	//
	// A lot is a commute destination only while its maximum trip capacity (lot property 0x8A0B4100, indices 0-3)
	// has room for the commuter's wealth (cSC4PathFinder::AtGoal 0x006D7960, CheckDestinationCapacity 0x006D5D80).
	// cSC4Lot::UpdateJobs (0x006BF6A0) copies the lot's travel jobs into that maximum with the traffic simulator's
	// SetMaxTripCapacity, and the travel jobs come from cSC4Lot::GetJobs (vtable slot 64, 0x006BF800), which reads
	// the primary type only:
	//   jobs[1..3] = CalculateJobsPerUnitOfDemand(primary type + 1) x GetPopulation(primary type)
	// For mixed lots the hook calls the original, then adds the same product for each secondary commercial or
	// industrial type, so commuters can end their trips at the secondary jobs. Secondary residents add nothing:
	// they are commuters, not jobs (hook 4 makes their trips).

	constexpr uintptr_t kLotVtableGetJobs = 0x00AB1AB0;
	constexpr uintptr_t kOriginalGetJobs = 0x006BF800;

	// The original has no deliberate return value: EAX is whatever its last instructions left there. But gzcom-dll
	// declares it bool and other DLLs test it: sc4-query-ui-hooks shows 0 for #jobs_low_wealth#, #jobs_medium_wealth# and
	// #jobs_high_wealth# when it is false. The leftover works as that bool: for a building with Demand Created
	// (0x27812841) it is the number of values of the property (0x006BF991). So the hook must hand it back; declared void
	// (1.11.1 to 1.13.2), it lost it for every lot. See docs/mixed-occupancy.md.
	using GetJobsFn = bool(__thiscall*)(cISC4Lot* lot, float* jobs);
	GetJobsFn originalGetJobs = nullptr;

	bool __fastcall Hook_GetJobs(cISC4Lot* lot, void* /*edx*/, float* jobs)
	{
		const bool result = originalGetJobs(lot, jobs);
		if (!mixedTraffic || !jobs) return result;

		const auto* const profile = GetMixedProfile(lot, BuildingDevelopmentSimulator());
		auto* const demandSimulator = GameSimulator<cISC4DemandSimulator>(kDemandSimulatorPtr);
		if (!profile || !demandSimulator) return result;

		ForEachCapacity(*profile, [&](uint32_t type, uint16_t)
		{
			const OccupantClass occupantClass = ClassOf(type);
			const bool secondaryJobs = occupantClass != PrimaryClass(*profile)
				&& (occupantClass == OccupantClass::Commercial || occupantClass == OccupantClass::Industrial);
			const uint16_t population = secondaryJobs ? GetPopulation(lot, type) : 0;
			if (population == 0) return;
			float perUnit[4] = {}; // the game writes 1..3, one per wealth
			demandSimulator->CalculateJobsPerUnitOfDemand(perUnit, JobKey(type), 0);
			for (int wealth = 1; wealth <= 3; ++wealth)
			{
				jobs[wealth] += perUnit[wealth] * static_cast<float>(population);
			}
		});
		return result;
	}
	// The hook replaces a virtual method that other DLLs call through gzcom-dll: same return type, or they read garbage.
	static_assert(std::is_same_v<decltype(Hook_GetJobs(nullptr, nullptr, nullptr)),
		decltype(std::declval<const cISC4Lot&>().GetJobs(nullptr))>);

	// ---------------------------------------------------------------- log report (read only)

	// Every lot of the city, once. The lots are collected cell by cell with GetLot, which hands out the game's pointer
	// without a reference. Up to 1.8.0 this used GetLotsInCellRect with a DLL-side SC4List: the list's destructor freed
	// the nodes the game had allocated and released every lot of the city, which corrupted the game's 16-byte allocator
	// pool and crashed the game (0x005E16F5) soon after the monthly DebugLog report.
	std::vector<cISC4Lot*> CollectLots(cISC4LotManager* lotManager)
	{
		const int32_t sizeX = static_cast<int32_t>(city->CellCountX());
		const int32_t sizeZ = static_cast<int32_t>(city->CellCountZ());
		std::vector<cISC4Lot*> lots;
		for (int32_t x = 0; x < sizeX; ++x)
		{
			for (int32_t z = 0; z < sizeZ; ++z)
			{
				if (cISC4Lot* const lot = lotManager->GetLot(x, z, false)) lots.push_back(lot);
			}
		}
		std::sort(lots.begin(), lots.end());
		lots.erase(std::unique(lots.begin(), lots.end()), lots.end());
		return lots;
	}

	struct ReportTotals
	{
		uint32_t mixedLots = 0, filledSecondary = 0, emptySecondary = 0;
	};

	void ReportLot(SimLog::Level level, const cISC4Lot* lot, const cISC4BuildingOccupant::BuildingProfile& profile, ReportTotals& totals)
	{
		int32_t cellX = 0, cellZ = 0;
		lot->GetLocation(cellX, cellZ);
		const uint32_t lotWealth = lot->GetOccupantWealth();
		SimLog::Write(level, "MixedOccupancy: lot at (%d, %d), building 0x%08X, purpose %u, wealth %u, state %u:", cellX, cellZ,
			lot->GetBuildingType(true), static_cast<uint32_t>(profile.purpose), lotWealth, static_cast<uint32_t>(lot->GetState()));

		ForEachCapacity(profile, [&](uint32_t type, uint16_t)
		{
			const uint16_t capacity = lot->GetCapacity(static_cast<DeveloperType>(type), false);
			const uint16_t population = GetPopulation(lot, type);
			const bool secondary = ClassOf(type) != PrimaryClass(profile);
			// UpdatePopulation only fills a lot whose occupant wealth equals the developer's wealth.
			const bool wealthMatches = WealthOf(type) == lotWealth;
			if (secondary) ++(population != 0 ? totals.filledSecondary : totals.emptySecondary);
			SimLog::Write(level, "  type 0x%04X (%s): population %u / capacity %u%s", type,
				secondary ? "secondary" : "primary", population, capacity,
				secondary && !wealthMatches ? " - wealth differs from the lot's: the game never fills it" : "");
		});
	}

	// Writes every mixed lot with the population and capacity of each type. Nothing is changed: the game's
	// UpdatePopulation fills the secondary types (see the header comment).
	void ReportMixedLots(SimLog::Level level)
	{
		cISC4BuildingDevelopmentSimulator* const bds = BuildingDevelopmentSimulator();
		cISC4LotManager* const lotManager = city ? city->GetLotManager() : nullptr;
		if (!bds || !lotManager) return;

		ReportTotals totals;
		for (const cISC4Lot* lot : CollectLots(lotManager))
		{
			const auto* const profile = GetMixedProfile(lot, bds);
			if (!profile) continue;
			++totals.mixedLots;
			ReportLot(level, lot, *profile, totals);
		}
		SimLog::Write(level, "MixedOccupancy: %u mixed lot(s); secondary types with population: %u, empty: %u.",
			totals.mixedLots, totals.filledSecondary, totals.emptySecondary);
	}

	// ---------------------------------------------------------------- patching

	bool WriteDword(uintptr_t address, uint32_t value)
	{
		DWORD oldProtect = 0;
		if (!VirtualProtect(reinterpret_cast<void*>(address), 4, PAGE_EXECUTE_READWRITE, &oldProtect)) return false;
		*reinterpret_cast<uint32_t*>(address) = value;
		FlushInstructionCache(GetCurrentProcess(), reinterpret_cast<void*>(address), 4);
		DWORD ignored = 0;
		VirtualProtect(reinterpret_cast<void*>(address), 4, oldProtect, &ignored);
		return true;
	}

	uint32_t CallTarget(uintptr_t site)
	{
		return static_cast<uint32_t>(site + 5 + *reinterpret_cast<const int32_t*>(site + 1));
	}

	bool IsCallTo(uintptr_t site, uintptr_t target)
	{
		return *reinterpret_cast<const uint8_t*>(site) == 0xE8 && CallTarget(site) == target;
	}

	bool PatchCall(uintptr_t site, const void* target)
	{
		return WriteDword(site + 1, static_cast<uint32_t>(reinterpret_cast<uintptr_t>(target) - (site + 5)));
	}

	bool Install()
	{
		const uint16_t version = VersionDetection::GetInstance().GetGameVersion();
		if (version != kSupportedGameVersion)
		{
			SimLog::Write(SimLog::Level::Error, "MixedOccupancy: requires game version %u, found %u: not installed.",
				kSupportedGameVersion, version);
			return false;
		}

		// Every site must still hold the game's original code: another DLL may have patched it.
		bool ok = *reinterpret_cast<const uint32_t*>(kLotVtableGetAvailableCapacity) == kOriginalGetAvailableCapacity
			&& *reinterpret_cast<const uint32_t*>(kLotVtableGetOccupancy) == kOriginalGetOccupancy
			&& *reinterpret_cast<const uint32_t*>(kTrafficSourceVtableUpdateTrafficVolume) == kOriginalUpdateTrafficVolume
			&& *reinterpret_cast<const uint32_t*>(kLotVtableGetJobs) == kOriginalGetJobs;
		for (uintptr_t site : kPerformCensusCallSites)
		{
			ok = ok && IsCallTo(site, kPerformCensus);
		}
		if (!ok)
		{
			SimLog::Write(SimLog::Level::Error,
				"MixedOccupancy: the game code differs from 1.1.641 (another DLL patches the same functions?): not installed.");
			return false;
		}

		originalGetAvailableCapacity = reinterpret_cast<GetAvailableCapacityFn>(kOriginalGetAvailableCapacity);
		originalGetOccupancy = reinterpret_cast<GetOccupancyFn>(kOriginalGetOccupancy);
		originalUpdateTrafficVolume = reinterpret_cast<UpdateTrafficVolumeFn>(kOriginalUpdateTrafficVolume);
		originalGetJobs = reinterpret_cast<GetJobsFn>(kOriginalGetJobs);
		ok = WriteDword(kLotVtableGetAvailableCapacity, reinterpret_cast<uint32_t>(&Hook_GetAvailableCapacity))
			&& WriteDword(kLotVtableGetOccupancy, reinterpret_cast<uint32_t>(&Hook_GetOccupancy))
			&& WriteDword(kTrafficSourceVtableUpdateTrafficVolume, reinterpret_cast<uint32_t>(&Hook_UpdateTrafficVolume))
			&& WriteDword(kLotVtableGetJobs, reinterpret_cast<uint32_t>(&Hook_GetJobs));
		for (uintptr_t site : kPerformCensusCallSites)
		{
			ok = ok && PatchCall(site, reinterpret_cast<const void*>(&Hook_PerformCensus));
		}
		if (!ok)
		{
			SimLog::Write(SimLog::Level::Error, "MixedOccupancy: VirtualProtect failed (error %lu).", GetLastError());
		}
		return ok;
	}

	void Uninstall()
	{
		WriteDword(kLotVtableGetAvailableCapacity, kOriginalGetAvailableCapacity);
		WriteDword(kLotVtableGetOccupancy, kOriginalGetOccupancy);
		WriteDword(kTrafficSourceVtableUpdateTrafficVolume, kOriginalUpdateTrafficVolume);
		WriteDword(kLotVtableGetJobs, kOriginalGetJobs);
		for (uintptr_t site : kPerformCensusCallSites)
		{
			PatchCall(site, reinterpret_cast<const void*>(kPerformCensus));
		}
	}

	bool ParseBool(std::wstring value, bool fallback)
	{
		for (auto& c : value) c = static_cast<wchar_t>(std::towlower(c));
		if (value == L"true" || value == L"1" || value == L"yes" || value == L"on") return true;
		if (value == L"false" || value == L"0" || value == L"no" || value == L"off") return false;
		return fallback;
	}
}

void MixedOccupancy::OnStart()
{
	wchar_t modulePath[MAX_PATH]{};
	GetModuleFileNameW(reinterpret_cast<HMODULE>(&__ImageBase), modulePath, MAX_PATH);
	const std::filesystem::path ini = std::filesystem::path(modulePath).replace_filename(L"SC4SIM.ini");

	wchar_t value[32]{};
	GetPrivateProfileStringW(L"MixedOccupancy", L"Enabled", L"true", value, 32, ini.c_str());
	enabled = ParseBool(value, true);
	GetPrivateProfileStringW(L"MixedOccupancy", L"DebugLog", L"false", value, 32, ini.c_str());
	debugLog = ParseBool(value, false);
	GetPrivateProfileStringW(L"MixedOccupancy", L"MixedTraffic", L"true", value, 32, ini.c_str());
	mixedTraffic = ParseBool(value, true);
}

void MixedOccupancy::PostAppInit()
{
	if (!enabled)
	{
		SimLog::Write(SimLog::Level::Info, "MixedOccupancy: disabled in SC4SIM.ini.");
		return;
	}
	if (!Install())
	{
		return;
	}
	installed = true;

	cISC4AppPtr app;
	if (cIGZCheatCodeManager* cheats = app ? app->GetCheatCodeManager() : nullptr)
	{
		// Diagnostic (log report): only with [SC4SIM] DebugCheats=true.
		if (SimLog::DebugCheatsEnabled() && cheats->RegisterCheatCode(kMixedOccupancyCheatID, cRZBaseString("MixedOccupancy")))
		{
			cheatManager = cheats;
		}
	}
	SimLog::Write(SimLog::Level::Info,
		"MixedOccupancy: enabled (R, C and I joint occupancy: lot capacity, occupancy, census and traffic hooks, "
		"MixedOccupancy cheat %s). Mixed traffic: %s.", cheatManager ? "on" : "off (DebugCheats=false)",
		mixedTraffic ? "on" : "off (MixedTraffic=false)");
}

void MixedOccupancy::PostAppShutdown()
{
	if (cheatManager)
	{
		cheatManager->UnregisterCheatCode(kMixedOccupancyCheatID);
		cheatManager.Reset();
	}
	if (installed)
	{
		Uninstall();
		installed = false;
	}
	city = nullptr;
}

void MixedOccupancy::DoMessage(cIGZMessage2* message)
{
	if (!installed || !message)
	{
		return;
	}

	auto* const standardMessage = static_cast<cIGZMessage2Standard*>(message);
	switch (message->GetType())
	{
	case kMessagePostCityInit:
		city = static_cast<cISC4City*>(standardMessage->GetVoid1());
		break;
	case kMessagePreCityShutdown:
		city = nullptr;
		break;
	case kMessageSimNewMonth:
		if (debugLog)
		{
			// Its own setting asks for this report, so it is not subject to the global [DEBUG] filter.
			ReportMixedLots(SimLog::Level::Info);
		}
		break;
	case kMessageCheatIssued:
		if (static_cast<uint32_t>(standardMessage->GetData1()) == kMixedOccupancyCheatID)
		{
			ReportMixedLots(SimLog::Level::Info);
		}
		break;
	}
}
