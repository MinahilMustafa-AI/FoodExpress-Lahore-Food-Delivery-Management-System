#ifndef foodexpress_h
#define foodexpress_h

#include <iostream>
#include <string>
#include "graph.h"
#include "customer.h"
#include "phoneHash.h"
#include "restaurant.h"
#include "orderManager.h"
using namespace std;

// Owns every structure of the system. Each customer / order lives in exactly one place.
class FoodExpress
{
public:
    graph city;
    customerTree customers;         // owns the customer records (AVL by ID)
    PhoneHashTable phones;          // points at the same records
    RestaurantList restaurants;
    OrderManager orders;            // owns the orders; points at customers, restaurants, riders

    FoodExpress();
    bool loadFiles(const string& areas, const string& roads, const string& restaurantsFile, const string& riders);

    bool addCustomer(int id, const string& name, const string& phone, int area, bool premium);
    bool removeCustomer(int id);
};

// Self-check: validates every structure and that they agree with each other.
// Prints PASSED or the first error found.
bool fxCheck(FoodExpress& fx);

#endif
