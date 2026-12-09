#include "order.h"

const char* statusName(OrderStatus s)
{
    switch (s)
    {
    case PLACED: return "PLACED";
    case READY: return "READY";
    case DISPATCHED: return "DISPATCHED";
    case DELIVERED: return "DELIVERED";
    default: return "CANCELLED";
    }
}

Order::Order()
{
    customerData = NULL;
    restaurant = NULL;
    items = NULL;
    rider = NULL;
    bill = 0;
    status = PLACED;
    heapIndex = -1;
}

Order::~Order()
{
    OrderItem* t = items;
    while (t != NULL)
    {
        OrderItem* n = t->next;
        delete t;
        t = n;
    }
}

bool Order::addItem(int itemID, const string& name, double price, int quantity)
{
    if (quantity <= 0) return false;
    for (OrderItem* t = items; t != NULL; t = t->next)
        if (t->itemID == itemID)
        {
            t->quantity += quantity;
            return true;
        }
    OrderItem* n = new OrderItem();
    n->itemID = itemID;
    n->name = name;
    n->price = price;
    n->quantity = quantity;
    n->next = items;
    items = n;
    return true;
}

double Order::calculateItemTotal()
{
    double total = 0;
    for (OrderItem* t = items; t != NULL; t = t->next)
        total += t->price * t->quantity;
    return total;
}
