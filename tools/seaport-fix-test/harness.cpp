// Test of src/fixes/SeaportFixModel.h without the game. See README.md.
#include "SeaportFixModel.h"

#include <cstdio>
#include <initializer_list>

namespace
{
	int failures = 0;

	void Check(bool ok, const char* what)
	{
		std::printf("%s  %s\n", ok ? "ok  " : "FAIL", what);
		if (!ok) ++failures;
	}

	struct Relief { float industrial, commercial; };

	// The two terms of EvaluateConnectionUtilization for one seaport trip: the original code reads the factors swapped.
	Relief ReliefPerTrip(const SeaportFixModel::TripFactors& factors, bool codeFixed)
	{
		return codeFixed ? Relief{ factors.industrial, factors.commercial } : Relief{ factors.commercial, factors.industrial };
	}

	void TestDoubleCorrection()
	{
		const SeaportFixModel::TripFactors stock{ 2.0f, 20.0f };
		const SeaportFixModel::TripFactors swapped{ 20.0f, 2.0f }; // Demand Simulator Update for Seaports.dat

		Check(ReliefPerTrip(stock, false).industrial == 2.0f, "the game bug: stock data, original code gives 2 of industrial relief");
		Check(ReliefPerTrip(swapped, true).industrial == 2.0f, "the reported bug: swapped data and fixed code give 2 again");

		for (const auto& factors : { stock, swapped })
		{
			const Relief relief = ReliefPerTrip(factors, !SeaportFixModel::DataCorrectsSwap(factors));
			Check(relief.industrial == 20.0f && relief.commercial == 2.0f, "with the guard a trip gives 20 industrial, 2 commercial");
		}
		Check(!SeaportFixModel::DataCorrectsSwap({ 5.0f, 5.0f }), "equal factors are not a data correction");
	}

	// A demand cap and the port's entry, as the port developer and UpdateOccupantEffects handle them.
	struct Port
	{
		float cap = 0.0f;         // relief on the cap
		float relief = 0.0f;      // Demand Satisfied of the current stage
		float utilisation = 0.0f; // entry +0x1C

		void Update(float oldValue, float newValue) { cap += relief * (newValue - oldValue); }
		void Month(float newUtilisation) { Update(utilisation, newUtilisation); utilisation = newUtilisation; }
		bool UpgradeTo(float newRelief, bool succeeds = true)
		{
			return SeaportFixModel::ReplaceStage(utilisation,
				[&](float u) { Update(u, 0.0f); return true; },
				[&] { relief = succeeds ? newRelief : 0.0f; return succeeds; },
				[&](float u) { Update(0.0f, u); return true; });
		}
		void Demolish() { Month(0.0f); }
	};

	void TestUpgrades()
	{
		// BRT Seaport stages (docs/game-fixes.md). Utilisations are binary fractions, so the sums are exact.
		Port port;
		port.relief = 2400.0f;
		port.Month(1.0f);
		for (float stage : { 7200.0f, 12000.0f, 16400.0f, 21200.0f, 25600.0f, 30400.0f, 35200.0f })
		{
			Check(port.UpgradeTo(stage) && port.cap == stage, "relief of the new stage right after the upgrade");
			port.Month(0.5f);
			Check(port.cap == stage * 0.5f, "the next month applies the real utilisation");
			port.Month(1.0f);
		}
		port.Demolish();
		Check(port.cap == 0.0f, "nothing is left after the demolition");

		Port container; // PEG Container Port: 2400 at every stage
		container.relief = 2400.0f;
		container.Month(1.0f);
		Check(container.UpgradeTo(2400.0f) && container.cap == 2400.0f, "equal stages: no gap in the relief at the upgrade");

		Port failed;
		failed.relief = 2400.0f;
		failed.Month(1.0f);
		Check(!failed.UpgradeTo(7200.0f, false) && failed.cap == 0.0f && failed.utilisation == 0.0f,
			"failed upgrade: the demolished stage leaves nothing behind");

		Port idle;
		idle.relief = 2400.0f;
		Check(idle.UpgradeTo(7200.0f) && idle.cap == 0.0f, "no utilisation: nothing applied");

		// The lot's building type is unknown: the game upgrades and its own bookkeeping is left alone.
		float utilisation = 1.0f;
		bool upgraded = false;
		const bool result = SeaportFixModel::ReplaceStage(utilisation, [](float) { return false; },
			[&] { return upgraded = true; }, [](float) { return true; });
		Check(result && upgraded && utilisation == 1.0f, "unknown old stage: as the game does");
	}
}

int main()
{
	TestDoubleCorrection();
	TestUpgrades();
	std::printf("failures: %d\n", failures);
	return failures == 0 ? 0 : 1;
}
