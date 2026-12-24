# Mixed occupancy test

Tests `src/mixed/MixedOccupancyModel.cpp`, the rules and formulas of the mixed occupancy that need no game code
(`docs/mixed-occupancy.md`). From the repository root:

```sh
g++ -std=c++20 -I src/mixed tools/mixed-occupancy-test/harness.cpp src/mixed/MixedOccupancyModel.cpp -o mixed-occupancy-test
./mixed-occupancy-test
```

It prints one line per check and `failures: 0`, and exits with 1 on any failure.
