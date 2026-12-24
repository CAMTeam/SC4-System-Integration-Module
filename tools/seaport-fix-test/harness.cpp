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
}

int main()
{
	TestDoubleCorrection();
	std::printf("failures: %d\n", failures);
	return failures == 0 ? 0 : 1;
}
