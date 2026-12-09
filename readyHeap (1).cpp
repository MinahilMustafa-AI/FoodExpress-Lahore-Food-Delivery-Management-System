#include "readyHeap.h"
#include "order.h"

ReadyHeap::ReadyHeap()
{
    capacity = 10;
    currentSize = 0;
    data = new Order * [capacity];
}

ReadyHeap::~ReadyHeap() { delete[] data; }

bool ReadyHeap::higherPriority(Order* a, Order* b)
{
    if (a->customerData->premium != b->customerData->premium)
        return a->customerData->premium;
    return a->id < b->id;
}

void ReadyHeap::swapOrders(int i, int j)
{
    Order* t = data[i];
    data[i] = data[j];
    data[j] = t;
    data[i]->heapIndex = i;
    data[j]->heapIndex = j;
}

void ReadyHeap::percolateUp(int index)
{
    while (index > 0)
    {
        int parent = (index - 1) / 2;
        if (!higherPriority(data[index], data[parent])) break;
        swapOrders(index, parent);
        index = parent;
    }
}

void ReadyHeap::percolateDown(int index)
{
    while (true)
    {
        int left = 2 * index + 1, right = 2 * index + 2, best = index;
        if (left < currentSize && higherPriority(data[left], data[best])) best = left;
        if (right < currentSize && higherPriority(data[right], data[best])) best = right;
        if (best == index) break;
        swapOrders(index, best);
        index = best;
    }
}

bool ReadyHeap::insert(Order* order)
{
    if (order == NULL) return false;
    if (currentSize == capacity)
    {
        int nc = capacity * 2;
        Order** nd = new Order * [nc];
        for (int i = 0; i < currentSize; i++) nd[i] = data[i];
        delete[] data;
        data = nd;
        capacity = nc;
    }
    data[currentSize] = order;
    order->heapIndex = currentSize;
    currentSize++;
    percolateUp(currentSize - 1);
    return true;
}

Order* ReadyHeap::peek() { return currentSize == 0 ? NULL : data[0]; }

Order* ReadyHeap::removeMax()
{
    if (currentSize == 0) return NULL;
    Order* result = data[0];
    currentSize--;
    if (currentSize > 0)
    {
        data[0] = data[currentSize];
        data[0]->heapIndex = 0;
        percolateDown(0);
    }
    result->heapIndex = -1;
    return result;
}

bool ReadyHeap::removeOrder(Order* order)
{
    if (order == NULL) return false;
    int index = order->heapIndex;
    if (index < 0 || index >= currentSize || data[index] != order) return false;

    currentSize--;
    if (index < currentSize)
    {
        data[index] = data[currentSize];
        data[index]->heapIndex = index;
        if (index > 0 && higherPriority(data[index], data[(index - 1) / 2])) percolateUp(index);
        else percolateDown(index);
    }
    order->heapIndex = -1;
    return true;
}

bool ReadyHeap::isEmpty() { return currentSize == 0; }

bool ReadyHeap::check(string& err)
{
    for (int i = 0; i < currentSize; i++)
    {
        if (data[i] == NULL || data[i]->heapIndex != i)
        {
            err = "Ready heap: an order does not know its own position";
            return false;
        }
        if (data[i]->status != READY)
        {
            err = "Ready heap: order " + to_string(data[i]->id) + " is inside the heap but is not READY";
            return false;
        }
        if (i > 0 && higherPriority(data[i], data[(i - 1) / 2]))
        {
            err = "Ready heap: heap order broken at order " + to_string(data[i]->id);
            return false;
        }
    }
    return true;
}
