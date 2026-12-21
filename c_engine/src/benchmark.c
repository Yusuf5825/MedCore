#include "benchmark.h"
#include "patient.h"
#include "avl.h"
#include "sorting.h"
#include "search.h"
#include "graph.h"
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#ifdef _WIN32
#include <windows.h>
#endif

static double now_ms(void) {
#ifdef _WIN32
    LARGE_INTEGER t, f;
    QueryPerformanceCounter(&t);
    QueryPerformanceFrequency(&f);
    return 1000.0 * (double)t.QuadPart / (double)f.QuadPart;
#else
    struct timespec t;
    timespec_get(&t, TIME_UTC);
    return 1000.0 * t.tv_sec + t.tv_nsec / 1000000.0;
#endif
}
static uint32_t rng_next(uint32_t* s) {
    *s ^= *s << 13; *s ^= *s >> 17; *s ^= *s << 5; return *s;
}
static Patient* make_data(int n) {
    Patient* a = malloc((size_t)n * sizeof *a);
    if (!a) return NULL;
    for (int i=0; i<n; ++i) {
        a[i] = createPatient(i+1, "Benchmark", "Test", 18+i%70, "Test");
        a[i].registration_order = i+1;
    }
    return a;
}
int benchmark_search(int n, int reps, int algorithm, BenchmarkResult* out) {
    if (!out || n<1 || n>100000 || reps<1 || reps>10000 || algorithm<0 || algorithm>2) return 0;
    *out = (BenchmarkResult){0};
    out->size=n; out->repetitions=reps; out->algorithm=algorithm;
    double start=now_ms();
    Patient* a=make_data(n);
    if (!a) return 0;
    AVLNode* root=NULL;
    if (algorithm==0) {
        for(int i=0;i<n;i++) root=insertPatient(root,a[i]);
        if(countPatients(root)!=n) {freeTree(root); free(a); return 0;}
    }
    out->preparation_ms=now_ms()-start;
    uint32_t seed=123456789u;
    double comparisons=0;
    start=now_ms();
    for(int i=0;i<reps;i++) {
        int target=(i%4==0)? n+1 : (int)(rng_next(&seed)%(uint32_t)n)+1;
        SearchStats s;
        int found=0;
        if(algorithm==0) {
            AVLNode* p=avlSearchWithStats(root,target,&s);
            found=p!=NULL;
            if(p && p->patient.id!=target) goto fail;
        } else {
            int index=algorithm==1?binarySearch(a,n,target,&s):linearSearch(a,n,target,&s);
            found=index>=0;
            if(found && (index>=n || a[index].id!=target)) goto fail;
        }
        if(found!=(target<=n)) goto fail;
        comparisons+=s.comparisons;
    }
    out->mean_ms=(now_ms()-start)/reps;
    out->comparisons=comparisons/reps;
    freeTree(root); free(a); return 1;
fail:
    freeTree(root); free(a); return 0;
}
int benchmark_sort(int n, int reps, int algorithm, int scenario, BenchmarkResult* out) {
    if(!out || n<1 || n>100000 || reps<1 || reps>30 || algorithm<0 || algorithm>1 || scenario<0 || scenario>3) return 0;
    /* Lomuto pivot can cause quadratic time and deep recursion. */
    if(algorithm==0 && n>5000 && scenario!=0) return 0;
    *out=(BenchmarkResult){0};
    out->size=n; out->repetitions=reps; out->algorithm=algorithm; out->scenario=scenario;
    double start=now_ms();
    Patient* a=make_data(n); Patient* work=malloc((size_t)n*sizeof *work);
    unsigned char* seen=calloc((size_t)n,1);
    if(!a || !work || !seen) {free(a);free(work);free(seen);return 0;}
    uint32_t seed=987654321u;
    if(scenario==0 || scenario==3) {
        for(int i=n-1;i>0;i--) {
            int j=(int)(rng_next(&seed)%(uint32_t)(i+1));
            Patient t=a[i];a[i]=a[j];a[j]=t;
        }
    } else if(scenario==2) {
        for(int i=0;i<n/2;i++) {Patient t=a[i];a[i]=a[n-1-i];a[n-1-i]=t;}
    }
    SortCriteria criterion=scenario==3?SORT_BY_AGE:SORT_BY_ID;
    out->preparation_ms=now_ms()-start;
    for(int r=0;r<reps;r++) {
        memcpy(work,a,(size_t)n*sizeof *work);
        SortStats s;
        start=now_ms();
        if(algorithm==0) quickSort(work,n,criterion,ASCENDING,&s);
        else if(!mergeSort(work,n,criterion,ASCENDING,&s)) goto fail;
        out->mean_ms+=now_ms()-start;
        out->comparisons+=s.comparisons;out->swaps+=s.swaps;out->moves+=s.moves;
        memset(seen,0,(size_t)n);
        for(int i=0;i<n;i++) {
            int id=work[i].id;
            if(id<1 || id>n || seen[id-1] || work[i].age!=18+(id-1)%70) goto fail;
            seen[id-1]=1;
            if(i && (criterion==SORT_BY_ID?work[i-1].id>id:work[i-1].age>work[i].age)) goto fail;
        }
    }
    out->mean_ms/=reps;out->comparisons/=reps;out->swaps/=reps;out->moves/=reps;
    free(a);free(work);free(seen);return 1;
fail:
    free(a);free(work);free(seen);return 0;
}
int benchmark_route(int reps, int scenario, BenchmarkResult* out) {
    if(!out || reps<1 || reps>10000 || scenario<0 || scenario>1) return 0;
    *out=(BenchmarkResult){0};
    Graph g; double start=now_ms();createHospitalGraph(&g);
    if(scenario && !removeEdge(&g,LIFT_FLOOR1,LIFT_FLOOR2)) return 0;
    out->size=g.vertexCount;out->scenario=scenario;out->repetitions=reps;
    out->preparation_ms=now_ms()-start;
    start=now_ms();
    for(int i=0;i<reps;i++) {
        RouteResult r=dijkstra(&g,ENTRANCE,NEUROLOGY);
        if(!r.found || r.totalDistance!=(scenario?93:77)) return 0;
        out->comparisons+=r.comparisons;
        /* swaps and moves not applicable; remain zero. */
    }
    out->mean_ms=(now_ms()-start)/reps;out->comparisons/=reps;return 1;
}
