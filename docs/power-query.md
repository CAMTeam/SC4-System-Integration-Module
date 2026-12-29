# Query windows of the power buildings

Since 1.15.0. Not yet tested in game.

NEON has one query window per type of power building, with the values of its grid. These are the same windows for a
game **without NEON**: the values of the game, plus the company names, jobs and pollution of the building.

| Type | Window (`0x00000000 / 0x96A006B0`) | Maxis window it comes from |
|---|---|---|
| High / medium / low voltage transformers | `0xBB353120` / `0xBB353030` / `0xBB353020` | `0x2A56675C` |
| Base / Intermediate / Peak plants | `0xBB3530C0` / `0xBB353160` / `0xBB353090` | `0xEA5655E4` |
| Waste to energy | `0xBB3531D0` | `0x6A562F56` |
| Fusion | `0xBB353088` | `0xEA5655E4` |
| Batteries | `0xBB353040` | `0x2A56675C` |

## Same IDs as NEON

The IDs are those of
[NEON's windows](https://github.com/CAMTeam/SC4-Nex-gen-Energy-Operating-System) on purpose. A lot names one window in
*Query exemplar GUID* (`0x2A499F85`) and works in both cases: of two files with the same ID the game keeps the one that
it loads **last**, so NEON's window wins if NEON loads after SC4SIM. The game loads the folders in alphabetical order: keep
these files in a folder that comes before NEON's, such as `050-load-first` of sc4pac.

If the windows of NEON's plants do not show the *City-wide Power Network*, these files load after NEON's: move them.

NEON's office window (`0xBB353200`) has no version here: it shows only values of NEON's grid.

## Contents

The Maxis rows stay as they are, with the controls that the game fills. Only the monthly cost of transformers and
batteries uses another control (`0x106C` instead of `0x1049`): the one of the Maxis window reads the cost of landmarks
only. The window is 92 pixels wider and has these rows
more:

| Row | Source |
|---|---|
| Civic jobs, by wealth | `#jobs_low_wealth#`, ... of sc4-query-ui-hooks |
| Pollution at the centre (always in English) | `#pollution_at_center#` of sc4-query-ui-hooks |
| Manufacturer, construction and service company | SC4SIM, [company-names.md](company-names.md) |

A company without a name leaves its row empty, label included.

## Requirements

[sc4-query-ui-hooks](https://github.com/0xC0000054/sc4-query-ui-hooks) and `SC4SIM.dll` 1.15.0. Without them, or with
`[CompanyNames] Enabled=false`, the new rows show the names of the tokens.

The files are made by [`tools/power-query`](../tools/power-query/README.md).
