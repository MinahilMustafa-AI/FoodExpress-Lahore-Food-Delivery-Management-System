#ifndef rider_h
#define rider_h

#include "graph.h"
#include <iostream>
#include <string>
using namespace std;

// Riders live in a circular linked list so "start after the last rider" and "wrap around" are natural.
struct RiderRing
{
    int id;
    string name;
    int currentArea;
    bool busy;
    RiderRing* next;

    RiderRing() { id = 0; currentArea = 0; busy = false; next = NULL; }
};

class RiderList
{
    RiderRing* tail;            // tail->next is the first rider
    RiderRing* lastAssigned;

    RiderList(const RiderList&);
    RiderList& operator=(const RiderList&);
public:
    RiderList();
    ~RiderList();

    bool loadRiders(string filename, graph& city);
    RiderRing* findBestRider(int restaurantArea, graph& city);
    void markBusy(RiderRing* rider);
    void markFree(RiderRing* rider, int newArea);
    void displayRiders(graph& city);
    int countBusy();
};

#endif
