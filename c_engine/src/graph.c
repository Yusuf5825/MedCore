#include <stdio.h>
#include <string.h>
#include <time.h>

#include "graph.h"


static int isValidVertex(
    const Graph* graph,
    int vertex
)
{
    return graph != NULL &&
           vertex >= 0 &&
           vertex < graph->vertexCount;
}
int initGraph(Graph* graph, int vertexCount)
{
    if (graph == NULL ||
        vertexCount <= 0 ||
        vertexCount > MAX_VERTICES)
    {
        return 0;
    }

    graph->vertexCount = vertexCount;

    for (int i = 0; i < MAX_VERTICES; i++)
    {
        graph->names[i][0] = '\0';

        for (int j = 0; j < MAX_VERTICES; j++)
        {
            graph->matrix[i][j] = 0;
        }
    }

    return 1;
}
int setLocationName(
    Graph* graph,
    int vertex,
    const char* name
)
{
    if (!isValidVertex(graph, vertex) ||
        name == NULL)
    {
        return 0;
    }

    snprintf(
        graph->names[vertex],
        MAX_LOCATION_NAME,
        "%s",
        name
    );

    return 1;
}
int addEdge(
    Graph* graph,
    int source,
    int destination,
    int weight
)
{
    if (!isValidVertex(graph, source) ||
        !isValidVertex(graph, destination) ||
        source == destination ||
        weight <= 0 ||
        weight >= INF)
    {
        return 0;
    }

    graph->matrix[source][destination] = weight;

    graph->matrix[destination][source] = weight;

    return 1;
}
int removeEdge(
    Graph* graph,
    int source,
    int destination
)
{
    if (!isValidVertex(graph, source) ||
        !isValidVertex(graph, destination))
    {
        return 0;
    }

    if (graph->matrix[source][destination] == 0)
        return 0;

    graph->matrix[source][destination] = 0;

    graph->matrix[destination][source] = 0;

    return 1;
}
int isHospitalDepartment(int id) {
    return id >= CARDIOLOGY && id <= EMERGENCY;
}

void createHospitalGraph(Graph* graph) {
    if (!initGraph(graph, HOSPITAL_VERTEX_COUNT)) return;
    setLocationName(graph, ENTRANCE, "Giris");
    setLocationName(graph, RECEPTION, "Danisma");
    setLocationName(graph, CORRIDOR_A, "Koridor A");
    setLocationName(graph, CORRIDOR_B, "Koridor B");
    setLocationName(graph, CARDIOLOGY, "Kardiyoloji");
    setLocationName(graph, INTERNAL_MEDICINE, "Dahiliye");
    setLocationName(graph, ORTHOPEDICS, "Ortopedi");
    setLocationName(graph, NEUROLOGY, "Noroloji");
    setLocationName(graph, LABORATORY, "Laboratuvar");
    setLocationName(graph, RADIOLOGY, "Radyoloji");
    setLocationName(graph, GASTROENTEROLOGY, "Gastroenteroloji");
    setLocationName(graph, INFECTIOUS_DISEASES, "Enfeksiyon Hastaliklari");
    setLocationName(graph, DERMATOLOGY, "Dermatoloji");
    setLocationName(graph, ENDOCRINOLOGY, "Endokrinoloji");
    setLocationName(graph, ENT, "KBB");
    setLocationName(graph, UROLOGY, "Uroloji");
    setLocationName(graph, VASCULAR_SURGERY, "Kalp ve Damar Cerrahisi");
    setLocationName(graph, GENERAL_SURGERY, "Genel Cerrahi");
    setLocationName(graph, RHEUMATOLOGY, "Romatoloji");
    setLocationName(graph, ALLERGY, "Alerji ve Immunoloji");
    setLocationName(graph, PULMONOLOGY, "Gogus Hastaliklari");
    setLocationName(graph, EMERGENCY, "Acil Servis");
    setLocationName(graph, TRIAGE_DESK, "Triyaj Kayit");
    setLocationName(graph, RED_AREA, "Kirmizi Alan");
    setLocationName(graph, YELLOW_AREA, "Sari Alan");
    setLocationName(graph, GREEN_AREA, "Yesil Alan");
    setLocationName(graph, FLOOR1_HALL, "1. Kat Koridoru");
    setLocationName(graph, FLOOR2_HALL, "2. Kat Koridoru");
    setLocationName(graph, LIFT_GROUND, "Zemin Asansor");
    setLocationName(graph, LIFT_FLOOR1, "1. Kat Asansor");
    setLocationName(graph, LIFT_FLOOR2, "2. Kat Asansor");
    setLocationName(graph, STAIR_GROUND, "Zemin Merdiven");
    setLocationName(graph, STAIR_FLOOR1, "1. Kat Merdiven");
    setLocationName(graph, STAIR_FLOOR2, "2. Kat Merdiven");
    addEdge(graph, ENTRANCE, RECEPTION, 10);
    addEdge(graph, RECEPTION, CORRIDOR_A, 15);
    addEdge(graph, RECEPTION, CORRIDOR_B, 20);
    addEdge(graph, CORRIDOR_A, LABORATORY, 10);
    addEdge(graph, CORRIDOR_B, RADIOLOGY, 10);
    addEdge(graph, CORRIDOR_A, EMERGENCY, 10);
    addEdge(graph, CORRIDOR_B, EMERGENCY, 15);
    addEdge(graph, EMERGENCY, TRIAGE_DESK, 5);
    addEdge(graph, TRIAGE_DESK, RED_AREA, 5);
    addEdge(graph, TRIAGE_DESK, YELLOW_AREA, 10);
    addEdge(graph, TRIAGE_DESK, GREEN_AREA, 15);
    addEdge(graph, CORRIDOR_A, LIFT_GROUND, 8);
    addEdge(graph, CORRIDOR_B, STAIR_GROUND, 8);
    addEdge(graph, LIFT_GROUND, LIFT_FLOOR1, 12);
    addEdge(graph, LIFT_FLOOR1, LIFT_FLOOR2, 12);
    addEdge(graph, STAIR_GROUND, STAIR_FLOOR1, 18);
    addEdge(graph, STAIR_FLOOR1, STAIR_FLOOR2, 18);
    addEdge(graph, LIFT_FLOOR1, FLOOR1_HALL, 5);
    addEdge(graph, STAIR_FLOOR1, FLOOR1_HALL, 5);
    addEdge(graph, LIFT_FLOOR2, FLOOR2_HALL, 5);
    addEdge(graph, STAIR_FLOOR2, FLOOR2_HALL, 5);
    addEdge(graph, FLOOR1_HALL, CARDIOLOGY, 10);
    addEdge(graph, FLOOR1_HALL, INTERNAL_MEDICINE, 15);
    addEdge(graph, FLOOR1_HALL, GASTROENTEROLOGY, 20);
    addEdge(graph, FLOOR1_HALL, INFECTIOUS_DISEASES, 25);
    addEdge(graph, FLOOR1_HALL, DERMATOLOGY, 30);
    addEdge(graph, FLOOR1_HALL, VASCULAR_SURGERY, 35);
    addEdge(graph, FLOOR1_HALL, GENERAL_SURGERY, 40);
    addEdge(graph, FLOOR1_HALL, ALLERGY, 45);
    addEdge(graph, FLOOR1_HALL, PULMONOLOGY, 50);
    addEdge(graph, FLOOR2_HALL, ORTHOPEDICS, 10);
    addEdge(graph, FLOOR2_HALL, NEUROLOGY, 15);
    addEdge(graph, FLOOR2_HALL, ENDOCRINOLOGY, 20);
    addEdge(graph, FLOOR2_HALL, ENT, 25);
    addEdge(graph, FLOOR2_HALL, UROLOGY, 30);
    addEdge(graph, FLOOR2_HALL, RHEUMATOLOGY, 35);
}

RouteResult dijkstra(
    const Graph* graph,
    int source,
    int destination
)
{
    RouteResult result = {0};

    result.totalDistance = INF;

    if (!isValidVertex(graph, source) ||
        !isValidVertex(graph, destination))
    {
        return result;
    }

    clock_t start = clock();

    int distance[MAX_VERTICES];
    int known[MAX_VERTICES];
    int previous[MAX_VERTICES];

    int n = graph->vertexCount;


    // 1. Baslangic degerleri

    for (int i = 0; i < n; i++)
    {
        distance[i] = INF;

        known[i] = 0;

        previous[i] = -1;
    }

    distance[source] = 0;


    // 2. Dijkstra ana dongusu

    for (int i = 0; i < n; i++)
    {
        int min = INF;

        int u = -1;


        // Ziyaret edilmemis en yakin dugumu bul

        for (int j = 0; j < n; j++)
        {
            if (!known[j])
            {
                result.comparisons++;

                if (distance[j] < min)
                {
                    min = distance[j];

                    u = j;
                }
            }
        }


        // Ulasilabilir dugum kalmadi

        if (u == -1)
            break;


        known[u] = 1;

        result.visitedNodes++;


        // Hedefe ulastik

        if (u == destination)
            break;


        // Komşulari kontrol et

        for (int v = 0; v < n; v++)
        {
            int weight = graph->matrix[u][v];

            if (!known[v] && weight > 0)
            {
                // Integer overflow kontrolu

                if (distance[u] <= INF - weight)
                {
                    int newDistance =
                        distance[u] + weight;

                    if (newDistance < distance[v])
                    {
                        distance[v] = newDistance;

                        previous[v] = u;
                    }
                }
            }
        }
    }


    // 3. Hedefe ulasilabildi mi?

    if (distance[destination] != INF)
    {
        result.found = 1;

        result.totalDistance =
            distance[destination];


        // 4. Rotayi tersten olustur

        int current = destination;

        while (current != -1)
        {
            result.path[result.pathLength] =
                current;

            result.pathLength++;

            current = previous[current];
        }


        // 5. Rotayi dogru yone cevir

        for (int i = 0;
             i < result.pathLength / 2;
             i++)
        {
            int temp = result.path[i];

            int j = result.pathLength - 1 - i;

            result.path[i] = result.path[j];

            result.path[j] = temp;
        }
    }


    // 6. Calisma suresini hesapla

    clock_t end = clock();

    result.execution_time =
        (double)(end - start) / CLOCKS_PER_SEC;


    return result;
}
void printGraph(const Graph* graph)
{
    printf("\n--- KOM SULUK MATRISI ---\n\n");

    printf("     ");

    for (int i = 0; i < graph->vertexCount; i++)
        printf("%4d", i);

    printf("\n");

    for (int i = 0; i < graph->vertexCount; i++)
    {
        printf("%4d ", i);

        for (int j = 0; j < graph->vertexCount; j++)
        {
            printf("%4d", graph->matrix[i][j]);
        }

        printf("\n");
    }
}
void printRoute(
    const Graph* graph,
    const RouteResult* result
)
{
    if (!result->found)
    {
        printf("\nHedefe ulasilamadi!\n");

        return;
    }

    printf("\n--- EN KISA ROTA ---\n");

    for (int i = 0; i < result->pathLength; i++)
    {
        int vertex = result->path[i];

        printf("%s", graph->names[vertex]);

        if (i < result->pathLength - 1)
            printf(" -> ");
    }

    printf("\n");

    printf(
        "Toplam mesafe       : %d metre\n",
        result->totalDistance
    );

    printf(
        "Rotadaki dugum      : %d\n",
        result->pathLength
    );

    printf(
        "Ziyaret edilen dugum: %d\n",
        result->visitedNodes
    );

    printf(
        "Mesafe karsilastirma: %lld\n",
        result->comparisons
    );

    printf(
        "Calisma suresi      : %.9f saniye\n",
        result->execution_time
    );
}