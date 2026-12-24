# Seaport fix test

Tests `src/fixes/SeaportFixModel.h`, the decisions of the seaport fixes that need no game code (`docs/game-fixes.md`).
From the repository root:

```sh
g++ -std=c++20 -I src/fixes tools/seaport-fix-test/harness.cpp -o seaport-fix-test
./seaport-fix-test
```

It prints one line per check and `failures: 0`, and exits with 1 on any failure.
