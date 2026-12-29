# SC4SIM — SC4 System Integration Module DLL for SimCity 4

[![License: LGPL v2.1](https://img.shields.io/badge/License-LGPL_v2.1-blue.svg)](LICENSE)
![Version](https://img.shields.io/badge/version-1.10.0-informational)
![Game](https://img.shields.io/badge/SimCity_4-1.1.641-success)
![Platform](https://img.shields.io/badge/platform-Windows_x86-lightgrey)
[![Build](https://github.com/CAMTeam/SC4-System-Integration-Module/actions/workflows/build.yml/badge.svg?branch=master)](https://github.com/CAMTeam/SC4-System-Integration-Module/actions/workflows/build.yml)

**SC4SIM.dll** is the DLL of the **SC4 System Integration Module (SIM)** of the
[Colossus Addon Mod](https://github.com/UlisseWolf/Colossus_Addon_Mod) for SimCity 4 Deluxe / Rush Hour.
SIM collects shared game systems that any mod can rely on, without forcing players to install a specific mod
such as NEON.

**Documentation:** the [Player Guide and the Modding Specification](https://camteam.github.io/) are on the Colossus Addon Mod documentation site.

> **Status:** version 1.10.0, built with MSVC. Advisor rewards, power poles, water management, mixed occupancy and the manufacturing zone are tested in game; the 1.9.3 Afterlife changes (generation resets, saved totals), the 1.9.4 deathcare and the 1.10.0 budget fixes are not yet.

---

## Contents

- [Features](#features)
- [Requirements](#requirements)
- [Installation](#installation)
- [Advisor rewards](#advisor-rewards)
- [Advanced Water Management](#advanced-water-management)
- [Mixed R, C and I occupancy](#mixed-r-c-and-i-occupancy)
- [Manufacturing (I-M) zone](#manufacturing-i-m-zone)
- [Custom power poles](#custom-power-poles)
- [Afterlife](#afterlife)
- [Configuration](#configuration)
- [Building](#building)
- [Releases](#releases)
- [Repository layout](#repository-layout)
- [Credits](#credits)
- [License](#license)

## Features

| Feature | Since | Summary |
| --- | --- | --- |
| Advisor reward creators | 1.0.0 | `create_reward_utilities`, `create_reward_transportation`, `create_reward_environment` and `create_reward_health_education`, so a reward can come from the right advisor. |
| `sim` Lua table | 1.0.0 | `sim.version()` lets scripts detect the DLL. When a city opens, the DLL logs whether the SIM Lua and every reward creator are available. |
| Custom power poles | 1.1.0 | Custom cable geometry, wire appearance, named pole styles switched with Tab, fractional-angle (FAR) power lines and the `keepwires` cheat. |
| Power lines across zones | 1.3.0 | Power poles can stand on empty zones and farm fields, so lines are no longer cut by zones wider than the pole spacing. |
| Dezoning under poles | 1.4.0 | The cell under every new pole loses its zone (optionally also on farm fields). |
| Mixed R, C and I occupancy | 1.5.0 | Residents, commercial and industrial jobs in one building (RC, RI, CI or RCI) with independent capacities, census demand for all of them, and the `MixedOccupancy` cheat. 1.5.1: the game itself fills the secondary types. 1.6.0: industry. 1.7.0: trips for the secondary classes. 1.7.1: secondary jobs as commute destinations. Tested in game with the test lots. 1.13.3: the job counts of sc4-query-ui-hooks (`#jobs_low_wealth#`, `#jobs_medium_wealth#`, `#jobs_high_wealth#`) no longer show 0. *1.13.3 not yet tested in game.* |
| Manufacturing (I-M) zone | 1.8.0 | A zone of its own for manufacturing industry, on a reused zone slot (Spaceport by default): I-M grows only there, I-D and I-HT never do. `IMZone`, `IMZoneConvert` and `IMZoneInfo` cheats. |
| Afterlife | 1.9.0 | The DLL version of `AFTERLIFE.lua`: fictitious Winner / Sinner / I.M.P. statistics, registered over the Lua functions, with the balance constants in the DLL and in `SC4SIM.ini`. 1.9.1: the real constants, a 60-character news roster and Afterlife headlines in the news ticker; `AFTERLIFE.lua` and `PACK_CONSTANTS.lua` are no longer needed. 1.9.2: Hell's natives (Hellborn) always outnumber the Souls in Hell, and Heaven gets its own native population (Heavenborn), always larger than the Souls in Heaven, shown in the church query. 1.9.3: deaths from the game's life expectancy and from the residential simulator's generation resets (old age or premature), judgment by the EQ of each wealth level, the education reference fixed (100 on the 0-200 EQ scale), the totals saved with the city. 1.9.4: deathcare, cemeteries and crematoria that collect the dead by radius and capacity, with uncollected dead lowering the health of their tract (see `docs/deathcare.md`). *Calculation checked against the reference Lua; news and queries tested in game, the 1.9.3 tract reading not yet.* |
| Game fixes | 1.9.3 | `cSC4Lot::UpdateJobs` reads the $$ and $$$ trip capacities for their own wealth: fixes the "high-tech industry has no $$$ jobs" bug for every building (also the Medical Clinic, the solar and nuclear plants and mixed lots). Two bytes, checked before patching. 1.10.0: phantom funding sliders. A mod that changes the monthly cost of civic buildings already in the city no longer drives their funding sliders to 0 % or 120 %. The `FundingResync` and `FundingReset` cheats are included, along with `RemovePhantomBudgetItems`, merged from [sc4-remove-phantom-budget-items](https://github.com/0xC0000054/sc4-remove-phantom-budget-items) with the author's consent. See `docs/game-fixes.md`. *1.10.0 not yet tested in game.* |
| Underfunded notice priorities | 1.10.0 | The priority of each of the eight notices of CoriBoom's Fixed Underfunded Notices (FUN, included in CAM) comes from `SC4SIM.ini`: the Urgent or Med-High preset of the two original files, or a priority per notice. See `docs/underfunded-notices.md`. *Not yet tested in game.* |
| Advanced Water Management | 1.2.0 | The real efficiency of water buildings in the query dialog and tool tip, a monthly warning for fresh or salt water pumps that produce nothing, and the `ScanPumps` cheat. |
| Power graph by energy class | 1.13.0 | The Power graph shows the energy bought and sold and the production of each energy class (coal, oil, natural gas, nuclear fission, nuclear fusion, solar, wind, geothermal, hydroelectric, tidal, microwave, biomass, generators, waste to energy), recorded monthly in the city history. See `docs/power-graph.md`. *Not yet tested in game.* |
| Water graph by source and wastewater | 1.13.0 | The Water graph shows the water bought and sold, the water from aquifers, fresh water and salt water, the wastewater produced, treated by treatment plants and recycled by sewage plants, recorded monthly in the city history. See `docs/water-graph.md`. *Not yet tested in game.* |
| Crime and Police & Jails graphs | 1.13.0 | The Crime graph adds unsolved crimes, criminals and inmates to the crimes and arrests; the new Police & Jails graph shows police coverage, average crime, police efficiency (as in CAM's Police panel) and jail occupancy, recorded monthly in the city history. See `docs/crime-graph.md`. *Not yet tested in game.* |
| Population R/C/I and Demand Forecast graphs | 1.13.0 | Population R/C/I: total population, residents, commercial and industrial jobs, workforce. Demand Forecast: the demand simulator's extrapolated R / C / I demand and the workforce demand over time. See `docs/population-graph.md`. *Not yet tested in game.* |
| Wider Graphs window and legend | 1.13.0 | The Graphs window is 40 pixels wider (CAM_UI.dat) and the legend of the line graphs gets the extra width (code patch, `[GraphWindow] LegendExtraWidth`), so long plot names such as Nuclear Fission fit on one line. See `docs/power-graph.md`. *Not yet tested in game.* |
| Afterlife graph | 1.13.0 | New graph under Health: the Afterlife module's monthly deaths, premature deaths, I.M.P. kills, Winners, Sinners and redeemed, and deathcare's buried, cremated and uncollected dead. See `docs/afterlife.md`. *Not yet tested in game.* |
| Economy and transport graphs | 1.13.0 | Funds adds loans and borrowing limit; City Income/Expenses adds tax income, neighbour deals and loan payments; new Tax Rates (12 rates), Mass Transit (station use per transit type) and Traffic Congestion (every network, potholes) graphs. See `docs/economy-transport-graphs.md`. *Not yet tested in game.* |
| Jobs & Pop., Life Expectancy and Education graphs | 1.13.0 | Jobs & Pop. adds total jobs (C + I) and the workforce; Life Expectancy adds the best and worst neighbourhood; Education adds education coverage, school / library / museum grades and the best and worst neighbourhood EQ. See `docs/population-graph.md`. *Not yet tested in game.* |
| Health graph | 1.13.0 | New graph under Life Expectancy: health coverage, average health (CAM's Health Rating), health grade, hospital occupancy, hospitals and clinics, recorded monthly in the city history. See `docs/health-graph.md`. *Not yet tested in game.* |
| Fire Protection graph | 1.13.0 | New graph: fire coverage, average fire protection against average flammability (same 0-256 scale), fire outbreaks and fire stations, recorded monthly in the city history. See `docs/fire-graph.md`. *Not yet tested in game.* |
| Graph buttons | 1.13.0 | The Graphs window gets a button for every graph exemplar with *Graph Button Cell* (instances up to 0xFF, in the cell it names), added when a city opens; a new graph is just a new exemplar. Graph exemplars without the property (Maxis originals, older mods) are ignored, so they cannot conflict with CAM's; without any (CAM data missing) the window stays vanilla. Included: Afterlife, Tax Rates, Mass Transit, Traffic Congestion, Population R/C/I, Demand Forecast, Health, Police & Jails, Fire Protection, Power Grid, Water Grid, a richer Crime graph, and one Pollution graph (air, water, garbage, radiation) in place of Air and Water Pollution (*Graph Button Hidden*). See `docs/graph-window.md`. *Not yet tested in game.* |
| Power Grid graph | 1.13.0 | New graph: power demand, unused power and production by load class (base, intermediate, peak); with the NEON mod installed, also NEON's load balance, peak shortage and free grid capacities, read automatically from its Lua. See `docs/power-grid-graph.md`. *Not yet tested in game.* |
| Water Grid graph | 1.13.0 | New graph: water demand and surplus, watered and unwatered buildings, pipes, distressed and burst pipes, water sources and polluted sources. See `docs/water-grid-graph.md`. *Not yet tested in game.* |
| Company names in queries | 1.14.0 | `#manufacturer_name#`, `#construction_company_name#` and `#service_company_name#` in a building query show the names given by the building's exemplar properties (LTEXT keys), without Lua. Needs sc4-query-ui-hooks. *Not yet tested in game.* See `docs/company-names.md`. |
| Power query windows | 1.15.0 | Query windows for power plants, waste to energy, transformers and batteries with company names, jobs and pollution, for a game without NEON; NEON replaces them with its own if it loads after them (same IDs). Data: `CAM_Power_Query.dat`. Needs sc4-query-ui-hooks. *Not yet tested in game.* See `docs/power-query.md`. |

## Requirements

- SimCity 4 Deluxe / Rush Hour **1.1.641** on Windows. The power-pole and water hooks stay off on any other version.
- The [SIM package](https://community.simtropolis.com/files/file/36978-sc4-system-integration-module-sim/):
  - its `CAM_LUA_Controller.dat` holds the advisor reward Lua;
  - its `CAM_Locale_en.dat` holds the water warning texts.
- [sc4-query-ui-hooks](https://github.com/0xC0000054/sc4-query-ui-hooks): optional, needed for the water
  building hover tool tip, the values of deathcare buildings and the company names in the queries.

**Do not** install these DLLs as well, because SC4SIM includes them. If one is loaded, SC4SIM leaves that feature to
it and says so in the log:
- `SC4PowerPoleCustomizationSample.dll` from sc4-render-services;
- `AdvancedWaterManagement.dll`.

## Installation

1. Download `SC4SIM-<version>.zip` from the [Releases](../../releases) page, or build `SC4SIM.dll` yourself (see
   [Building](#building)).
2. Copy `SC4SIM.dll` and, optionally, `SC4SIM.ini` to your SimCity 4 **Plugins** folder.
3. Start the game. `SC4SIM.log`, created next to the DLL, should report:
   - `SC4 SIM DLL 1.15.0`;
   - `PowerPoleCustomization: installed N of N patches`;
   - `AdvancedWater: installed the water building query UI hook`;
   - `MixedOccupancy: enabled (...)`;
   - `ManufacturingZone: enabled, zone slot 13 ...` (on by default);
   - `Afterlife: run_afterlife_balance_variables registered` when a city opens;
   - `FundingSliderFix: department budgets resync full funding with the buildings' current costs every month.`
   - `PortUpgradeFix: port upgrades move the demand effects from the old stage to the new one.`

## Advisor rewards

Maxis only provides reward creators for three advisors: `create_reward_cityplanning`, `create_reward_finances` and
`create_reward_safety`. SIM adds the other four:

| Function | Advisor |
| --- | --- |
| `create_reward_utilities('<building IID>')` | Utilities |
| `create_reward_transportation('<building IID>')` | Transportation |
| `create_reward_environment('<building IID>')` | Environment |
| `create_reward_health_education('<building IID>')` | Health & Education |

They behave exactly like `create_reward_cityplanning`:
- they create a `cSC4RewardAdvice` record (class 0xAA371C32) with `once = 0` and the advisor's own advice type;
- each one is defined only if no other file has already defined it.

The functions are plain Lua, in [`lua/sim_advisor_rewards.lua`](lua/sim_advisor_rewards.lua). The SIM ships this
script inside `CAM_LUA_Controller.dat` as entry `CA63E2A3 / 4A5E8EF6 / 8151A000`, in Lua package **0x0151A000**.

The game compiles Lua packages in ascending order, so scripts that use these functions need a higher package
number. The DLL is not needed for them to work: the game runs reward scripts while it compiles them, before any DLL
can reach the city's Lua.

```lua
--#-package:0c000000# -- any package number above 0151a000
a = create_reward_utilities('E0C896CC')
function a.condition() return game.g_city_population > 50000 end
a.title   = [[text@...]]
a.message = [[text@...]]
```

## Advanced Water Management

A port of null 45's [sc4-advanced-water-management](https://github.com/0xC0000054/sc4-advanced-water-management),
which improves the game's handling of water buildings that draw from fresh or salt water instead of an aquifer.

- **Query dialog.** The efficiency meter of a water building shows its real efficiency. A fresh or salt water pump
  that produces nothing, because it was placed too far from its water source, shows 0%.
- **Hover tool tip.** With [sc4-query-ui-hooks](https://github.com/0xC0000054/sc4-query-ui-hooks) installed:
  - water buildings get a tool tip with the same efficiency meter;
  - the tool tip shows a message when the building is shut down by pollution.
- **Monthly check.** Once a month, the DLL warns with a notification if a fresh or salt water pump produces nothing.
  It shows one message per month.
- **`ScanPumps` cheat.** Runs the same check on demand.

**Differences from the original DLL:**
- log in `SC4SIM.log`;
- an `[AdvancedWaterManagement]` `Enabled` switch in `SC4SIM.ini`;
- the query hook is installed at application start (PostAppInit);
- no dependency on the Windows Implementation Library.

The game addresses and behaviour are unchanged.

## Mixed R, C and I occupancy

> Tested in game with the SC4SIM test lots. Test it on a copy of a city.

In the base game, Allow Joint Occupancy only lets several occupant types split **one** building's capacity. SC4SIM
lets a building hold residents, commercial jobs and industrial jobs, with independent capacities. Any two classes
work (RC, RI, CI), and so do all three (RCI).

**Which buildings.** A building is mixed when its exemplar has all of the following; every other building is
unchanged:
- `Allow Joint Occupancy` (0x27812836) = true;
- `Purpose` = Residence, Services, Office, Agriculture, Processing, Manufacturing or High Tech. This is the primary
  class: the zone the building grows in;
- a `Capacity Satisfied` (0x27812834) that lists types of at least two classes, and no other type:
  - residential: R$, R$$, R$$$;
  - commercial: CS$, CS$$, CS$$$, CO$$, CO$$$;
  - industrial: I-A 0x4100, I-D 0x4200, I-M 0x4300, I-HT 0x4400.

Examples:
- Purpose Residence, Wealth 2, Capacity Satisfied `0x1020, 120, 0x3120, 30`: 120 R$$ residents and 30 CS$$
  jobs (RC).
- Purpose Manufacturing, Wealth 2, Capacity Satisfied `0x4300, 80, 0x3120, 10`: a factory with a shop (IC). It
  grows in industrial zones.
- Purpose Residence, Wealth 2, Capacity Satisfied `0x1020, 120, 0x3120, 20, 0x4300, 15`: flats, shops and a
  workshop (RCI).

**Wealth.** The game fills a secondary type only from a developer with the lot's wealth. Use secondary types with
the building's own wealth; industrial types have a fixed wealth:

| Type | Game wealth |
| --- | --- |
| R$, CS$, I-A (0x4100) | 1 |
| R$$, CS$$, CO$$, I-D (0x4200), I-M (0x4300) | 2 |
| R$$$, CS$$$, CO$$$, I-HT (0x4400) | 3 |

**What changes, for mixed lots only:**
- **Available capacity.** The capacities of the classes are independent. Within one class, the types (for example
  R$ and R$$, or I-D and I-M) stay exclusive, as in a building without joint occupancy.
- **Occupancy.** It counts only the primary class, so the secondary class cannot make the building decline.
- **Secondary population.** The game's own growth code fills it, with its usual random spread and schedule. The
  growth pass of each developer type reaches every lot whose wealth equals its own, and the capacity hook gives it
  the room. So the secondary types must have the building's own wealth (see the table above).
- **Demand.** The demand census also counts the secondary types: the residential formula for R, the job formula
  for C and I.
- **Trips.** The game makes trips from the lot's zone only: commuters in R zones, freight in I zones, nothing in C
  zones. SC4SIM also lets secondary residents commute and secondary industry ship freight, with the game's
  formulas, and a lot can hold both kinds of trips. Secondary shop and industry jobs also count in the lot's trip
  capacity, so commuters can work there. `MixedTraffic=false` turns all of this off.
- **`MixedOccupancy` cheat** (diagnostic: needs `[SC4SIM] DebugCheats=true`). Writes every mixed lot, with the population and capacity of each type, to
  `SC4SIM.log`. It also flags a secondary type whose wealth differs from the lot's, because the game never fills
  it. It changes nothing.

**Limits:**
- the game refreshes a lot's trip capacity only when its jobs change by more than 10%, so new secondary jobs may
  become destinations with a delay;
- the query dialog shows the primary capacity only;
- without the DLL, a saved city falls back to the game's shared-pool rule.

The reverse-engineering notes are in [`docs/mixed-occupancy.md`](docs/mixed-occupancy.md).

## Manufacturing (I-M) zone

> **On by default.** Set `Enabled=false` in `[ManufacturingZone]` to turn it off. It acts in every city you open.
> Checked against the 1.1.641 executable and tested in game.
> Test it on a copy of a region.

In the base game the I-D, I-M and I-HT developers all ask for the same zone, so dirty, manufacturing and high-tech
industry mix freely. SC4SIM can give manufacturing a zone of its own. The game has exactly 16 zone types and the
save format is sized for them, so the new zone **reuses a slot**: Spaceport (13) by default, or Military (10).

- **Growth.** The I-M developer asks for the new zone; every growth stage fits it; there is no land-value wealth
  test in it, as in the other industrial zones. I-M grows only in the new zone; I-D and I-HT never grow there.
- **Placing it.** The `IMZone` cheat toggles a brush: while it is on, the **Dense Industrial** zone tool places the
  I-M zone. `IMZoneConvert` turns every empty dense industrial cell into the I-M zone; `IMZoneRevert` turns every
  empty I-M cell back into dense industry (do it, and rezone the I-M lots, before removing the DLL).
- **`IMZoneInfo` cheat** (diagnostic: needs `[SC4SIM] DebugCheats=true`). Writes the status and counters to `SC4SIM.log`.
- **Safety.** The DLL measures the game's functions before patching them (vtable addresses, calling convention,
  argument order, the answers of the original rule functions) and installs nothing it cannot confirm.

**Limits:**
- the zone colour, cursor and menu item need `SC4SIM_ManufacturingZone.dat`; the DLL gives the slot the sizes and
  costs of medium industry, also with zoning mods that override the Zone Manager exemplar;
- a city saved with I-M zones and opened without the module sees them as Spaceport (or Military);
- pollution, traffic and crime may treat the zone like the slot's original type: this is what the in-game test has
  to check.

The hook plan, the safety checks and the open points are in [`docs/manufacturing-zone.md`](docs/manufacturing-zone.md).

## Custom power poles

A port of caspervg's **custom-powerlines** work
([sc4-render-services, branch `re/custom-powerlines`](https://github.com/caspervg/sc4-render-services/tree/re/custom-powerlines)).
SC4SIM includes only the power-pole module: it does not contain SC4RenderServices or ImGui, and does not need them.

- **Cable geometry.** A pole prop exemplar can declare, for each connection direction:
  - how many cables it carries (1–15) and exactly where each one attaches;
  - wire width and sag;
  - wire and water-crossing (buoy) textures;
  - foundation textures.

  The properties are 0xB22A0000–0xB22A0013, documented in [`docs/power-pole-customization.md`](docs/power-pole-customization.md).
  Props without them render exactly as in the base game.
- **Pole styles.** A style chooses a pole model for every combination of connected headings (`REG.*`);
  `InterPoleDistance` sets the pole spacing, 1–50 cells (vanilla 10). Styles come from pole-style exemplars in any
  plugin .dat (since 1.12, read when the first city opens) and from named `[PowerPoles.<name>]` sections in
  `SC4SIM.ini`, which win on equal names. With the power-line tool active, **Tab** / **Shift+Tab** cycle through the
  styles; the active style is written to the log. See "Pole styles in a .dat" in
  [`docs/power-pole-customization.md`](docs/power-pole-customization.md) and `tools/pole-styles`.
- **FAR power lines.** Drags snap automatically to 33.7°, 26.6°, 18.4° and 9.5° and use the style's `FAR-*` models
  or the `[PowerPoles.FAR]` defaults. Hold **Shift** for a regular line. See
  [`docs/far-power-lines-design.md`](docs/far-power-lines-design.md).
- **`keepwires` cheat.** Toggles whether power lines are rerouted when the zoning underneath changes.
- **P3 poles** *(SIM Experimental package)*. `CAM_PowerPoles.dat` holds 20 pole prop exemplars from the sample of
  sc4-render-services; their meshes, from Metarvo's P3 set (MTO P3) and included with his permission, are in
  `CAM_PowerPoles_Models.dat`: wood H-frame and
  Texas steel V poles, and wood H-frame tangents for the four FAR angles. `CAM_PowerPoleStyles.dat` defines the styles
  P3Wood (with the FAR tangents) and P3Steel (in `SC4SIM.ini` until 1.11); a commented `[PowerPoles.FAR]` section in
  `SC4SIM.ini` uses the tangents for every style.
- **Across zones and farm fields** *(SC4SIM addition, not in the original sample)*. In the base game a pole can
  never stand on a zoned cell, so a zone or a farm field wider than the pole spacing cuts the line. SC4SIM lets
  poles stand on empty zones and on farm fields; lots with a building still block. `CrossZones=false` turns it
  off.
- **Dezoning under poles** *(SC4SIM addition)*. When a drag ends, the cell under each new pole loses its zone.
  - Lots with a building are never touched.
  - On a farm field the game demolishes that field lot (it cannot take one cell from a lot) and the farm grows new
    fields around the pole; `DezoneFieldCells=false` keeps fields untouched.
  - The reverse-engineering notes are in [`docs/power-lines-across-zones.md`](docs/power-lines-across-zones.md).

**Differences from the original sample:**
- no ImGui status overlay;
- settings in `SC4SIM.ini` (`[SC4PowerPoleCustomization]`, plus a `DebugLog` switch);
- log in `SC4SIM.log`;
- the original director is now a module driven by the single SC4SIM director.

The hook sites, addresses and exemplar properties are unchanged.

```ini
[SC4PowerPoleCustomization]
Enabled=true
DebugLog=false
MaxPointsPerDirection=8

;[PowerPoles.Wood]
;REG.None=0x06000205
;REG.X+Z=0x06000105
;InterPoleDistance=7
```

The reverse-engineering notes behind every address are in [`docs/sc4-powerline-tool-re.md`](docs/sc4-powerline-tool-re.md).

## Afterlife

> **Calculation checked against the reference Lua; news ticker and queries tested in game; the 1.9.3 tract reading and saved totals not yet.**

Winners in Heaven, Sinners in Hell, Hell's native population, I.M.P. clients and kills, with their headlines in the
news ticker. The numbers are fictitious and cosmetic: the module only reads the city's health, crime, education and
population values and never changes the real simulation.

- When a city opens, the DLL registers `run_afterlife_balance_variables(ret_type)` and
  `get_news_ticker_character(event_type)` in the advisor Lua and copies every result into `afterlife_grid_var`.
- The constants and the news roster (60 Hazbin Hotel and Helluva Boss characters, 7 events) are in the DLL; each
  constant can be overridden in `[Afterlife]` of `SC4SIM.ini`. `AFTERLIFE.lua` and `PACK_CONSTANTS.lua` are no longer
  part of the pack.
- The news needs `afterlife_news.lua` inside `CAM_LUA_Controller.dat` and the ticker lines in
  `CAM_Afterlife_News_en.dat`, both generated by `tools/afterlife-news/build_news.py`.

Details, the news events and the tests are in [`docs/afterlife.md`](docs/afterlife.md).

## Configuration

`SC4SIM.ini` sits next to the DLL; without it, the defaults are used. See the [template](SC4SIM.ini).

| Section | Key | Default | Effect |
| --- | --- | --- | --- |
| `[SC4SIM]` | `DebugCheats` | `false` | Registers the diagnostic cheats too (`MixedOccupancy`, `IMZoneInfo`, `FundingResync`, `LogIndustrialDemandValues`). |
| `[AdvancedWaterManagement]` | `Enabled` | `true` | Turns Advanced Water Management on or off. |
| `[MixedOccupancy]` | `Enabled` | `true` | Turns mixed R, C and I occupancy on or off. |
| | `DebugLog` | `false` | Writes the cheat's report of the mixed lots to `SC4SIM.log` at the start of every month. |
| | `MixedTraffic` | `true` | Commuters and freight for the secondary classes, and secondary jobs as commute destinations. |
| `[Afterlife]` | `Enabled` | `true` | Registers the DLL version of the Afterlife functions in the advisor Lua. |
| `[CompanyNames]` | `Enabled` | `true` | Company name tokens in the building queries. |
| `[PowerGraph]` | `Enabled` | `true` | Records the monthly production of each energy class for the Power graph. |
| `[WaterGraph]` | `Enabled` | `true` | Records the monthly water by source and wastewater for the Water graph. |
| `[EconomyGraph]` | `Enabled` | `true` | Records the monthly loans, tax income, neighbour deals, loan payments and tax rates. |
| `[TransportGraph]` | `Enabled` | `true` | Records the monthly mass transit station use, network congestion and potholes. |
| `[EducationGraph]` | `Enabled` | `true` | Records the monthly education coverage, school / library / museum grades and neighbourhood EQ for the Education graph. |
| `[PopulationGraph]` | `Enabled` | `true` | Records the monthly workforce and R / C / I demand forecast for the Population R/C/I and Demand Forecast graphs. |
| `[HealthGraph]` | `Enabled` | `true` | Records the monthly health coverage, health, health grade, hospital occupancy, hospitals and clinics for the Health graph. |
| `[FireGraph]` | `Enabled` | `true` | Records the monthly fire outbreaks and fire stations for the Fire Protection graph. |
| `[CrimeGraph]` | `Enabled` | `true` | Records the monthly criminals, inmates, unsolved crimes, police efficiency and jail occupancy for the Crime and Police & Jails graphs. |
| `[GraphWindow]` | `Enabled` | `true` | Adds a button in the Graphs window for every graph exemplar with Graph Button Cell; others are ignored. |
| `[GraphWindow]` | `LegendExtraWidth` | `40` | Extra width in pixels of the line graphs' legend (0 = vanilla, at most 200); CAM_UI.dat widens the window by 40. |
| `[ManufacturingZone]` | `Enabled` | `true` | Turns the I-M zone on or off. |
| | `ZoneSlot` | `13` | Zone slot reused for the I-M zone: 13 Spaceport or 10 Military (other values refused). |
| | `StageHook` | `true` | Every growth stage fits the slot; required for the I-M redirect. |
| | `RCIZoneHook` | `true` | `IsRCIZone` answers true for the slot. |
| | `IgnoreLandValue` | `true` | No land-value wealth test in the slot. |
| | `IndustrialTuning` | `true` | The slot gets the zone sizes and costs of medium industry. |
| | `ZoneTexture` | `0x5C4D0D10` | Zone colour texture (burnt orange, in `SC4SIM_ManufacturingZone.dat`); `0` = medium industrial. |
| | `DragColour` | `0xDE681CFF` | Drag colour, RRGGBBAA. |
| | `Cursor` | `0x5C4D0D20` | Zone tool cursor (in `SC4SIM_ManufacturingZone.dat`); `0` = game cursor. |
| | `ZoneName` | `0x5C4D0D04` | Zone name in the hover tooltip (LTEXT in group `0xEA5524EB`); `0` = the slot's game name. |
| `[GameFixes]` | `TripCapacityWealthFix` | `true` | Fixes the $$ / $$$ trip capacity bug of `cSC4Lot::UpdateJobs` (no $$$ high-tech jobs). |
| | `FundingSliderFix` | `true` | Fixes the phantom funding sliders: department budgets resync full funding with the buildings' current costs. |
| | `FundingSliderResetStuck` | `false` | When a city opens and a department needed a resync, a department left at 0 % or at its maximum goes back to 100 %. |
| | `RemovePhantomBudgetItems` | `true` | Registers the `RemovePhantomBudgetItems` cheat. |
| | `PortUpgradeFix` | `true` | Fixes port upgrades: a staged seaport no longer loses its industrial cap relief at every upgrade. |
| | `SeaportDemandCapFix` | `true` | Seaport trips give industrial cap relief with the industrial factor (port of sc4-seaport-demand-cap-fix), unless a plugin already corrects the factors in the demand simulator exemplar; `LogIndustrialDemandValues` cheat with `[SC4SIM] DebugCheats=true`. |
| `[UnderfundedNotices]` | `Enabled` | `true` | Sets the priorities of the Fixed Underfunded Notices (FUN) when a city opens. |
| | `Preset` | `Urgent` | `Urgent` or `MedHigh`, as CoriBoom's two files. |
| | `HospitalUnderfunded`, `SchoolUnderfunded`, `LibraryUnderfunded`, `MuseumUnderfunded`, `HealthStrike`, `SchoolStrike`, `FireStrike`, `PoliceStrike` | empty | Priority of one notice over the preset: `VeryLow`, `Low`, `MedLow`, `MedMedLow`, `Medium`, `MedHigh`, `High`, `Urgent` or 0–100. |
| `[SC4PowerPoleCustomization]` | `Enabled` | `true` | Turns the custom power poles on or off. |
| | `CrossZones` | `true` | Lets poles stand on empty zones and farm fields. |
| | `DezoneUnderPoles` | `true` | Removes the zone from the cell of every new pole when the drag ends. |
| | `DezoneFieldCells` | `true` | Also on farm fields; the game demolishes that field lot. |
| | `DebugLog` | `false` | Writes every `[DEBUG]` line to `SC4SIM.log`: the power-pole traces and the monthly deathcare totals. |
| | `MaxPointsPerDirection` | `8` | Maximum number of cables per direction (1–15). |
| `[PowerPoles.<name>]` | `REG.*`, `FAR-*`, `InterPoleDistance` | — | Pole styles, see above (they can also come from exemplars in a .dat). |

## Building

**Visual Studio 2022 or later** with the *Desktop development with C++* workload. The power-pole hooks use x86
MSVC inline assembly, so the Microsoft compiler is required: MinGW and clang are not supported.

The [gzcom-dll](https://github.com/SC4SDK/gzcom-dll) SDK is a git submodule in `vendor/gzcom-dll`, so clone with
submodules:

```sh
git clone --recursive -b staging https://github.com/CAMTeam/SC4-System-Integration-Module.git
```

In a copy cloned without `--recursive`, or to move the SDK to its latest commit, run:

```sh
git submodule update --init --remote
```

A ZIP downloaded from GitHub does not contain the submodule: clone the repository instead.

1. Open `SC4SIM.sln`.
2. Build the only configuration, **Release | x86**.
3. The output is `bin\Release\SC4SIM.dll`.

**CMake** works as well:

```bat
cmake -S . -B build -A Win32
cmake --build build --config Release
```

Dependencies:
- `vendor/gzcom-dll`, the [SC4SDK gzcom-dll](https://github.com/SC4SDK/gzcom-dll) as a git submodule;
- `vendor/mINI`, the INI parser, included in the repository;
- the DLL also links Windows' `version.lib`.

The C runtime is linked statically, so players do not need the Visual C++ Redistributable.

## Releases

Work goes into `staging`, the default branch; `master` only receives `staging` for releases. The workflows in
`.github/workflows`:

- `build.yml` builds `SC4SIM.dll` with CMake (Release | x86) on every push to `staging` or `master` and every pull
  request into them, and keeps it as a workflow artifact with `SC4SIM.ini`.
- `tests.yml` runs the tests that need neither the game nor MSVC (the Afterlife equivalence test of
  `tools/afterlife-test`, the mixed occupancy rules of `tools/mixed-occupancy-test` and the tests of the PR checks
  script) on the same pushes and pull requests.
- `pr-checks.yml` checks every pull request into `staging`: the AI disclosure and the adversarial review of
  `.github/pull_request_template.md` are filled in, no AI attribution footer (except "Generated by Claude Code" in the
  description) or AI co-author trailer is in the description or the commits, and no SC4 package file (`.dat`, `.SC4Lot`, `.SC4Desc`,
  `.SC4Model`) is committed. Contributors and coding agents follow [`AGENTS.md`](AGENTS.md).
- `release.yml` runs for a `vMAJOR.MINOR.PATCH` tag (or `v1.13.0-rc.1` for a prerelease). It refuses tags on commits
  that are not in `master` and tags that do not match `SIM_DLL_VERSION_STR` in `src/version.h`. Then the reusable
  workflow of [sc4-dll-actions](https://github.com/memo33/sc4-dll-actions) builds `SC4SIM-<tag>-win32.zip`
  (`SC4SIM.dll`, `SC4SIM.ini`, `README.txt`, the Lua sources in `Lua/`, the licenses in `Licenses/` and
  `SHA256SUMS.txt`), attests the zip and the DLL, and leaves them in a draft release.

To release, bump `src/version.h`, merge `staging` into `master`, then tag the merge commit and push the tag:

```sh
git checkout master && git merge staging && git push origin master
git tag v1.13.0 && git push origin v1.13.0
```

Anyone can check a download:

```sh
gh attestation verify SC4SIM-v1.13.0-win32.zip --repo CAMTeam/SC4-System-Integration-Module \
  --deny-self-hosted-runners --signer-repo memo33/sc4-dll-actions \
  --signer-digest c7aa3d2d748a9bd52a573a79f1f6ba78dde6f25f
```

The repository moved from `UlisseWolf` to the `CAMTeam` organization on 4 December 2026. The attestation
of a release built before the move names the old repository: verify it with
`--repo UlisseWolf/SC4-System-Integration-Module`.

Publishing the draft starts `sc4pac.yml`, which updates the package in an
[sc4pac](https://memo33.github.io/sc4pac/) channel with
[sc4pac-release-action](https://github.com/caspervg/sc4pac-release-action). It skips prereleases and is off until:

1. a fork of the channel exists (default `sebamarynissen/simtropolis-channel`),
2. the environment `sc4pac` (tags `v*` only) has the secret `SC4PAC_FORK_TOKEN`, a fine-grained token with
   *Contents: Read and write* on that fork,
3. the repository variable `SC4PAC_ASSET_ID` names the release zip's asset in the channel (`SC4PAC_CHANNEL` for
   another channel).

Dependabot proposes updates of the actions to `master` once a month.

## Repository layout

```
src/                 SC4SIM director, log and version
src/powerpoles/      custom power-pole module (ported from sc4-render-services)
src/water/           Advanced Water Management module (ported from sc4-advanced-water-management)
src/mixed/           mixed R, C and I occupancy module
src/zones/           manufacturing (I-M) zone module
src/afterlife/       Afterlife module (statistics and news roster)
src/query/           company names in the building query windows
src/advisors/        advisor notices (Fixed Underfunded Notices priorities)
src/fixes/           game bug fixes (trip capacity by wealth, budget: phantom funding sliders and phantom budget items)
lua/                 sim_advisor_rewards.lua (advisor reward creators)
docs/                power-pole, mixed occupancy, I-M zone and Afterlife documentation and README.it.md (Italian notes)
vendor/              gzcom-dll (git submodule), mINI
SC4SIM.ini           settings template
```

## Credits

- **Ulisse Wolf**: SC4 System Integration Module and the Colossus Addon Mod.
- **caspervg**: [sc4-render-services](https://github.com/caspervg/sc4-render-services) and the custom power-line
  research and implementation this DLL ports.
- **null 45 (Nicholas Hayes)**: [sc4-advanced-water-management](https://github.com/0xC0000054/sc4-advanced-water-management)
  and [sc4-query-ui-hooks](https://github.com/0xC0000054/sc4-query-ui-hooks), and
  [sc4-remove-phantom-budget-items](https://github.com/0xC0000054/sc4-remove-phantom-budget-items), merged into
  SC4SIM with his consent.
- **CoriBoom (CorinaMarie and Cyclone Boom)**: [Fixed Underfunded Notices (FUN)](https://community.simtropolis.com/forums/topic/760743-local-hospital-pockets-picked-and-other-fun-dialog-boxes/), included in CAM.
- **SC4SDK contributors**: [gzcom-dll](https://github.com/SC4SDK/gzcom-dll), from the original SDK by
  [nsgomez](https://github.com/nsgomez/gzcom-dll).
- **caspervg**: the GitHub workflows of [sc4-seamless-region](https://github.com/caspervg/sc4-seamless-region);
  **memo33**: the attested release build of [sc4-dll-actions](https://github.com/memo33/sc4-dll-actions).
- **metayeti**: [mINI](https://github.com/metayeti/mINI).

## License

This project is licensed under the **GNU Lesser General Public License, version 2.1**. See [`LICENSE`](LICENSE).

Third-party code keeps its own license:
- `src/powerpoles`: ported from sc4-render-services, LGPL 2.1
  ([`src/powerpoles/LICENSE-sc4-render-services.txt`](src/powerpoles/LICENSE-sc4-render-services.txt));
- `src/water`: ported from sc4-advanced-water-management, including the sc4-query-ui-hooks interface headers,
  MIT ([`src/water/LICENSE-sc4-advanced-water-management.txt`](src/water/LICENSE-sc4-advanced-water-management.txt));
- `src/fixes/BudgetFixes.cpp`, `RemovePhantomBudgetItems` cheat: ported from sc4-remove-phantom-budget-items, MIT
  ([`src/fixes/LICENSE-sc4-remove-phantom-budget-items.txt`](src/fixes/LICENSE-sc4-remove-phantom-budget-items.txt));
- `src/fixes/SeaportDemandCapFix.cpp`: ported from sc4-seaport-demand-cap-fix by Nicholas Hayes, LGPL 2.1, merged with
  the author's consent ([`src/fixes/LICENSE-sc4-seaport-demand-cap-fix.txt`](src/fixes/LICENSE-sc4-seaport-demand-cap-fix.txt));
- `vendor/gzcom-dll` (git submodule): LGPL 2.1;
- `vendor/mINI`: MIT.

SimCity 4 is a trademark of Electronic Arts Inc. This project is not affiliated with or endorsed by Electronic Arts.
