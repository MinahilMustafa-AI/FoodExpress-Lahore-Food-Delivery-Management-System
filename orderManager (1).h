#ifndef ordermanager_h
#define ordermanager_h

#include <iostream>
#include <string>
#include "order.h"
#include "readyHeap.h"
#include "rider.h"
#include "phoneHash.h"
#include "restaurant.h"
#include "graph.h"
#include "undostack.h"
#include "customer.h"
using namespace std;

class OrderManager
{
    Order** orders;                 // orders[id - 1]: every order is stored exactly once, lookup is O(1)
    int capacity;
    int nextOrderID;

    PhoneHashTable* phoneTable;
    RestaurantList* restaurants;
    graph* city;

    ReadyHeap readyOrders;
    RiderList riders;
    UndoStack undoStack;

    Order** deliveryHistory;        // pointers only
    int deliveredCount;
    int historyCapacity;

    bool expandOrders();
    bool expandHistory();

    OrderManager(const OrderManager&);
    OrderManager& operator=(const OrderManager&);
public:
    OrderManager(PhoneHashTable* phoneTable, RestaurantList* restaurants, graph* city);
    ~OrderManager();

    bool loadRiders(string filename);
    void displayRiders();

    Order* placeOrder(const string& phone, int restaurantID, int itemIDs[], int quantities[], int itemCount);
    bool cancelOrder(int orderID);
    void prepareNext(int restaurantID);
    bool dispatchNext();
    void completeDelivery(int orderID);

    Order* findOrder(int orderID);
    void displayOrder(int orderID);
    void displayAllOrders();

    void undoLastAction();
    void addMenuItemUndo(int restaurantID, int itemID, string name, double price);
    void removeMenuItemUndo(int restaurantID, int itemID);

    void sortHistory();
    string dailyReport(customerTree& customers);    // prints the report and returns its text

    int orderCount() const { return nextOrderID - 1; }
    bool check(customerTree& customers, string& err);
};

#endif
