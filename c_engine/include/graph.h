#ifndef GRAPH_H
#define GRAPH_H

#include <limits.h>

#define MAX_VERTICES 50
#define MAX_LOCATION_NAME 64
#define INF INT_MAX


// Hastane konumlari
typedef enum
{
    ENTRANCE,
    RECEPTION,
    CORRIDOR_A,
    CORRIDOR_B,
    CARDIOLOGY,
    INTERNAL_MEDICINE,
    ORTHOPEDICS,
    NEUROLOGY,
    LABORATORY,
    RADIOLOGY,

    GASTROENTEROLOGY,
    INFECTIOUS_DISEASES,
    DERMATOLOGY,
    ENDOCRINOLOGY,
    ENT,
    UROLOGY,
    VASCULAR_SURGERY,
    GENERAL_SURGERY,
    RHEUMATOLOGY,
    ALLERGY,
    PULMONOLOGY,
    EMERGENCY,

    TRIAGE_DESK,
    RED_AREA,
    YELLOW_AREA,
    GREEN_AREA,

    FLOOR1_HALL,
    FLOOR2_HALL,

    LIFT_GROUND,
    LIFT_FLOOR1,
    LIFT_FLOOR2,

    STAIR_GROUND,
    STAIR_FLOOR1,
    STAIR_FLOOR2,

    HOSPITAL_VERTEX_COUNT

} HospitalLocation;


// Graf yapisi
typedef struct
{
    int matrix[MAX_VERTICES][MAX_VERTICES];

    char names[MAX_VERTICES][MAX_LOCATION_NAME];

    int vertexCount;

} Graph;


// Dijkstra sonuc yapisi
typedef struct
{
    int path[MAX_VERTICES];

    int pathLength;

    int totalDistance;

    int found;

    int visitedNodes;

    long long comparisons;

    double execution_time;

} RouteResult;


// Graf yonetimi
int initGraph(Graph* graph, int vertexCount);

int setLocationName(
    Graph* graph,
    int vertex,
    const char* name
);

int addEdge(
    Graph* graph,
    int source,
    int destination,
    int weight
);

int removeEdge(
    Graph* graph,
    int source,
    int destination
);


// Hastane grafinin olusturulmasi
void createHospitalGraph(Graph* graph);


// Dijkstra algoritmasi
RouteResult dijkstra(
    const Graph* graph,
    int source,
    int destination
);


// Listeleme
void printGraph(const Graph* graph);

void printRoute(
    const Graph* graph,
    const RouteResult* result
);
int isHospitalDepartment(int id);

#endif