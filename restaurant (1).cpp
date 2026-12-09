#include "restaurant.h"
#include "graph.h"
#include "util.h"
#include <fstream>

MenuWalker::MenuWalker(MenuItem* start) { current = start; }
MenuItem* MenuWalker::getItem() { return current; }
bool MenuWalker::atEnd() { return current == NULL; }
void MenuWalker::moveForward() { if (current != NULL) current = current->next; }
void MenuWalker::moveBackward() { if (current != NULL) current = current->prev; }

RestaurantList::RestaurantList() { head = NULL; }

RestaurantList::~RestaurantList()
{
    Restaurant* t = head;
    while (t != NULL)
    {
        Restaurant* nr = t->next;
        MenuItem* item = t->menuHead;
        while (item != NULL)
        {
            MenuItem* ni = item->next;
            delete item;
            item = ni;
        }
        delete t;
        t = nr;
    }
}

bool RestaurantList::loadRestaurants(string filename)
{
    ifstream f(filename);
    if (!f)
    {
        cout << "Restaurants file not found: " << filename << endl;
        return false;
    }
    string line, fld[3];
    Restaurant* last = NULL;
    while (getline(f, line))
    {
        line = trimStr(line);
        if (line.empty()) continue;
        long long id, area;
        if (splitCSV(line, fld, 3) != 3 || !parseLong(fld[0], id) || !parseLong(fld[2], area) || fld[1].empty()
            || id < 0 || id > 2000000000LL || area < 0 || area > 2000000000LL)
        {
            cout << "Skipping bad restaurant line: " << line << endl;
            continue;
        }
        if (findRestaurant((int)id) != NULL)
        {
            cout << "Skipping duplicate restaurant ID " << id << endl;
            continue;
        }
        Restaurant* r = new Restaurant();
        r->id = (int)id;
        r->name = fld[1];
        r->areaID = (int)area;
        if (last == NULL) head = r; else last->next = r;
        last = r;
    }
    return true;
}

Restaurant* RestaurantList::findRestaurant(int id)
{
    for (Restaurant* t = head; t != NULL; t = t->next)
        if (t->id == id) return t;
    return NULL;
}

void RestaurantList::displayRestaurants()
{
    cout << "----- Restaurants -----\n";
    if (head == NULL) cout << "(none)\n";
    for (Restaurant* t = head; t != NULL; t = t->next)
        cout << t->id << ". " << t->name << " (area " << t->areaID << ")\n";
}

MenuItem* RestaurantList::findMenuItem(int restaurantID, int itemID)
{
    Restaurant* r = findRestaurant(restaurantID);
    if (r == NULL) return NULL;
    for (MenuItem* t = r->menuHead; t != NULL; t = t->next)
        if (t->id == itemID) return t;
    return NULL;
}

// Sorted insert. Worst case O(n): must walk past all cheaper items.
bool RestaurantList::restoreMenuItem(int restaurantID, MenuItem* item)
{
    Restaurant* r = findRestaurant(restaurantID);
    if (r == NULL || item == NULL) return false;
    if (findMenuItem(restaurantID, item->id) != NULL) return false;

    item->next = NULL;
    item->prev = NULL;

    if (r->menuHead == NULL)
    {
        r->menuHead = r->menuTail = item;
        return true;
    }
    if (item->price < r->menuHead->price)
    {
        item->next = r->menuHead;
        r->menuHead->prev = item;
        r->menuHead = item;
        return true;
    }
    MenuItem* t = r->menuHead;
    while (t->next != NULL && t->next->price <= item->price) t = t->next;
    item->next = t->next;
    item->prev = t;
    if (t->next != NULL) t->next->prev = item;
    else r->menuTail = item;
    t->next = item;
    return true;
}

bool RestaurantList::addMenuItem(int restaurantID, int itemID, string itemName, double price)
{
    Restaurant* r = findRestaurant(restaurantID);
    if (r == NULL)
    {
        cout << "Restaurant not found.\n";
        return false;
    }
    if (price < 0 || itemName.empty())
    {
        cout << "Invalid item name or price.\n";
        return false;
    }
    if (findMenuItem(restaurantID, itemID) != NULL)
    {
        cout << "This restaurant already has an item with ID " << itemID << ".\n";
        return false;
    }
    MenuItem* m = new MenuItem();
    m->id = itemID;
    m->name = itemName;
    m->price = price;
    restoreMenuItem(restaurantID, m);
    return true;
}

// Worst case O(n) to find the item, O(1) to unlink it.
MenuItem* RestaurantList::detachMenuItem(int restaurantID, int itemID)
{
    Restaurant* r = findRestaurant(restaurantID);
    if (r == NULL) return NULL;
    MenuItem* t = r->menuHead;
    while (t != NULL && t->id != itemID) t = t->next;
    if (t == NULL) return NULL;

    if (t->prev != NULL) t->prev->next = t->next;
    else r->menuHead = t->next;
    if (t->next != NULL) t->next->prev = t->prev;
    else r->menuTail = t->prev;
    t->next = NULL;
    t->prev = NULL;
    return t;
}

bool RestaurantList::removeMenuItem(int restaurantID, int itemID)
{
    MenuItem* m = detachMenuItem(restaurantID, itemID);
    if (m == NULL) return false;
    delete m;
    return true;
}

void RestaurantList::displayMenuForward(int restaurantID)
{
    Restaurant* r = findRestaurant(restaurantID);
    if (r == NULL)
    {
        cout << "Restaurant not found.\n";
        return;
    }
    cout << "Menu of " << r->name << " (cheapest to costliest):\n";
    if (r->menuHead == NULL) cout << "  (empty)\n";
    for (MenuWalker w(r->menuHead); !w.atEnd(); w.moveForward())
        cout << "  " << w.getItem()->id << ". " << w.getItem()->name << " - Rs. " << fmtMoney(w.getItem()->price) << endl;
}

void RestaurantList::displayMenuBackward(int restaurantID)
{
    Restaurant* r = findRestaurant(restaurantID);
    if (r == NULL)
    {
        cout << "Restaurant not found.\n";
        return;
    }
    cout << "Menu of " << r->name << " (costliest to cheapest):\n";
    if (r->menuTail == NULL) cout << "  (empty)\n";
    for (MenuWalker w(r->menuTail); !w.atEnd(); w.moveBackward())
        cout << "  " << w.getItem()->id << ". " << w.getItem()->name << " - Rs. " << fmtMoney(w.getItem()->price) << endl;
}

int RestaurantList::totalQueued()
{
    int n = 0;
    for (Restaurant* r = head; r != NULL; r = r->next) n += r->kitchen.size();
    return n;
}

bool RestaurantList::check(string& err)
{
    for (Restaurant* r = head; r != NULL; r = r->next)
    {
        MenuItem* prev = NULL;
        for (MenuItem* m = r->menuHead; m != NULL; m = m->next)
        {
            if (m->prev != prev)
            {
                err = r->name + " menu: broken back-link at item " + to_string(m->id);
                return false;
            }
            if (prev != NULL && prev->price > m->price)
            {
                err = r->name + " menu: not sorted by price at item " + to_string(m->id);
                return false;
            }
            prev = m;
        }
        if (r->menuTail != prev)
        {
            err = r->name + " menu: tail pointer is wrong";
            return false;
        }
        if (!r->kitchen.check(err))
        {
            err = r->name + " " + err;
            return false;
        }
    }
    return true;
}
