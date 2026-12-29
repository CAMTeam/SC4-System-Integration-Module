// SC4SIM.dll - DLL of the SC4 System Integration Module (SIM) of the Colossus Addon Mod (CAM).
//
// Version 1.0.0:
//  * "sim" Lua table in the advisor scripting context: sim.version() returns the DLL version, so scripts can
//    check that the DLL is installed (if sim ~= nil and sim.version ~= nil).
//  * When a city opens, it checks that the SIM Lua (sim_advisor_rewards.lua in CAM_LUA_Controller.dat) is loaded and
//    that every advisor reward creator exists, and writes the result to SC4SIM.log.
//
// Version 1.1.0:
//  * Custom power poles: port of the "re/custom-powerlines" sample of sc4-render-services (LGPL 2.1), without the
//    SC4RenderServices ImGui overlay. See src/powerpoles and docs/power-pole-customization.md; settings in SC4SIM.ini.
//
// Version 1.2.0:
//  * Advanced Water Management: port of sc4-advanced-water-management by Nicholas Hayes (MIT). See src/water.
//  * The director subscribes once to every message its modules need and forwards them.
//
// Version 1.3.0:
//  * Power lines across empty zones and farm fields (CellIsOKForPlacement hook, CrossZones in SC4SIM.ini).
//    See docs/power-lines-across-zones.md.
//
// Version 1.4.0:
//  * Dezoning under new poles (PlacePoles hook, DezoneUnderPoles / DezoneFieldCells in SC4SIM.ini).
//
// Version 1.5.0:
//  * Mixed residential + commercial occupancy (src/mixed, [MixedOccupancy] in SC4SIM.ini, MixedOccupancy cheat).
//    See docs/mixed-occupancy.md.
//
// Version 1.5.1:
//  * Mixed occupancy: the monthly fill of the secondary types is removed. The game's own growth code
//    (cSC4GrowthDeveloper::DoIdle -> cSC4TractDeveloper::UpdatePopulation) already fills them through the
//    GetAvailableCapacity hook. The MixedOccupancy cheat only writes the mixed lots to the log.
//
// Version 1.6.0:
//  * Mixed occupancy with industry: any two or three of R, C and I on one lot (RC, RI, CI, RCI); industrial
//    purposes can be the primary class.
//
// Version 1.7.0:
//  * Mixed traffic: lots whose travel population has a class other than their zone's make commuter and freight
//    trips for it (UpdateTrafficVolume hook, MixedTraffic in SC4SIM.ini).
//
// Version 1.7.1:
//  * Commute destinations: GetJobs also counts the secondary commercial and industrial jobs of mixed lots, so they
//    reach the lot's maximum trip capacity and commuters can end their trips there.
//
// Version 1.8.0:
//  * Manufacturing (I-M) zone on a reused zone slot, Spaceport (13) by default (src/zones, [ManufacturingZone] in
//    SC4SIM.ini, IMZone / IMZoneConvert / IMZoneInfo cheats). Experimental and off by default.
//    See docs/manufacturing-zone.md.
//
// Version 1.9.0:
//  * Afterlife: DLL version of AFTERLIFE.lua (src/afterlife, [Afterlife] in SC4SIM.ini). Registers
//    run_afterlife_balance_variables and get_news_ticker_character in the advisor Lua over the Lua ones.
//    See docs/afterlife.md.
//
// Version 1.9.3:
//  * Game fix: cSC4Lot::UpdateJobs reads the $$ and $$$ trip capacities for their own wealth (the "high-tech
//    industry has no $$$ jobs" bug; src/fixes, [GameFixes] in SC4SIM.ini). See docs/game-fixes.md.
//
// Version 1.9.4:
//  * Deathcare: cemeteries and crematoria collect the Afterlife's dead by radius and capacity (src/afterlife/Deathcare.cpp,
//    [Afterlife] DEATHCARE keys). See docs/deathcare.md.
//
// Version 1.10.0:
//  * Game fix: phantom funding sliders. Department budgets resync each locally funded line item's full funding with
//    the buildings' current costs before the monthly recalculation, so a mod that changes a civic building's monthly
//    cost no longer drives its funding slider to 0 % or 120 % (src/fixes/BudgetFixes.cpp, [GameFixes]
//    FundingSliderFix; FundingResync and FundingReset cheats). See docs/game-fixes.md.
//  * RemovePhantomBudgetItems cheat: port of sc4-remove-phantom-budget-items by Nicholas Hayes (MIT), merged with the
//    author's consent.
//  * Fixed Underfunded Notices (FUN) by CoriBoom, included in CAM: the priority of each of its eight notices comes
//    from SC4SIM.ini ([UnderfundedNotices]: Urgent or MedHigh preset, per-notice overrides), set in the advisor Lua
//    when a city opens (src/advisors). See docs/underfunded-notices.md.
//
// Version 1.11.0:
//  * Game fix: port upgrades. A staged port (BSC Functional Seaports) no longer loses its Demand Satisfied relief
//    (industrial caps) and jobs at every upgrade: the old stage's demand effects are removed with its own building
//    type before the next stage replaces it (src/fixes/PortUpgradeFix.cpp, [GameFixes] PortUpgradeFix).
//    See docs/game-fixes.md.
//  * Seaport demand cap fix: port of sc4-seaport-demand-cap-fix by Nicholas Hayes (LGPL 2.1), merged with the
//    author's consent. Seaport trips use the industrial factor for industrial cap relief and the commercial factor
//    for commercial relief (src/fixes/SeaportDemandCapFix.cpp, [GameFixes] SeaportDemandCapFix;
//    LogIndustrialDemandValues cheat).
//
// Version 1.12.0: power-pole styles can come from pole-style exemplars in any plugin (type 0x6534284A, group
// 0x5C4DB000, read at the first city), as well as from SC4SIM.ini, which keeps priority on equal names. The P3
// styles of the SIM package moved from SC4SIM.ini to CAM_PowerPoleStyles.dat (tools/pole-styles).
//
// Version 1.11.1 (fixes from the static review of 1.11.0 against 1.1.641):
//  * Power poles: the texture rebind resets the zoom global to 5 (zooms are 0-4; 0 left a texture registered at zoom 0
//    unbound); floor/wall textures look the pole up from Draw's +0x120 subobject; per-wire width, wire/buoy textures and
//    buoy size are resolved while drawing (they survive save/load and RemoveConnection); FAR/custom poles get private
//    connection-point tables (Read no longer writes into the shared vanilla tables); RemoveConnection re-aligns
//    follow-span pads; zoned cells keep the game's building/network/lot checks; GetControlPoints is called __thiscall;
//    no exception on non-ANSI paths; interdependent patches are installed all-or-nothing and verified before writing.
//  * Manufacturing zone: ZoneSlot 10 or 13 only, IMZoneRevert cheat.
//  * Afterlife/Deathcare: real generation resets only (not ageing/averaging onto the reset age), reset age read from the
//    game tuning, void grid getters, DEATHCARE_NOTIFY_NEARLY_FULL=0 means never, state kept in the city file.
//  * Water: both query table entries patched; non-producers left to the game. Budget: funded-item references released.
//    Mixed: one secondary type per class in the census, trips appended like the game, commercial trip lists left alone,
//    GetJobs declared void. Standalone DLLs detected wherever they are loaded. [DEBUG] lines only with DebugLog.
//  * Diagnostic cheats (MixedOccupancy, IMZoneInfo, FundingResync, LogIndustrialDemandValues) only with
//    [SC4SIM] DebugCheats=true.
//
// Version 1.13.1:
//  * Seaport demand cap fix: the game code is patched when the first city opens, and only if no plugin already swaps the
//    two factors in the demand simulator exemplar (for example "Demand Simulator Update for Seaports.dat"). With both
//    corrections a seaport trip gave 2 of industrial cap relief again instead of 20.
//
// Version 1.13.2:
//  * Port upgrade fix: the new stage gets its demand effects at once, at the old stage's utilisation, instead of at the
//    next monthly update: no more months without cap relief after an upgrade.
//
// Version 1.13.3:
//  * Mixed occupancy: the GetJobs hook returns the game's value again (lost since 1.11.1), so the query variables
//    #jobs_low_wealth#, #jobs_medium_wealth# and #jobs_high_wealth# of sc4-query-ui-hooks no longer show 0.
//
// Version 1.14.0:
//  * Company names: the tokens #manufacturer_name#, #construction_company_name# and #service_company_name# in the building
//    query windows, from exemplar properties (LTEXT keys) instead of Lua (src/query, [CompanyNames] in SC4SIM.ini). Needs
//    sc4-query-ui-hooks. See docs/company-names.md.
//
// Version 1.15.0:
//  * Company names: translated labels for the names (#manufacturer_label#, ...), used by the new query windows of the power
//    buildings for a game without NEON (tools/power-query, CAM_Power_Query.dat). See docs/power-query.md.
//
// The reward creators themselves are Lua (create_reward_utilities, ...): reward scripts call them while the game
// compiles them, before any DLL can reach the city's Lua, so they live in the SIM Lua package 0x0151A000.
#include "SimLog.h"
#include "afterlife/Afterlife.h"
#include "mixed/MixedOccupancy.h"
#include "powerpoles/PowerPoleCustomization.h"
#include "query/CompanyNames.h"
#include "water/AdvancedWater.h"
#include "zones/ManufacturingZone.h"
#include "fixes/TripCapacityFix.h"
#include "fixes/BudgetFixes.h"
#include "fixes/PortUpgradeFix.h"
#include "fixes/SeaportDemandCapFix.h"
#include "advisors/UnderfundedNotices.h"
#include "power/PowerGraphHistory.h"
#include "water/WaterGraphHistory.h"
#include "safety/CrimeGraphHistory.h"
#include "safety/FireGraphHistory.h"
#include "safety/HealthGraphHistory.h"
#include "population/PopulationGraphHistory.h"
#include "population/EducationGraphHistory.h"
#include "economy/AdvisorGraphHistory.h"
#include "ui/GraphButtons.h"
#include "ui/GraphLegendPatch.h"
#include "version.h"

#include "cIGZCOM.h"
#include "cIGZFrameWork.h"
#include "cIGZMessage2Standard.h"
#include "cIGZMessageServer2.h"
#include "cIGZMessageTarget2.h"
#include "cISC4AdvisorSystem.h"
#include "cISC4City.h"
#include "cISCLua.h"
#include "cRZAutoRefCount.h"
#include "cRZCOMDllDirector.h"
#include "GZCLSIDDefs.h"
#include "GZServPtrs.h"
#include "cIGZCheatCodeManager.h"
#include "cISC4App.h"
#include "SCLuaUtil.h"

#include <array>
#include <string_view>

static constexpr uint32_t kSimDirectorID = 0xC4511A01;
static constexpr uint32_t kMsgPostCityInit = 0x26D31EC1;
static constexpr uint32_t kMsgPreCityShutdown = 0x26D31EC2;
static constexpr uint32_t kMsgCheatIssued = 0x230E27AC;
static constexpr uint32_t kMsgPostSave = 0x26C63345;
static constexpr uint32_t kMsgLoad = 0x26C63341; // Void1: the city file being loaded (cIGZPersistDBSegment)
static constexpr uint32_t kMsgSave = 0x26C63344; // Void1: the city file being saved (cIGZPersistDBSegment)

namespace
{
	int32_t Version(lua_State* state)
	{
		cRZAutoRefCount<cISCLua> lua = SCLuaUtil::GetISCLuaFromFunctionState(state);
		if (!lua)
		{
			return 0; // no result: sim.version() returns nil
		}
		lua->PushString(SIM_DLL_VERSION_STR);
		return 1;
	}

	// Every message the director subscribes to, for all modules (removed again at shutdown).
	constexpr std::array<uint32_t, 6> kSubscribedMessages = {
		kMsgPostCityInit, kMsgPreCityShutdown, AdvancedWater::kMessageSimNewMonth, kMsgPostSave, kMsgLoad, kMsgSave };

	// Reward creators added by the SIM Lua, and the Maxis ones they complete.
	constexpr std::array<const char*, 4> kSimRewardCreators = {
		"create_reward_utilities", "create_reward_transportation", "create_reward_environment", "create_reward_health_education" };
	constexpr std::array<const char*, 3> kMaxisRewardCreators = {
		"create_reward_cityplanning", "create_reward_finances", "create_reward_safety" };

	bool IsGlobalFunction(cISCLua* lua, const char* name)
	{
		lua->GetGlobal(name);
		const bool result = lua->IsFunction(-1);
		lua->Pop(1);
		return result;
	}
}

class SimDllDirector final : public cRZCOMDllDirector, public cIGZMessageTarget2
{
public:
	uint32_t GetDirectorID() const override { return kSimDirectorID; }

	bool QueryInterface(uint32_t riid, void** ppvObj) override
	{
		if (riid == GZCLSID::kcIGZMessageTarget2)
		{
			*ppvObj = static_cast<cIGZMessageTarget2*>(this);
			AddRef();
			return true;
		}
		return cRZCOMDllDirector::QueryInterface(riid, ppvObj);
	}
	uint32_t AddRef() override { return cRZCOMDllDirector::AddRef(); }
	uint32_t Release() override { return cRZCOMDllDirector::Release(); }

	bool OnStart(cIGZCOM* pCOM) override
	{
		SimLog::Open();
		SimLog::Write(SimLog::Level::Info, "SC4 SIM DLL " SIM_DLL_VERSION_STR);
		PowerPoleCustomization::OnStart();
		AdvancedWater::OnStart();
		MixedOccupancy::OnStart();
		ManufacturingZone::OnStart();
		TripCapacityFix::OnStart();
		BudgetFixes::OnStart();
		PortUpgradeFix::OnStart();
		SeaportDemandCapFix::OnStart();
		UnderfundedNotices::OnStart();
		PowerGraphHistory::OnStart();
		WaterGraphHistory::OnStart();
		CrimeGraphHistory::OnStart();
		FireGraphHistory::OnStart();
		HealthGraphHistory::OnStart();
		PopulationGraphHistory::OnStart();
		EducationGraphHistory::OnStart();
		AdvisorGraphHistory::OnStart();
		GraphButtons::OnStart();
		GraphLegendPatch::OnStart();
		Afterlife::OnStart();
		CompanyNames::OnStart();
		cIGZFrameWork* const framework = pCOM->FrameWork();
		if (framework->GetState() < cIGZFrameWork::kStatePreAppInit) framework->AddHook(this);
		else PostAppInit();
		return true;
	}

	bool PostAppInit() override
	{
		// One subscription per message for all modules: modules never subscribe themselves.
		cIGZMessageServer2Ptr ms2;
		if (ms2)
		{
			for (uint32_t type : kSubscribedMessages)
			{
				if (!ms2->AddNotification(this, type))
				{
					SimLog::Write(SimLog::Level::Error, "Could not subscribe to message 0x%08X.", type);
				}
			}
		}
		else
		{
			SimLog::Write(SimLog::Level::Error, "Message server unavailable: no city notifications.");
		}

		PowerPoleCustomization::PostAppInit(this);
		AdvancedWater::PostAppInit();
		MixedOccupancy::PostAppInit();
		ManufacturingZone::PostAppInit();
		TripCapacityFix::PostAppInit();
		BudgetFixes::PostAppInit();
		PortUpgradeFix::PostAppInit();
		SeaportDemandCapFix::PostAppInit();
		GraphButtons::PostAppInit();
		GraphLegendPatch::PostAppInit();

		// Cheat codes (keepwires, ScanPumps, MixedOccupancy, IMZone, RemovePhantomBudgetItems...) are registered by the modules; the notification is added once here.
		cISC4AppPtr app;
		if (app)
		{
			if (cIGZCheatCodeManager* cheats = app->GetCheatCodeManager())
			{
				cheats->AddNotification2(this, 0);
				cheatManager = cheats;
			}
		}
		return true;
	}

	bool PostAppShutdown() override
	{
		if (cheatManager)
		{
			cheatManager->RemoveNotification2(this, 0);
			cheatManager.Reset();
		}
		cIGZMessageServer2Ptr ms2;
		if (ms2)
		{
			for (uint32_t type : kSubscribedMessages)
			{
				ms2->RemoveNotification(this, type);
			}
		}
		GraphButtons::PostAppShutdown();
		GraphLegendPatch::PostAppShutdown();
		SeaportDemandCapFix::PostAppShutdown();
		PortUpgradeFix::PostAppShutdown();
		BudgetFixes::PostAppShutdown();
		TripCapacityFix::PostAppShutdown();
		ManufacturingZone::PostAppShutdown();
		MixedOccupancy::PostAppShutdown();
		AdvancedWater::PostAppShutdown();
		PowerPoleCustomization::PostAppShutdown(this);
		return true;
	}

	bool DoMessage(cIGZMessage2* message) override
	{
		const uint32_t type = message->GetType();
		if (type == kMsgPostCityInit)
		{
			PostCityInit(static_cast<cISC4City*>(static_cast<cIGZMessage2Standard*>(message)->GetVoid1()));
			PowerPoleCustomization::DoMessage(message);
			AdvancedWater::DoMessage(message);
			MixedOccupancy::DoMessage(message);
			ManufacturingZone::DoMessage(message);
			Afterlife::DoMessage(message);
			BudgetFixes::DoMessage(message);
			SeaportDemandCapFix::DoMessage(message);
			UnderfundedNotices::DoMessage(message);
			CompanyNames::DoMessage(message);
		}
		else if (type == kMsgPreCityShutdown || type == kMsgCheatIssued)
		{
			PowerPoleCustomization::DoMessage(message);
			AdvancedWater::DoMessage(message);
			MixedOccupancy::DoMessage(message);
			ManufacturingZone::DoMessage(message);
			Afterlife::DoMessage(message);
			BudgetFixes::DoMessage(message);
			SeaportDemandCapFix::DoMessage(message);
			CompanyNames::DoMessage(message);
		}
		else if (type == AdvancedWater::kMessageSimNewMonth)
		{
			AdvancedWater::DoMessage(message);
			MixedOccupancy::DoMessage(message);
			Afterlife::DoMessage(message);
			PowerGraphHistory::DoMessage(message);
			WaterGraphHistory::DoMessage(message);
			CrimeGraphHistory::DoMessage(message);
			FireGraphHistory::DoMessage(message);
			HealthGraphHistory::DoMessage(message);
			PopulationGraphHistory::DoMessage(message);
			EducationGraphHistory::DoMessage(message);
			AdvisorGraphHistory::DoMessage(message);
		}
		else if (type == kMsgPostSave || type == kMsgLoad || type == kMsgSave)
		{
			Afterlife::DoMessage(message);
		}
		return true;
	}

private:
	cRZAutoRefCount<cIGZCheatCodeManager> cheatManager;

	void PostCityInit(cISC4City* city)
	{
		cISC4AdvisorSystem* advisors = city ? city->GetAdvisorSystem() : nullptr;
		cISCLua* lua = advisors ? advisors->GetScriptingContext() : nullptr;
		if (!lua)
		{
			SimLog::Write(SimLog::Level::Error, "City opened without an advisor scripting context: nothing registered.");
			return;
		}

		lua->GetGlobal("sim");
		const bool exists = lua->IsTable(-1);
		lua->Pop(1);
		if (!exists)
		{
			lua->NewTable();
			lua->SetGlobal("sim");
		}
		const auto status = SCLuaUtil::RegisterLuaFunction(lua, "sim", "version", Version);
		if (status != SCLuaUtil::RegisterLuaFunctionStatus::Ok)
		{
			SimLog::Write(SimLog::Level::Error, "Could not register sim.version (status %d).", static_cast<int>(status));
		}

		lua->GetGlobal("sim_advisor_rewards");
		const bool simLua = lua->IsTable(-1);
		lua->Pop(1);
		if (simLua)
		{
			lua->GetGlobal("sim_advisor_rewards");
			lua->PushString("version");
			lua->GetTable(-2);
			const char* version = lua->IsString(-1) ? lua->ToString(-1) : "?";
			SimLog::Write(SimLog::Level::Info, "SIM Lua advisor rewards %s loaded.", version);
			lua->Pop(2);
		}
		else
		{
			SimLog::Write(SimLog::Level::Warning,
				"SIM Lua advisor rewards not loaded: CAM_LUA_Controller.dat without the package 0x0151A000?");
		}
		for (const char* name : kSimRewardCreators)
		{
			const bool ok = IsGlobalFunction(lua, name);
			SimLog::Write(ok ? SimLog::Level::Info : SimLog::Level::Warning, "%s: %s", name, ok ? "available" : "MISSING");
		}
		for (const char* name : kMaxisRewardCreators)
		{
			if (!IsGlobalFunction(lua, name)) SimLog::Write(SimLog::Level::Warning, "%s (Maxis): MISSING", name);
		}
	}
};

cRZCOMDllDirector* RZGetCOMDllDirector()
{
	static SimDllDirector sDirector;
	return &sDirector;
}
