#include "kitchen.h"

Kitchen::Kitchen()
{
    front = 0;
    rear = -1;
    count = 0;
    for (int i = 0; i < 10; i++) orders[i] = NULL;
}

bool Kitchen::addOrder(KitchenOrder* order)
{
    if (order == NULL) return false;
    if (count == 10)
    {
        cout << "Kitchen is full (10 orders waiting). Order rejected.\n";
        return false;
    }
    rear = (rear + 1) % 10;
    orders[rear] = order;
    order->inQueue = true;
    count++;
    return true;
}

KitchenOrder* Kitchen::prepareNext()
{
    while (count > 0)
    {
        KitchenOrder* cur = orders[front];
        orders[front] = NULL;
        front = (front + 1) % 10;
        count--;
        cur->inQueue = false;

        if (cur->cancelled)
        {
            cout << "[PREP] Skipping cancelled order " << cur->id << endl;
            continue;
        }
        cur->ready = true;
        cout << "[PREP] Order " << cur->id << " is cooked and READY\n";
        return cur;
    }
    cout << "[PREP] No waiting orders in this kitchen.\n";
    return NULL;
}

bool Kitchen::check(string& err)
{
    if (count < 0 || count > 10)
    {
        err = "Kitchen: waiting count out of range";
        return false;
    }
    int idx = front;
    for (int i = 0; i < count; i++)
    {
        if (orders[idx] == NULL) { err = "Kitchen: empty slot inside the queue"; return false; }
        if (!orders[idx]->inQueue) { err = "Kitchen: order " + to_string(orders[idx]->id) + " is queued but not marked inQueue"; return false; }
        idx = (idx + 1) % 10;
    }
    return true;
}
