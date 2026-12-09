#include "foodexpress.h"
#include "util.h"

FoodExpress::FoodExpress() : orders(&phones, &restaurants, &city) {}

bool FoodExpress::loadFiles(const string& areas, const string& roads, const string& restaurantsFile, const string& riders)
{
    bool ok = city.loadAreas(areas);
    if (ok) ok = city.loadRoads(roads) && ok;
    ok = restaurants.loadRestaurants(restaurantsFile) && ok;
    ok = orders.loadRiders(riders) && ok;
    return ok;
}

bool FoodExpress::addCustomer(int id, const string& name, const string& phone, int area, bool premium)
{
    if (id <= 0)
    {
        cout << "Customer ID must be a positive number.\n";
        return false;
    }
    if (name.empty())
    {
        cout << "Name cannot be empty.\n";
        return false;
    }
    if (!allDigits(phone) || phone.length() < 7 || phone.length() > 15)
    {
        cout << "Phone number must be 7 to 15 digits.\n";
        return false;
    }
    if (!city.isValidArea(area))
    {
        cout << "Home area " << area << " does not exist.\n";
        return false;
    }
    if (customers.searchCustomer(id) != NULL)
    {
        cout << "Duplicate customer ID!\n";
        return false;
    }
    if (phones.find(phone) != NULL)
    {
        cout << "Duplicate phone number!\n";
        return false;
    }

    customer* c = new customer();
    c->id = id;
    c->name = name;
    c->phone = phone;
    c->homeArea = area;
    c->premium = premium;

    customers.addCustomer(c);       // one record, owned by the tree
    phones.insert(c);               // the hash table only points to it
    cout << "Customer added successfully.\n";
    return true;
}

bool FoodExpress::removeCustomer(int id)
{
    customer* c = customers.searchCustomer(id);
    if (c == NULL)
    {
        cout << "Customer not found.\n";
        return false;
    }
    if (c->activeOrders > 0)
    {
        cout << "Cannot remove: this customer has " << c->activeOrders << " order(s) that are not delivered yet.\n";
        return false;
    }
    phones.remove(c->phone);            // before the record can be freed
    customers.removeCustomer(id);
    cout << "Customer removed.\n";
    return true;
}

static bool fxCheckCore(FoodExpress& fx, string& err)
{
    if (!fx.city.check(err)) return false;

    int treeCount = 0, hashCount = 0;
    if (!fx.customers.check(treeCount, err)) return false;
    if (!fx.phones.check(hashCount, err)) return false;
    if (treeCount != hashCount)
    {
        err = "Customer count differs: tree has " + to_string(treeCount) + ", phone table has " + to_string(hashCount);
        return false;
    }
    if (!fx.customers.verifyPhones(fx.phones, err)) return false;
    if (!fx.restaurants.check(err)) return false;
    return fx.orders.check(fx.customers, err);
}

bool fxCheck(FoodExpress& fx)
{
    string err;
    if (fxCheckCore(fx, err))
    {
        cout << "[fxCheck] PASSED\n";
        return true;
    }
    cout << "[fxCheck] FAILED: " << err << endl;
    return false;
}
