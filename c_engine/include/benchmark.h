#ifndef BENCHMARK_H
#define BENCHMARK_H
#if defined(_WIN32) && defined(HOSPITAL_BUILD_DLL)
#define BENCH_API __declspec(dllexport)
#else
#define BENCH_API
#endif
/* Times are mean milliseconds per operation, including instrumentation.
   Search excludes preparation. Sort excludes input copying. */
typedef struct {
    int size, repetitions, algorithm, scenario;
    double mean_ms, comparisons, swaps, moves, preparation_ms;
} BenchmarkResult;
/* Search: 0 AVL, 1 binary, 2 linear. Mixed successful/missing queries. */
BENCH_API int benchmark_search(int size, int repetitions, int algorithm, BenchmarkResult* out);
/* Sort: 0 quick, 1 merge. Scenario: 0 shuffled, 1 sorted, 2 reverse, 3 repeated keys. */
BENCH_API int benchmark_sort(int size, int repetitions, int algorithm, int scenario, BenchmarkResult* out);
/* Graph: scenario 0 normal, 1 lift link closed. */
BENCH_API int benchmark_route(int repetitions, int scenario, BenchmarkResult* out);
#endif
