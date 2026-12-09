#ifndef phonehash_h
#define phonehash_h

#include <iostream>
#include <string>
#include "customer.h"
using namespace std;

struct PhoneNode
{
    customer* data;         // points at the one real customer record
    PhoneNode* next;        // chaining handles two phones with the same position

    PhoneNode(customer* c) { data = c; next = NULL; }
};

class PhoneHashTable
{
    static const int PHONE_SALT = 977;

    PhoneNode** table;
    int capacity;
    int customerCount;

    int hashFunction(const string& phone) const;
    bool isPrime(int n);
    int nextPrime(int n);
    void resize();

    PhoneHashTable(const PhoneHashTable&);
    PhoneHashTable& operator=(const PhoneHashTable&);
public:
    PhoneHashTable();
    ~PhoneHashTable();

    bool insert(customer* c);
    customer* find(const string& phone);
    bool remove(const string& phone);
    void displayStats();

    int size() const { return customerCount; }
    bool check(int& entries, string& err);
};

#endif
