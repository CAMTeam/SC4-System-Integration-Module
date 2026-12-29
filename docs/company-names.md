# Company names in the query windows

Since 1.14.0. Not yet tested in game.

A building query window can show who made, built and services the building, without Lua: each building carries the
company names as exemplar properties, so one window can serve many buildings.

## Tokens and properties

| Token | Property | ID |
|---|---|---|
| `#manufacturer_name#` | Manufacturer Name Key | `0x14ED080B` |
| `#construction_company_name#` | Construction Company Name Key | `0xF1159F61` |
| `#service_company_name#` | Service Company Name Key | `0x295DD526` |

Since 1.15.0 each name has a label in the game's language, empty when the building has no such name, plus one for the jobs:
`#manufacturer_label#`, `#construction_company_label#`, `#service_company_label#`, `#civic_jobs_label#`. Their texts are in
`CAM_Power_Query_Locale_<code>.dat` ([power-query.md](power-query.md)).

Write the token in the caption of the query UI, or in the LTEXT that its `captionres` names.

Each property is a `Uint32` with 3 values: Type (always `0x2026960B`), Group and Instance of the LTEXT with the name, like
the game's *User Visible Name Key* (`0x8A416A99`). They are defined in
[New_Properties.xml](https://github.com/CAMTeam/New_Properties.xml). In a text exemplar or exemplar patch:

```text
0x14ED080B:{"Manufacturer Name Key"}=Uint32:3:{0x2026960B,0x<group>,0x<instance>}
```

- The name is read in the game's language (Group + language offset), then in the base group.
- The name can contain the game's own tokens, for example `#city# Department of Water and Power`. Do not use tokens of
  other DLLs in it: they may not be ready when the name is read.
- A building without the property shows an empty name. So does a wrong key (not 3 values, another Type, or an LTEXT that
  does not exist), which is also written to `SC4SIM.log`.
- Token names are lower case.

## Requirements

[sc4-query-ui-hooks](https://github.com/0xC0000054/sc4-query-ui-hooks), which tells SC4SIM when a building query opens.
Without it, or without SC4SIM, the window shows the name of the token (`manufacturer_name`). The tokens work only in building query windows, not
in menus or advisor messages. `[CompanyNames] Enabled=false` in `SC4SIM.ini` turns them off.

## Why a DLL is needed

The game can put a property in a text by itself, with `#d:<property>#` and `#m:<property>#`, but only a number: the
function that resolves them (`0x0078EAC0` in 1.1.641, source: disassembly) accepts integers and floats and refuses
strings. The game adds it only for a moment, while it prepares the name and description of an item (seen for menu items).

SC4SIM patches no game code for this. It uses `cISCStringDetokenizer::AddUnknownTokenReplacementMethod`, as
sc4-query-ui-hooks does for its own tokens, and reads the names as the game reads a *User Visible Name Key*
(`0x00603220`, `0x00603040`).
