#include "graph.h"
#include "util.h"

graph::graph()
{
    nodes = 0;
    areaNames = NULL;
    head = NULL;
    tail = NULL;
}

graph::~graph()
{
    for (int i = 0; i < nodes && head != NULL; i++)
    {
        AdjNode* t = head[i];
        while (t != NULL)
        {
            AdjNode* n = t->next;
            delete t;
            t = n;
        }
    }
    delete[] head;
    delete[] tail;
    delete[] areaNames;
}

bool graph::loadAreas(string filename)
{
    if (head != NULL)
    {
        cout << "Areas are already loaded.\n";
        return false;
    }
    ifstream f(filename);
    if (!f)
    {
        cout << "Areas file not found: " << filename << endl;
        return false;
    }

    // pass 1: find the largest area id
    string line, fld[2];
    long long maxId = -1;
    while (getline(f, line))
    {
        line = trimStr(line);
        if (line.empty()) continue;
        long long id;
        if (splitCSV(line, fld, 2) != 2 || !parseLong(fld[0], id) || id < 0 || id > 1000000)
        {
            cout << "Skipping bad area line: " << line << endl;
            continue;
        }
        if (id > maxId) maxId = id;
    }
    if (maxId < 0)
    {
        cout << "No valid areas found in " << filename << endl;
        return false;
    }

    nodes = (int)maxId + 1;
    areaNames = new string[nodes];
    head = new AdjNode * [nodes];
    tail = new AdjNode * [nodes];
    for (int i = 0; i < nodes; i++)
    {
        head[i] = tail[i] = NULL;
        areaNames[i] = "Area " + to_string(i);
    }

    // pass 2: read the names
    f.clear();
    f.seekg(0);
    while (getline(f, line))
    {
        line = trimStr(line);
        if (line.empty()) continue;
        long long id;
        if (splitCSV(line, fld, 2) != 2 || !parseLong(fld[0], id) || id < 0 || id > maxId)
            continue;
        if (!fld[1].empty()) areaNames[id] = fld[1];
    }
    return true;
}

bool graph::addEdge(int src, int dest)
{
    if (!isValidArea(src) || !isValidArea(dest))
    {
        cout << "Invalid area ID in road " << src << "," << dest << endl;
        return false;
    }
    if (src == dest)
    {
        cout << "Ignoring road from an area to itself.\n";
        return false;
    }
    AdjNode* a = new AdjNode(dest);
    if (head[src] == NULL) head[src] = a; else tail[src]->next = a;
    tail[src] = a;

    AdjNode* b = new AdjNode(src);
    if (head[dest] == NULL) head[dest] = b; else tail[dest]->next = b;
    tail[dest] = b;
    return true;
}

bool graph::loadRoads(string filename)
{
    if (head == NULL)
    {
        cout << "Load areas before roads.\n";
        return false;
    }
    ifstream f(filename);
    if (!f)
    {
        cout << "Roads file not found: " << filename << endl;
        return false;
    }
    string line, fld[2];
    while (getline(f, line))
    {
        line = trimStr(line);
        if (line.empty()) continue;
        long long a, b;
        if (splitCSV(line, fld, 2) != 2 || !parseLong(fld[0], a) || !parseLong(fld[1], b)
            || a < 0 || b < 0 || a >= nodes || b >= nodes)
        {
            cout << "Skipping bad road line: " << line << endl;
            continue;
        }
        addEdge((int)a, (int)b);
    }
    return true;
}

string graph::getAreaName(int id)
{
    if (!isValidArea(id)) return "Invalid Area";
    return areaNames[id];
}

void graph::displayGraph()
{
    for (int i = 0; i < nodes; i++)
    {
        cout << areaNames[i] << " -> ";
        for (AdjNode* t = head[i]; t != NULL; t = t->next)
        {
            cout << areaNames[t->dest];
            if (t->closed) cout << "(closed)";
            cout << ", ";
        }
        cout << "END\n";
    }
}

int graph::bfsCore(int start, int* dist, int* parent, int* queue, int maxDepth)
{
    for (int i = 0; i < nodes; i++)
    {
        dist[i] = -1;
        if (parent) parent[i] = -1;
    }
    int front = 0, rear = 0;
    dist[start] = 0;
    queue[rear++] = start;
    while (front < rear)
    {
        int cur = queue[front++];
        if (maxDepth >= 0 && dist[cur] >= maxDepth) continue;
        for (AdjNode* t = head[cur]; t != NULL; t = t->next)
        {
            if (t->closed || dist[t->dest] != -1) continue;
            dist[t->dest] = dist[cur] + 1;
            if (parent) parent[t->dest] = cur;
            queue[rear++] = t->dest;
        }
    }
    return rear;
}

string graph::pathToString(const int* path, int len)
{
    string s;
    for (int i = 0; i < len; i++)
    {
        s += getAreaName(path[i]);
        if (i < len - 1) s += " -> ";
    }
    return s;
}

int graph::shortestRouteData(int start, int end, int path[], int& pathLength)
{
    pathLength = 0;
    if (!isValidArea(start) || !isValidArea(end)) return -1;

    int* dist = new int[nodes];
    int* parent = new int[nodes];
    int* queue = new int[nodes];
    bfsCore(start, dist, parent, queue, -1);

    int result = dist[end];
    if (result != -1)
    {
        for (int cur = end; cur != -1; cur = parent[cur])
            path[pathLength++] = cur;
        for (int i = 0; i < pathLength / 2; i++)
        {
            int t = path[i];
            path[i] = path[pathLength - 1 - i];
            path[pathLength - 1 - i] = t;
        }
    }
    delete[] dist;
    delete[] parent;
    delete[] queue;
    return result;
}

int* graph::distancesFrom(int start)
{
    if (!isValidArea(start)) return NULL;
    int* dist = new int[nodes];
    int* queue = new int[nodes];
    bfsCore(start, dist, NULL, queue, -1);
    delete[] queue;
    return dist;
}

void graph::shortestRoute(int start, int end)
{
    if (!isValidArea(start) || !isValidArea(end))
    {
        cout << "Invalid area ID.\n";
        return;
    }
    int* path = new int[nodes];
    int len = 0;
    int d = shortestRouteData(start, end, path, len);
    if (d < 0)
        cout << "No route available between " << areaNames[start] << " and " << areaNames[end] << ".\n";
    else
        cout << "Shortest Route: " << pathToString(path, len) << " (" << d << " roads)\n";
    delete[] path;
}

void graph::deliveryZone(int start, int k)
{
    if (!isValidArea(start) || k < 0)
    {
        cout << "Invalid input.\n";
        return;
    }
    int* dist = new int[nodes];
    int* queue = new int[nodes];
    int reached = bfsCore(start, dist, NULL, queue, k);

    cout << "Delivery Zone from " << areaNames[start] << " (up to " << k << " roads):\n";
    if (reached == 1)
        cout << "  No nearby area found.\n";
    int level = 0;
    for (int i = 1; i < reached; i++)       // queue is already in level order
    {
        int a = queue[i];
        if (dist[a] != level)
        {
            if (level != 0) cout << endl;
            level = dist[a];
            cout << "  Level " << level << ": ";
        }
        else cout << ", ";
        cout << areaNames[a];
    }
    if (reached > 1) cout << endl;
    delete[] dist;
    delete[] queue;
}

AdjNode* graph::findEdge(int src, int dest, bool wantClosed)
{
    for (AdjNode* t = head[src]; t != NULL; t = t->next)
        if (t->dest == dest && t->closed == wantClosed) return t;
    return NULL;
}

void graph::closeRoad(int src, int dest)
{
    if (!isValidArea(src) || !isValidArea(dest) || src == dest)
    {
        cout << "Invalid area ID.\n";
        return;
    }
    AdjNode* a = findEdge(src, dest, false);
    AdjNode* b = findEdge(dest, src, false);
    if (a == NULL || b == NULL)
    {
        if (findEdge(src, dest, true) != NULL) cout << "Road is already closed.\n";
        else cout << "Road does not exist.\n";
        return;
    }
    a->closed = true;
    b->closed = true;
    cout << "Road closed: " << areaNames[src] << " - " << areaNames[dest] << endl;
    checkConnectivity();
}

void graph::reopenRoad(int src, int dest)
{
    if (!isValidArea(src) || !isValidArea(dest) || src == dest)
    {
        cout << "Invalid area ID.\n";
        return;
    }
    AdjNode* a = findEdge(src, dest, true);
    AdjNode* b = findEdge(dest, src, true);
    if (a == NULL || b == NULL)
    {
        if (findEdge(src, dest, false) != NULL) cout << "Road is already open.\n";
        else cout << "Road does not exist.\n";
        return;
    }
    a->closed = false;
    b->closed = false;
    cout << "Road re-opened: " << areaNames[src] << " - " << areaNames[dest] << endl;
    checkConnectivity();
}

// Finds the connected pieces of the city. The biggest piece is "the city";
// every area outside it is reported as cut off. O(V + E).
void graph::checkConnectivity()
{
    if (nodes == 0)
    {
        cout << "No areas loaded.\n";
        return;
    }
    int* comp = new int[nodes];
    int* queue = new int[nodes];
    for (int i = 0; i < nodes; i++) comp[i] = -1;

    int bestComp = -1, bestSize = 0, compCount = 0;
    for (int s = 0; s < nodes; s++)
    {
        if (comp[s] != -1) continue;
        int front = 0, rear = 0;
        comp[s] = compCount;
        queue[rear++] = s;
        while (front < rear)
        {
            int cur = queue[front++];
            for (AdjNode* t = head[cur]; t != NULL; t = t->next)
                if (!t->closed && comp[t->dest] == -1)
                {
                    comp[t->dest] = compCount;
                    queue[rear++] = t->dest;
                }
        }
        if (rear > bestSize) { bestSize = rear; bestComp = compCount; }
        compCount++;
    }

    if (compCount == 1)
        cout << "All areas can still be reached.\n";
    else
    {
        cout << "Warning: some areas are cut off from the main city:\n";
        for (int i = 0; i < nodes; i++)
            if (comp[i] != bestComp)
                cout << "  - " << areaNames[i] << endl;
    }
    delete[] comp;
    delete[] queue;
}

bool graph::check(string& err)
{
    int directed = 0;
    for (int i = 0; i < nodes; i++)
        for (AdjNode* t = head[i]; t != NULL; t = t->next)
        {
            if (t->dest < 0 || t->dest >= nodes)
            {
                err = "City map: road from area " + to_string(i) + " points to an invalid area";
                return false;
            }
            directed++;
        }
    if (directed % 2 != 0)
    {
        err = "City map: a two-way road exists in only one direction";
        return false;
    }
    return true;
}
