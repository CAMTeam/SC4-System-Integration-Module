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

	// Replaces a port stage and keeps the demand simulator's books balanced. `utilisation` is the one applied to the
	// demand simulator for this port. The callbacks:
	//   removeOld(u): takes out the old stage's effects at utilisation u; false if they cannot be identified;
	//   upgrade():    the game's upgrade; false if it fails;
	//   addNew(u):    adds the new stage's effects at utilisation u; false if they cannot be identified.
	// The new stage starts at the old one's utilisation, so the port gives relief without a gap until the next monthly
	// update, which removes exactly what was added here and applies the real utilisation. If the upgrade fails or the new
	// stage is unknown, nothing is applied and `utilisation` stays 0.
	template <typename RemoveOld, typename Upgrade, typename AddNew>
	bool ReplaceStage(float& utilisation, RemoveOld removeOld, Upgrade upgrade, AddNew addNew)
	{
		const float carried = utilisation;
		if (carried == 0.0f || !removeOld(carried)) return upgrade();
		utilisation = 0.0f;
		const bool upgraded = upgrade();
		if (upgraded && addNew(carried)) utilisation = carried;
		return upgraded;
	}
}
