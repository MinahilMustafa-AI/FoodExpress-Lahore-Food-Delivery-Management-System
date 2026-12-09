#include <iostream>
#include "foodexpress.h"
#include "huffman.h"
#include "util.h"
using namespace std;

static bool g_quit = false;     // set when input ends

static bool askAreaPair(FoodExpress& fx, int& a, int& b)
{
    for (int i = 0; i < fx.city.nodeCount(); i++)
        cout << "  " << i << " = " << fx.city.getAreaName(i) << endl;
    if (!askInt("From area ID: ", a)) return false;
    if (!askInt("To area ID: ", b)) return false;
    return true;
}

static void cityMenu(FoodExpress& fx)
{
    cout << "\n--- City Map ---\n1. Shortest route\n2. Delivery zone\n3. Close a road\n4. Re-open a road\n5. Show map\n6. Check connectivity\n0. Back\n";
    int ch;
    if (!askInt("Choice: ", ch)) { g_quit = true; return; }
    int a, b;
    switch (ch)
    {
    case 1: if (askAreaPair(fx, a, b)) fx.city.shortestRoute(a, b); else g_quit = true; break;
    case 2:
        for (int i = 0; i < fx.city.nodeCount(); i++) cout << "  " << i << " = " << fx.city.getAreaName(i) << endl;
        if (!askInt("Start area ID: ", a) || !askInt("K (max roads): ", b)) { g_quit = true; break; }
        fx.city.deliveryZone(a, b);
        break;
    case 3: if (askAreaPair(fx, a, b)) fx.city.closeRoad(a, b); else g_quit = true; break;
    case 4: if (askAreaPair(fx, a, b)) fx.city.reopenRoad(a, b); else g_quit = true; break;
    case 5: fx.city.displayGraph(); break;
    case 6: fx.city.checkConnectivity(); break;
    case 0: break;
    default: cout << "Invalid choice.\n";
    }
}

static void customerMenu(FoodExpress& fx)
{
    cout << "\n--- Customers ---\n1. Add customer\n2. Remove customer\n3. Search by ID\n4. List ID range\n5. Top spender\n"
        << "6. Display tree structure\n7. Find by phone\n8. Phone table stats\n0. Back\n";
    int ch;
    if (!askInt("Choice: ", ch)) { g_quit = true; return; }
    int id, id2, area;
    string name, phone;
    bool prem;
    switch (ch)
    {
    case 1:
        if (!askInt("Customer ID: ", id) || !askString("Name: ", name) || !askString("Phone: ", phone)
            || !askInt("Home area ID: ", area) || !askYesNo("Premium customer?", prem)) { g_quit = true; break; }
        fx.addCustomer(id, name, phone, area, prem);
        break;
    case 2:
        if (!askInt("Customer ID: ", id)) { g_quit = true; break; }
        fx.removeCustomer(id);
        break;
    case 3:
    {
        if (!askInt("Customer ID: ", id)) { g_quit = true; break; }
        customer* c = fx.customers.searchCustomer(id);
        if (c) printCustomer(c); else cout << "Customer not found.\n";
        break;
    }
    case 4:
        if (!askInt("Low ID: ", id) || !askInt("High ID: ", id2)) { g_quit = true; break; }
        fx.customers.listCustomersInRange(id, id2);
        break;
    case 5: fx.customers.displayTopSpender(); break;
    case 6:
        fx.customers.displayInorder();
        fx.customers.displayPreorder();
        fx.customers.displayLevelOrder();
        break;
    case 7:
    {
        if (!askString("Phone: ", phone)) { g_quit = true; break; }
        customer* c = fx.phones.find(phone);
        if (c) printCustomer(c); else cout << "No customer with this phone number.\n";
        break;
    }
    case 8: fx.phones.displayStats(); break;
    case 0: break;
    default: cout << "Invalid choice.\n";
    }
}

static void restaurantMenu(FoodExpress& fx)
{
    cout << "\n--- Restaurants & Menus ---\n1. List restaurants\n2. Add menu item\n3. Remove menu item\n"
        << "4. Show menu (cheapest first)\n5. Show menu (costliest first)\n6. Prepare next order (kitchen)\n0. Back\n";
    int ch;
    if (!askInt("Choice: ", ch)) { g_quit = true; return; }
    int rid, iid;
    string name;
    double price;
    switch (ch)
    {
    case 1: fx.restaurants.displayRestaurants(); break;
    case 2:
        if (!askInt("Restaurant ID: ", rid) || !askInt("Item ID: ", iid) || !askString("Item name: ", name)
            || !askDouble("Price: ", price)) { g_quit = true; break; }
        fx.orders.addMenuItemUndo(rid, iid, name, price);
        break;
    case 3:
        if (!askInt("Restaurant ID: ", rid) || !askInt("Item ID: ", iid)) { g_quit = true; break; }
        fx.orders.removeMenuItemUndo(rid, iid);
        break;
    case 4:
        if (!askInt("Restaurant ID: ", rid)) { g_quit = true; break; }
        fx.restaurants.displayMenuForward(rid);
        break;
    case 5:
        if (!askInt("Restaurant ID: ", rid)) { g_quit = true; break; }
        fx.restaurants.displayMenuBackward(rid);
        break;
    case 6:
        if (!askInt("Restaurant ID: ", rid)) { g_quit = true; break; }
        fx.orders.prepareNext(rid);
        break;
    case 0: break;
    default: cout << "Invalid choice.\n";
    }
}

static void placeOrderUI(FoodExpress& fx)
{
    string phone;
    int rid;
    if (!askString("Customer phone: ", phone)) { g_quit = true; return; }
    customer* c = fx.phones.find(phone);
    if (c == NULL) { cout << "No customer with this phone number.\n"; return; }
    cout << "Customer: " << c->name << (c->premium ? " (premium)" : "") << endl;
    fx.restaurants.displayRestaurants();
    if (!askInt("Restaurant ID: ", rid)) { g_quit = true; return; }
    if (fx.restaurants.findRestaurant(rid) == NULL) { cout << "Restaurant not found.\n"; return; }
    fx.restaurants.displayMenuForward(rid);

    const int MAXITEMS = 50;
    int ids[MAXITEMS], qty[MAXITEMS], n = 0;
    while (n < MAXITEMS)
    {
        int iid, q;
        if (!askInt("Item ID (0 to finish): ", iid)) { g_quit = true; return; }
        if (iid == 0) break;
        if (fx.restaurants.findMenuItem(rid, iid) == NULL) { cout << "That item is not on this menu.\n"; continue; }
        if (!askInt("Quantity: ", q)) { g_quit = true; return; }
        if (q <= 0) { cout << "Quantity must be at least 1.\n"; continue; }
        ids[n] = iid;
        qty[n] = q;
        n++;
    }
    fx.orders.placeOrder(phone, rid, ids, qty, n);
}

static void orderMenu(FoodExpress& fx)
{
    cout << "\n--- Orders & Dispatch ---\n1. Place order\n2. Cancel order\n3. Dispatch next ready order\n"
        << "4. Complete delivery\n5. Show one order\n6. Show all orders\n7. Show riders\n0. Back\n";
    int ch, id;
    if (!askInt("Choice: ", ch)) { g_quit = true; return; }
    switch (ch)
    {
    case 1: placeOrderUI(fx); break;
    case 2:
        if (!askInt("Order ID: ", id)) { g_quit = true; break; }
        fx.orders.cancelOrder(id);
        break;
    case 3: fx.orders.dispatchNext(); break;
    case 4:
        if (!askInt("Order ID: ", id)) { g_quit = true; break; }
        fx.orders.completeDelivery(id);
        break;
    case 5:
        if (!askInt("Order ID: ", id)) { g_quit = true; break; }
        fx.orders.displayOrder(id);
        break;
    case 6: fx.orders.displayAllOrders(); break;
    case 7: fx.orders.displayRiders(); break;
    case 0: break;
    default: cout << "Invalid choice.\n";
    }
}

static void reportMenu(FoodExpress& fx)
{
    cout << "\n--- Report ---\n1. Sort delivery history\n2. Daily report + compression\n0. Back\n";
    int ch;
    if (!askInt("Choice: ", ch)) { g_quit = true; return; }
    if (ch == 1)
    {
        fx.orders.sortHistory();
        cout << "Delivery history sorted by bill (highest first).\n";
    }
    else if (ch == 2)
    {
        string text = fx.orders.dailyReport(fx.customers);
        Huffman::compressReport(text);
    }
    else if (ch != 0) cout << "Invalid choice.\n";
}

// quick sample data so the whole system can be tried in a minute
static void loadDemo(FoodExpress& fx)
{
    fx.addCustomer(1, "Ali", "03001111111", 2, false);
    fx.addCustomer(2, "Sara", "03002222222", 4, true);
    fx.addCustomer(3, "Bilal", "03003333333", 1, false);
    fx.orders.addMenuItemUndo(1, 1, "Burger", 650);
    fx.orders.addMenuItemUndo(1, 2, "Fries", 200);
    fx.orders.addMenuItemUndo(1, 3, "Pizza", 900);
    fx.orders.addMenuItemUndo(2, 1, "Biryani", 350);
    fx.orders.addMenuItemUndo(2, 2, "Karahi", 1200);
}

int main()
{
    FoodExpress fx;
    if (!fx.loadFiles("areas.txt", "roads.txt", "restaurants.txt", "riders.txt"))
        cout << "Warning: some input files could not be loaded completely.\n";
    cout << "===== FoodExpress Lahore =====\n";
    fxCheck(fx);

    while (!g_quit)
    {
        cout << "\n===== MAIN MENU =====\n1. City map\n2. Customers\n3. Restaurants & menus\n4. Orders & dispatch\n"
            << "5. Undo last action\n6. Reports\n7. Run self-check\n8. Load demo data\n0. Exit\n";
        int ch;
        if (!askInt("Choice: ", ch)) break;
        if (ch == 0) break;
        switch (ch)
        {
        case 1: cityMenu(fx); break;
        case 2: customerMenu(fx); break;
        case 3: restaurantMenu(fx); break;
        case 4: orderMenu(fx); break;
        case 5: fx.orders.undoLastAction(); break;
        case 6: reportMenu(fx); break;
        case 7: break;
        case 8: loadDemo(fx); break;
        default: cout << "Invalid choice.\n"; continue;
        }
        fxCheck(fx);
    }
    cout << "Goodbye.\n";
    return 0;
}
