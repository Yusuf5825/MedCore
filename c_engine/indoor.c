/* Non-negative weighted indoor graph. Caller supplies all work buffers.
   trace stores settled vertices in order. parent[] reconstructs the path. */
#ifdef _WIN32
#define PUBLIC __declspec(dllexport)
#else
#define PUBLIC
#endif
#define INF 1000000000
PUBLIC int indoor_route(int n, const int *matrix, int source, int target,
                         int *dist, int *parent, int *trace, int *seen) {
    if (n < 1 || n>512 || source<0 || source>=n || target<0 || target>=n)
        return -1;
    for (int i=0; i<n; ++i) {
        dist[i]=INF;
        parent[i]=-1;
        seen[i]=0;
    }
    dist[source]=0;
    for(int step=0; step<n; step++) {
        int u=-1, best=INF;
        for(int i=0;i<n;i++) {
            if (!seen[i] && dist[i]<best) {
                u=i;
                best=dist[i];
            }
        }
        if (u<0) break;
        seen[u]=1;
        trace[step]=u;
        if (u==target) return step+1;
        for(int v=0;v<n;v++) {
            int w=matrix[u*n+v];
            if(!seen[v] && w>0 && w<dist[v]-best) {
                parent[v]=u;
                dist[v]=best+w;
            }
        }
    }
    return 0;
}
