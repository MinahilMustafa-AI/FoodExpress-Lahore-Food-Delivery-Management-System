#ifndef graph_h
#define graph_h
#include <iostream>
#include <string>
#include <fstream>
using namespace std;

struct AdjNode {
    int dest;
    bool closed;          // closed roads stay in the list so re-opening restores the file order
    AdjNode* next;
    AdjNode(int d) { dest = d; closed = false; next = NULL; }
};

class graph {
    int nodes;
    string* areaNames;
    AdjNode** head;
    AdjNode** tail;

    graph(const graph&);
    graph& operator=(const graph&);

    // BFS core: O(V + E). maxDepth < 0 means unlimited. Returns number of nodes reached.
    int bfsCore(int start, int* dist, int* parent, int* queue, int maxDepth);
    AdjNode* findEdge(int src, int dest, bool wantClosed);

public:
    graph();
    ~graph();

    bool loadAreas(string filename);
    bool loadRoads(string filename);

    int nodeCount() const { return nodes; }
    bool isValidArea(int id) const { return id >= 0 && id < nodes; }
    string getAreaName(int id);

    bool addEdge(int src, int dest);
    void displayGraph();

    void shortestRoute(int start, int end);
    void deliveryZone(int start, int k);
    void closeRoad(int src, int dest);
    void reopenRoad(int src, int dest);
    void checkConnectivity();

    // used by dispatch / billing. path[] must have room for nodeCount() ints.
    int shortestRouteData(int start, int end, int path[], int& pathLength);
    int* distancesFrom(int start);          // new[]; caller delete[]s. -1 = unreachable
    string pathToString(const int* path, int len);

    bool check(string& err);                // for fxCheck
};

#endif
