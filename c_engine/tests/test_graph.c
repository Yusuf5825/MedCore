#include <assert.h>
#include <stdio.h>
#include "graph.h"
int main(void) {
    Graph g; createHospitalGraph(&g); assert(g.vertexCount==HOSPITAL_VERTEX_COUNT);
    for(int i=0;i<g.vertexCount;i++) assert(dijkstra(&g,ENTRANCE,i).found);
    RouteResult r=dijkstra(&g,ENTRANCE,NEUROLOGY); assert(r.totalDistance==77);
    assert(removeEdge(&g,LIFT_FLOOR1,LIFT_FLOOR2)); r=dijkstra(&g,ENTRANCE,NEUROLOGY); assert(r.found && r.totalDistance>77);
    assert(removeEdge(&g,ENTRANCE,RECEPTION)); assert(!dijkstra(&g,ENTRANCE,NEUROLOGY).found);
    assert(dijkstra(&g,ENTRANCE,ENTRANCE).totalDistance==0);
    puts("GRAPH TESTLERI BASARILI"); return 0;
}