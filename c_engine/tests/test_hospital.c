#include <assert.h>
#include <stdio.h>
#include "hospital_api.h"
int main(void) {
    assert(hospital_init());
    for(int i=101;i<=105;i++) assert(hospital_add_patient(i,"Test","Hasta",30,"Erkek"));
    assert(!hospital_enqueue(101,NEUROLOGY));
    int levels[]={1,2,3,1,3};
    for(int i=0;i<5;i++) { assert(hospital_set_triage(101+i,levels[i])); assert(hospital_enqueue(101+i,NEUROLOGY)); }
    assert(!hospital_enqueue(101,CARDIOLOGY)); assert(!hospital_delete_patient(101));
    assert(!hospital_set_triage(101,TRIAGE_RED)); assert(!hospital_undo());
    assert(hospital_triage_count(NEUROLOGY,TRIAGE_RED)==2);
    int ids[5], expected[]={103,105,102,101,104}, id;
    assert(hospital_list_queue(NEUROLOGY,ids,5)==5);
    for(int i=0;i<5;i++) { assert(ids[i]==expected[i]); assert(hospital_dequeue(NEUROLOGY,&id)&&id==expected[i]); }
    assert(hospital_set_triage(101,TRIAGE_RED)); assert(hospital_undo()); assert(hospital_get_triage(101)==TRIAGE_GREEN); assert(hospital_redo());
    Patient patients[5]; SortStats sort; SearchStats search; Patient patient;
    assert(hospital_sort_patients(patients,5,ALGORITHM_MERGE,SORT_BY_TRIAGE,DESCENDING,&sort)==5);
    for(int i=0;i<4;i++) assert(patients[i].triage_level>=patients[i+1].triage_level);
    assert(hospital_search_patient(101,SEARCH_BINARY,&patient,&search)==1);
    RouteResult r; assert(hospital_get_route(ENTRANCE,NEUROLOGY,&r)); assert(r.totalDistance==77);
    assert(hospital_close_corridor(LIFT_FLOOR1,LIFT_FLOOR2)); assert(hospital_get_route(ENTRANCE,NEUROLOGY,&r)); assert(r.totalDistance>77);
    assert(hospital_open_corridor(LIFT_FLOOR1,LIFT_FLOOR2));
    HospitalStats stats; assert(hospital_get_stats(&stats)); assert(stats.department_count==18 && stats.waiting_patients==0);
    hospital_cleanup(); puts("HOSPITAL API TESTLERI BASARILI"); return 0;
}
