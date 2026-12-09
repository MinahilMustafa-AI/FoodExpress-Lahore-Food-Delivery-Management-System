#ifndef order_h
#define order_h

#include <iostream>
#include <string>
#include "customer.h"
#include "restaurant.h"
#include "kitchen.h"
using namespace std;

struct RiderRing;

enum OrderStatus
{
    PLACED,
    READY,
    DISPATCHED,
    DELIVERED,
    CANCELLED
};

const char* statusName(OrderStatus s);

// Item name and price are frozen at order time, so later menu changes never break an old order.
struct OrderItem
{
    int itemID;
    string name;
    double price;
    int quantity;
    OrderItem* next;

    OrderItem() { itemID = 0; price = 0; quantity = 0; next = NULL; }
};

struct Order : public KitchenOrder
{
    customer* customerData;     // the one real customer record (never a copy)
    Restaurant* restaurant;
    OrderItem* items;
    RiderRing* rider;           // set at dispatch

    double bill;
    OrderStatus status;
    int heapIndex;              // position inside the ready heap (-1 = not in it)

    Order();
    ~Order();

    bool addItem(int itemID, const string& name, double price, int quantity);
    double calculateItemTotal();
};

#endif
