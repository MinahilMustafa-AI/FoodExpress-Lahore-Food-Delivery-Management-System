#include "rider.h"
#include "util.h"
#include <fstream>

RiderList::RiderList() { tail = NULL; lastAssigned = NULL; }

RiderList::~RiderList()
{
    if (tail == NULL) return;
    RiderRing* h = tail->next;
    tail->next = NULL;
    while (h != NULL)
    {
        RiderRing* t = h;
        h = h->next;
        delete t;
    }
}

bool RiderList::loadRiders(string filename, graph& city)
{
    ifstream f(filename);
    if (!f)
    {
        cout << "Riders file not found: " << filename << endl;
        return false;
    }
    string line, fld[3];
    while (getline(f, line))
    {
        line = trimStr(line);
        if (line.empty()) continue;
        long long id, area;
        if (splitCSV(line, fld, 3) != 3 || !parseLong(fld[0], id) || !parseLong(fld[2], area) || fld[1].empty()
            || id < 0 || id > 2000000000LL || area < 0 || area > 2000000000LL || !city.isValidArea((int)area))
        {
            cout << "Skipping bad rider line: " << line << endl;
            continue;
        }
        RiderRing* n = new RiderRing();
        n->id = (int)id;
        n->name = fld[1];
        n->currentArea = (int)area;
        if (tail == NULL)
        {
            tail = n;
            n->next = n;
        }
        else
        {
            n->next = tail->next;
            tail->next = n;
            tail = n;
        }
    }
    return true;
}

// One BFS from the restaurant gives every rider's distance at once: O(V + E + R).
RiderRing* RiderList::findBestRider(int restaurantArea, graph& city)
{
    if (tail == NULL) return NULL;
    int* dist = city.distancesFrom(restaurantArea);
    if (dist == NULL) return NULL;

    RiderRing* start = (lastAssigned == NULL) ? tail->next : lastAssigned->next;
    RiderRing* t = start;
    RiderRing* best = NULL;
    int bestDistance = 2147483647;
    do
    {
        if (!t->busy && city.isValidArea(t->currentArea))
        {
            int d = dist[t->currentArea];
            if (d >= 0 && d < bestDistance)      // strict <: on a tie the first rider checked wins
            {
                bestDistance = d;
                best = t;
            }
        }
        t = t->next;
    } while (t != start);

    delete[] dist;
    return best;
}

void RiderList::markBusy(RiderRing* rider)
{
    if (rider == NULL) return;
    rider->busy = true;
    lastAssigned = rider;
}

void RiderList::markFree(RiderRing* rider, int newArea)
{
    if (rider == NULL) return;
    rider->busy = false;
    rider->currentArea = newArea;
}

void RiderList::displayRiders(graph& city)
{
    cout << "----- Riders -----\n";
    if (tail == NULL) { cout << "(none)\n"; return; }
    RiderRing* t = tail->next;
    do
    {
        cout << t->id << ". " << t->name << " - " << city.getAreaName(t->currentArea)
            << (t->busy ? " (busy)" : " (free)") << endl;
        t = t->next;
    } while (t != tail->next);
}

int RiderList::countBusy()
{
    if (tail == NULL) return 0;
    int n = 0;
    RiderRing* t = tail->next;
    do
    {
        if (t->busy) n++;
        t = t->next;
    } while (t != tail->next);
    return n;
}
