#ifndef kitchen_h
#define kitchen_h

#include <iostream>
#include <string>
using namespace std;

struct KitchenOrder
{
    int id;
    bool cancelled;
    bool ready;
    bool inQueue;       // true while the order occupies a kitchen slot

    KitchenOrder() { id = 0; cancelled = false; ready = false; inQueue = false; }
};

// Circular array queue, max 10 waiting orders. add / remove are O(1), nothing shifts.
class Kitchen
{
    KitchenOrder* orders[10];
    int front;
    int rear;
    int count;
public:
    Kitchen();
    bool addOrder(KitchenOrder* order);
    KitchenOrder* prepareNext();        // skips cancelled orders; NULL if nothing to cook
    int size() const { return count; }
    bool isFull() const { return count == 10; }
    bool check(string& err);
};

#endif
