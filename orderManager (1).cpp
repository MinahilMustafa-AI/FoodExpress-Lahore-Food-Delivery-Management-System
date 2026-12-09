#include "orderManager.h"
#include "util.h"

OrderManager::OrderManager(PhoneHashTable* p, RestaurantList* r, graph* g)
{
    phoneTable = p;
    restaurants = r;
    city = g;

    capacity = 16;
    nextOrderID = 1;
    orders = new Order * [capacity];
    for (int i = 0; i < capacity; i++) orders[i] = NULL;

    historyCapacity = 16;
    deliveredCount = 0;
    deliveryHistory = new Order * [historyCapacity];
    for (int i = 0; i < historyCapacity; i++) deliveryHistory[i] = NULL;
}

OrderManager::~OrderManager()
{
    for (int i = 0; i < nextOrderID - 1; i++) delete orders[i];
    delete[] deliveryHistory;
    delete[] orders;
}

bool OrderManager::expandOrders()
{
    int nc = capacity * 2;
    Order** n = new Order * [nc];
    for (int i = 0; i < capacity; i++) n[i] = orders[i];
    for (int i = capacity; i < nc; i++) n[i] = NULL;
    delete[] orders;
    orders = n;
    capacity = nc;
    return true;
}

bool OrderManager::expandHistory()
{
    int nc = historyCapacity * 2;
    Order** n = new Order * [nc];
    for (int i = 0; i < deliveredCount; i++) n[i] = deliveryHistory[i];
    for (int i = deliveredCount; i < nc; i++) n[i] = NULL;
    delete[] deliveryHistory;
    deliveryHistory = n;
    historyCapacity = nc;
    return true;
}

bool OrderManager::loadRiders(string filename) { return riders.loadRiders(filename, *city); }
void OrderManager::displayRiders() { riders.displayRiders(*city); }

Order* OrderManager::findOrder(int orderID)
{
    if (orderID <= 0 || orderID >= nextOrderID) return NULL;
    return orders[orderID - 1];
}

Order* OrderManager::placeOrder(const string& phone, int restaurantID, int itemIDs[], int quantities[], int itemCount)
{
    customer* c = phoneTable->find(phone);
    if (c == NULL)
    {
        cout << "No customer with this phone number.\n";
        return NULL;
    }
    Restaurant* r = restaurants->findRestaurant(restaurantID);
    if (r == NULL)
    {
        cout << "Restaurant not found.\n";
        return NULL;
    }
    if (itemCount <= 0)
    {
        cout << "No items selected.\n";
        return NULL;
    }
    if (r->kitchen.isFull())
    {
        cout << "Kitchen of " << r->name << " is full (10 orders waiting). Order rejected.\n";
        return NULL;
    }

    Order* o = new Order();
    for (int i = 0; i < itemCount; i++)
    {
        MenuItem* m = restaurants->findMenuItem(restaurantID, itemIDs[i]);
        if (m == NULL || quantities[i] <= 0 || quantities[i] > 100000)
        {
            cout << "Invalid menu item " << itemIDs[i] << " or quantity. Order cancelled.\n";
            delete o;
            return NULL;
        }
        o->addItem(m->id, m->name, m->price, quantities[i]);
    }

    int* path = new int[city->nodeCount() + 1];
    int len = 0;
    int dist = city->shortestRouteData(r->areaID, c->homeArea, path, len);
    if (dist < 0)
    {
        cout << "No delivery route from " << r->name << " to the customer's area.\n";
        delete[] path;
        delete o;
        return NULL;
    }

    o->customerData = c;
    o->restaurant = r;
    o->bill = o->calculateItemTotal() + dist * 50.0;
    o->status = PLACED;
    o->id = nextOrderID;

    if (!r->kitchen.addOrder(o))
    {
        delete[] path;
        delete o;
        return NULL;
    }

    if (nextOrderID > capacity) expandOrders();
    orders[nextOrderID - 1] = o;
    nextOrderID++;
    c->activeOrders++;
    c->orderRefs++;

    UndoAction* a = new UndoAction();
    a->type = UNDO_PLACE_ORDER;
    a->order = o;
    undoStack.push(a);

    cout << "\nOrder placed successfully!\n";
    displayOrder(o->id);
    cout << "Route (restaurant to customer): " << city->pathToString(path, len) << endl;
    cout << "Roads: " << dist << "  |  Delivery fee: Rs. " << dist * 50 << endl;
    delete[] path;
    return o;
}

bool OrderManager::cancelOrder(int orderID)
{
    Order* o = findOrder(orderID);
    if (o == NULL)
    {
        cout << "Order not found.\n";
        return false;
    }
    OrderStatus before = o->status;
    if (before == PLACED)
    {
        o->cancelled = true;            // stays in the kitchen queue; Prepare Next will skip it
    }
    else if (before == READY)
    {
        if (!readyOrders.removeOrder(o))    // O(log n) via the stored heap position
        {
            cout << "Internal error: READY order not found in the ready heap.\n";
            return false;
        }
        o->cancelled = true;
    }
    else if (before == DISPATCHED)
    {
        cout << "A DISPATCHED order cannot be cancelled.\n";
        return false;
    }
    else
    {
        cout << "Order " << orderID << " is already " << statusName(before) << " and cannot be cancelled.\n";
        return false;
    }
    o->status = CANCELLED;
    o->customerData->activeOrders--;

    UndoAction* a = new UndoAction();
    a->type = UNDO_CANCEL_ORDER;
    a->order = o;
    a->previousStatus = (int)before;
    undoStack.push(a);

    cout << statusName(before) << " order " << orderID << " cancelled.\n";
    return true;
}

void OrderManager::prepareNext(int restaurantID)
{
    Restaurant* r = restaurants->findRestaurant(restaurantID);
    if (r == NULL)
    {
        cout << "Restaurant not found.\n";
        return;
    }
    KitchenOrder* k = r->kitchen.prepareNext();
    if (k == NULL) return;
    Order* o = static_cast<Order*>(k);
    o->status = READY;
    readyOrders.insert(o);
}

bool OrderManager::dispatchNext()
{
    Order* next = readyOrders.peek();
    if (next == NULL)
    {
        cout << "No READY orders available.\n";
        return false;
    }
    RiderRing* rider = riders.findBestRider(next->restaurant->areaID, *city);
    if (rider == NULL)
    {
        cout << "No free rider can reach the restaurant right now.\n";
        return false;
    }

    int n = city->nodeCount() + 1;
    int* p1 = new int[n];
    int* p2 = new int[n];
    int l1 = 0, l2 = 0;
    int d1 = city->shortestRouteData(rider->currentArea, next->restaurant->areaID, p1, l1);
    int d2 = city->shortestRouteData(next->restaurant->areaID, next->customerData->homeArea, p2, l2);
    if (d1 < 0 || d2 < 0)
    {
        cout << "Route unavailable (roads may be closed). Order stays READY.\n";
        delete[] p1;
        delete[] p2;
        return false;
    }

    Order* o = readyOrders.removeMax();     // same order that peek() returned
    riders.markBusy(rider);
    o->status = DISPATCHED;
    o->rider = rider;

    cout << "\n===== ORDER DISPATCHED =====\n";
    cout << "Order " << o->id << " for " << o->customerData->name
        << (o->customerData->premium ? " (premium)" : "") << endl;
    cout << "Rider: " << rider->name << " (ID " << rider->id << ")\n";
    cout << "Rider to restaurant: " << city->pathToString(p1, l1) << " (" << d1 << " roads)\n";
    cout << "Restaurant to customer: " << city->pathToString(p2, l2) << " (" << d2 << " roads)\n";
    cout << "Bill: Rs. " << fmtMoney(o->bill) << endl;
    delete[] p1;
    delete[] p2;
    return true;
}

void OrderManager::completeDelivery(int orderID)
{
    Order* o = findOrder(orderID);
    if (o == NULL)
    {
        cout << "Order not found.\n";
        return;
    }
    if (o->status != DISPATCHED)
    {
        cout << "Order " << orderID << " is " << statusName(o->status) << ", not DISPATCHED.\n";
        return;
    }
    o->status = DELIVERED;
    riders.markFree(o->rider, o->customerData->homeArea);   // rider is free in the customer's area
    o->customerData->totalSpent += o->bill;
    o->customerData->totalOrders++;
    o->customerData->activeOrders--;

    if (deliveredCount >= historyCapacity) expandHistory();
    deliveryHistory[deliveredCount++] = o;
    cout << "Delivery complete. " << o->rider->name << " is now free in "
        << city->getAreaName(o->customerData->homeArea) << ".\n";
}

void OrderManager::displayOrder(int orderID)
{
    Order* o = findOrder(orderID);
    if (o == NULL)
    {
        cout << "Order not found.\n";
        return;
    }
    cout << "----- Order " << o->id << " -----\n";
    cout << "Customer:   " << o->customerData->name << endl;
    cout << "Restaurant: " << o->restaurant->name << endl;
    for (OrderItem* t = o->items; t != NULL; t = t->next)
        cout << "  " << t->name << " x " << t->quantity << " = Rs. " << fmtMoney(t->price * t->quantity) << endl;
    cout << "Bill:       Rs. " << fmtMoney(o->bill) << endl;
    cout << "Status:     " << statusName(o->status) << endl;
}

void OrderManager::displayAllOrders()
{
    if (nextOrderID == 1) cout << "No orders yet.\n";
    for (int i = 0; i < nextOrderID - 1; i++) displayOrder(orders[i]->id);
}

// ---------------- Undo ----------------

void OrderManager::undoLastAction()
{
    UndoAction* a = undoStack.pop();
    if (a == NULL)
    {
        cout << "Nothing to undo.\n";
        return;
    }
    Order* o = a->order;
    switch (a->type)
    {
    case UNDO_PLACE_ORDER:
        if (o->status == PLACED)
        {
            o->cancelled = true;
            o->status = CANCELLED;
            o->customerData->activeOrders--;
            cout << "Undo Place Order: order " << o->id << " cancelled (it was PLACED).\n";
        }
        else if (o->status == READY)
        {
            readyOrders.removeOrder(o);
            o->cancelled = true;
            o->status = CANCELLED;
            o->customerData->activeOrders--;
            cout << "Undo Place Order: order " << o->id << " cancelled (it was READY).\n";
        }
        else
            cout << "Cannot undo Place Order " << o->id << ": the order is already " << statusName(o->status) << ". Action dropped.\n";
        break;

    case UNDO_CANCEL_ORDER:
        if (o->status != CANCELLED)
        {
            cout << "Cannot undo Cancel Order " << o->id << ": the order is now " << statusName(o->status) << ". Action dropped.\n";
        }
        else if (o->customerData->removed)
        {
            cout << "Cannot undo Cancel Order " << o->id << ": the customer was removed. Action dropped.\n";
        }
        else if ((OrderStatus)a->previousStatus == PLACED)
        {
            if (!o->inQueue && o->restaurant->kitchen.isFull())
            {
                cout << "Cannot undo Cancel Order " << o->id << ": the kitchen is full now. Action dropped.\n";
                break;
            }
            if (!o->inQueue)
                o->restaurant->kitchen.addOrder(o);     // kitchen already skipped it, queue it again
            o->cancelled = false;                       // else it still sits in its old queue place
            o->status = PLACED;
            o->customerData->activeOrders++;
            cout << "Undo Cancel Order: order " << o->id << " is PLACED again.\n";
        }
        else
        {
            o->cancelled = false;
            o->status = READY;
            readyOrders.insert(o);
            o->customerData->activeOrders++;
            cout << "Undo Cancel Order: order " << o->id << " is READY again.\n";
        }
        break;

    case UNDO_ADD_MENU_ITEM:
    {
        MenuItem* m = restaurants->detachMenuItem(a->restaurantID, a->itemID);
        if (m == NULL)
            cout << "Cannot undo Add Menu Item: item " << a->itemID << " is no longer on the menu. Action dropped.\n";
        else
        {
            delete m;
            cout << "Undo Add Menu Item: item " << a->itemID << " removed from the menu.\n";
        }
        break;
    }

    case UNDO_REMOVE_MENU_ITEM:
        if (restaurants->restoreMenuItem(a->restaurantID, a->item))
        {
            cout << "Undo Remove Menu Item: " << a->item->name << " is back on the menu.\n";
            a->item = NULL;                 // the menu owns it again
        }
        else
        {
            cout << "Cannot undo Remove Menu Item: the menu already has an item with ID " << a->itemID << ". Action dropped.\n";
            delete a->item;
            a->item = NULL;
        }
        break;
    }
    delete a;
}

void OrderManager::addMenuItemUndo(int restaurantID, int itemID, string name, double price)
{
    if (!restaurants->addMenuItem(restaurantID, itemID, name, price))
        return;                             // addMenuItem already printed why
    UndoAction* a = new UndoAction();
    a->type = UNDO_ADD_MENU_ITEM;
    a->restaurantID = restaurantID;
    a->itemID = itemID;
    undoStack.push(a);
    cout << "Item added to the menu.\n";
}

void OrderManager::removeMenuItemUndo(int restaurantID, int itemID)
{
    MenuItem* m = restaurants->detachMenuItem(restaurantID, itemID);
    if (m == NULL)
    {
        cout << "Item not found.\n";
        return;
    }
    UndoAction* a = new UndoAction();
    a->type = UNDO_REMOVE_MENU_ITEM;
    a->restaurantID = restaurantID;
    a->itemID = itemID;
    a->item = m;
    undoStack.push(a);
    cout << "Item removed from the menu.\n";
}

// ---------------- History, sorting, report ----------------

// "a goes before b": higher bill first, then smaller order ID
static bool goesBefore(Order* a, Order* b)
{
    if (a->bill != b->bill) return a->bill > b->bill;
    return a->id < b->id;
}

static void siftDown(Order** a, int start, int n)
{
    int root = start;
    while (true)
    {
        int left = 2 * root + 1, right = left + 1, big = root;
        if (left < n && goesBefore(a[big], a[left])) big = left;
        if (right < n && goesBefore(a[big], a[right])) big = right;
        if (big == root) return;
        Order* t = a[root]; a[root] = a[big]; a[big] = t;
        root = big;
    }
}

// Heap sort: O(n log n) in the worst case, in place, no extra memory.
void OrderManager::sortHistory()
{
    int n = deliveredCount;
    for (int i = n / 2 - 1; i >= 0; i--) siftDown(deliveryHistory, i, n);
    for (int end = n - 1; end > 0; end--)
    {
        Order* t = deliveryHistory[0];
        deliveryHistory[0] = deliveryHistory[end];
        deliveryHistory[end] = t;
        siftDown(deliveryHistory, 0, end);
    }
}

string OrderManager::dailyReport(customerTree& customers)
{
    sortHistory();
    double revenue = 0;
    for (int i = 0; i < deliveredCount; i++) revenue += deliveryHistory[i]->bill;

    string rep;
    rep += "DAILY REPORT - FoodExpress Lahore\n";
    rep += "Total orders delivered: " + to_string(deliveredCount) + "\n";
    rep += "Total revenue: Rs. " + fmtMoney(revenue) + "\n";
    rep += "Delivered orders (highest bill first):\n";
    if (deliveredCount == 0) rep += "  none\n";
    for (int i = 0; i < deliveredCount; i++)
        rep += "  Order " + to_string(deliveryHistory[i]->id) + " - " + deliveryHistory[i]->customerData->name
        + " - Rs. " + fmtMoney(deliveryHistory[i]->bill) + "\n";

    rep += "Top 3 customers by total spent:\n";
    customer* top[3];
    customers.topThree(top);
    bool any = false;
    for (int i = 0; i < 3; i++)
        if (top[i] != NULL && top[i]->totalSpent > 0)
        {
            rep += "  " + to_string(i + 1) + ". " + top[i]->name + " - Rs. " + fmtMoney(top[i]->totalSpent) + "\n";
            any = true;
        }
    if (!any) rep += "  none\n";

    cout << "\n" << rep;
    return rep;
}

// ---------------- fxCheck support ----------------

bool OrderManager::check(customerTree& customers, string& err)
{
    customers.resetCheckCounters();
    int ready = 0, dispatched = 0, delivered = 0, queued = 0;

    for (int i = 0; i < nextOrderID - 1; i++)
    {
        Order* o = orders[i];
        string tag = "Order " + to_string(i + 1) + ": ";
        if (o == NULL) { err = tag + "missing from the order table"; return false; }
        if (o->id != i + 1) { err = tag + "stored under the wrong ID"; return false; }
        if (o->customerData == NULL || o->restaurant == NULL) { err = tag + "has no customer or restaurant"; return false; }

        customer* c = o->customerData;
        if (!c->removed && customers.searchCustomer(c->id) != c)
        {
            err = tag + "its customer is not the record stored in the customer tree";
            return false;
        }
        if (o->inQueue) queued++;
        if (o->heapIndex >= 0 && o->status != READY) { err = tag + "has a heap position but is not READY"; return false; }
        c->chkRefs++;

        switch (o->status)
        {
        case PLACED:
            if (o->cancelled) { err = tag + "PLACED but flagged cancelled"; return false; }
            if (!o->inQueue) { err = tag + "PLACED but not in a kitchen queue"; return false; }
            c->chkActive++;
            break;
        case READY:
            if (o->heapIndex < 0) { err = tag + "READY but not in the ready heap"; return false; }
            ready++;
            c->chkActive++;
            break;
        case DISPATCHED:
            if (o->rider == NULL || !o->rider->busy) { err = tag + "DISPATCHED but its rider is not busy"; return false; }
            dispatched++;
            c->chkActive++;
            break;
        case DELIVERED:
            delivered++;
            c->chkDelivered++;
            break;
        case CANCELLED:
            if (!o->cancelled) { err = tag + "CANCELLED but not flagged cancelled"; return false; }
            break;
        }
    }

    if (!readyOrders.check(err)) return false;
    if (ready != readyOrders.size())
    {
        err = "Ready heap holds " + to_string(readyOrders.size()) + " orders but " + to_string(ready) + " orders are READY";
        return false;
    }
    if (riders.countBusy() != dispatched)
    {
        err = "Busy riders (" + to_string(riders.countBusy()) + ") differ from DISPATCHED orders (" + to_string(dispatched) + ")";
        return false;
    }
    if (delivered != deliveredCount)
    {
        err = "Delivery history holds " + to_string(deliveredCount) + " orders but " + to_string(delivered) + " are DELIVERED";
        return false;
    }
    for (int i = 0; i < deliveredCount; i++)
        if (deliveryHistory[i] == NULL || deliveryHistory[i]->status != DELIVERED)
        {
            err = "Delivery history contains an order that is not DELIVERED";
            return false;
        }
    if (queued != restaurants->totalQueued())
    {
        err = "Kitchens hold " + to_string(restaurants->totalQueued()) + " orders but " + to_string(queued) + " orders are marked in-queue";
        return false;
    }
    return customers.verifyCheckCounters(err);
}
