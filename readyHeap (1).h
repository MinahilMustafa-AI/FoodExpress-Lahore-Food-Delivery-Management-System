#ifndef readyheap_h
#define readyheap_h

#include <iostream>
#include <string>
using namespace std;

struct Order;

// Binary heap: premium customers first, then smaller order ID.
// Every order remembers its own heap position, so cancel is O(log n) with no searching.
class ReadyHeap
{
    Order** data;
    int capacity;
    int currentSize;

    bool higherPriority(Order* a, Order* b);
    void swapOrders(int i, int j);
    void percolateUp(int index);
    void percolateDown(int index);

    ReadyHeap(const ReadyHeap&);
    ReadyHeap& operator=(const ReadyHeap&);
public:
    ReadyHeap();
    ~ReadyHeap();

    bool insert(Order* order);              // O(log n)
    Order* peek();                          // O(1)
    Order* removeMax();                     // O(log n)
    bool removeOrder(Order* order);         // O(log n)

    bool isEmpty();
    int size() const { return currentSize; }
    bool check(string& err);
};

#endif
