# Company names test

Tests `src/query/CompanyNameModel.h`, the part of the company name tokens that needs no game code
(`docs/company-names.md`). From the repository root:

```sh
g++ -std=c++20 -I src/query tools/company-names-test/harness.cpp -o company-names-test
./company-names-test
```

It prints one line per check and `failures: 0`, and exits with 1 on any failure.
