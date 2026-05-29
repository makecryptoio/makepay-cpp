# Contributing

Thanks for improving the MakePay C++ SDK.

```bash
cmake -S . -B build -DMAKEPAY_BUILD_TESTS=ON
cmake --build build --parallel
ctest --test-dir build --output-on-failure
node scripts/validate.mjs
```

Keep credentials out of tests, examples, and CI logs.

