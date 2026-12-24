// SC4 SIM: decisions of the two seaport fixes, without any game code, so they can be tested without the game
// (tools/seaport-fix-test). Used by SeaportDemandCapFix.cpp and PortUpgradeFix.cpp.
#pragma once

namespace SeaportFixModel
{
	// Cap relief per seaport trip, as the demand simulator's tuning exemplar names the two factors.
	struct TripFactors
	{
		float commercial; // property 0x4A1F38C7
		float industrial; // property 0x4A1F38CA
	};

	// The game reads the two factors swapped. Some mods work around it by swapping the values in the exemplar
	// (20 and 2 instead of the stock 2 and 20), which is right only while the game code stays as shipped: with the code
	// fixed too, the two corrections cancel out and a trip gives 2 of industrial relief again.
	inline bool DataCorrectsSwap(const TripFactors& factors)
	{
		return factors.commercial > factors.industrial;
	}
}
