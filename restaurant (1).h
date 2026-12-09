#ifndef restaurant_h
#define restaurant_h

#include <iostream>
#include <string>
#include "kitchen.h"
using namespace std;

// Menu = doubly linked list kept sorted by price (cheapest at head)
struct MenuItem
{
    int id;
    string name;
    double price;
    MenuItem* next;
    MenuItem* prev;

    MenuItem() { id = 0; price = 0; next = NULL; prev = NULL; }
};

struct Restaurant
{
    int id;
    string name;
    int areaID;

    MenuItem* menuHead;
    MenuItem* menuTail;
    Kitchen kitchen;            // every restaurant has its own first-come-first-served kitchen

    Restaurant* next;

    Restaurant() { id = 0; areaID = 0; menuHead = NULL; menuTail = NULL; next = NULL; }
};

// Walks a menu forward and backward. No copying, no sorting.
class MenuWalker
{
    MenuItem* current;
public:
    MenuWalker(MenuItem* start);
    MenuItem* getItem();
    bool atEnd();
    void moveForward();
    void moveBackward();
};

class RestaurantList
{
    Restaurant* head;
    RestaurantList(const RestaurantList&);
    RestaurantList& operator=(const RestaurantList&);
public:
    RestaurantList();
    ~RestaurantList();

    bool loadRestaurants(string filename);
    Restaurant* findRestaurant(int id);
    void displayRestaurants();

    bool addMenuItem(int restaurantID, int itemID, string itemName, double price);
    bool removeMenuItem(int restaurantID, int itemID);
    MenuItem* findMenuItem(int restaurantID, int itemID);
    void displayMenuForward(int restaurantID);
    void displayMenuBackward(int restaurantID);

    // used by Undo
    MenuItem* detachMenuItem(int restaurantID, int itemID);     // unlink, do not delete
    bool restoreMenuItem(int restaurantID, MenuItem* item);     // sorted re-insert

    int totalQueued();                      // orders waiting in all kitchens
    bool check(string& err);
};

#endif
