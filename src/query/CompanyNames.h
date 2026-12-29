// SC4 SIM: company names in the building query windows, from exemplar properties instead of Lua. Driven by
// SimDllDirector. Notes: docs/company-names.md.
#pragma once

class cIGZMessage2;

namespace CompanyNames
{
	// Reads [CompanyNames] from SC4SIM.ini.
	void OnStart();
	// PostCityInit (0x26D31EC1) and PreCityShutdown (0x26D31EC2): starts and stops listening to the query windows.
	void DoMessage(cIGZMessage2* message);
}
