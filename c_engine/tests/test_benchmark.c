#include "benchmark.h"
#include <stdio.h>
#include <math.h>
#define CHECK(x) do { if(!(x)) {fprintf(stderr,"FAIL line %d: %s\n",__LINE__,#x);return 1;} } while(0)
int main(void) {
    BenchmarkResult r;
    for(int a=0;a<3;a++) {
        CHECK(benchmark_search(1000,100,a,&r));
        CHECK(r.size==1000 && r.repetitions==100 && r.comparisons>0 && isfinite(r.mean_ms) && r.mean_ms>=0);
        printf("Search %d: %.6f ms, %.2f comparisons\n",a,r.mean_ms,r.comparisons);
    }
    for(int a=0;a<2;a++) for(int s=0;s<4;s++) {
        CHECK(benchmark_sort(100,3,a,s,&r));
        CHECK(r.comparisons>0 && isfinite(r.mean_ms) && r.mean_ms>=0);
        if(a==0 && s==1) CHECK(r.comparisons==4950);
        printf("Sort %d scenario %d: %.6f ms\n",a,s,r.mean_ms);
    }
    CHECK(!benchmark_sort(10000,1,0,1,&r));
    CHECK(!benchmark_search(0,1,0,&r));
    CHECK(!benchmark_search(100,0,0,&r));
    CHECK(!benchmark_sort(100,1,2,0,&r));
    for(int s=0;s<2;s++) CHECK(benchmark_route(100,s,&r));
    puts("BUTUN BENCHMARK TESTLERI BASARILI!");return 0;
}
