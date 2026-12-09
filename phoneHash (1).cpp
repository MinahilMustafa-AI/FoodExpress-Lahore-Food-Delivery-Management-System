#include "phoneHash.h"

PhoneHashTable::PhoneHashTable()
{
    capacity = 11;
    customerCount = 0;
    table = new PhoneNode * [capacity];
    for (int i = 0; i < capacity; i++) table[i] = NULL;
}

PhoneHashTable::~PhoneHashTable()
{
    for (int i = 0; i < capacity; i++)
    {
        PhoneNode* t = table[i];
        while (t != NULL)
        {
            PhoneNode* n = t->next;
            delete t;            // only the node: the customer record belongs to the tree
            t = n;
        }
    }
    delete[] table;
}

// polynomial hash with base PHONE_SALT, reduced mod table size at every step
int PhoneHashTable::hashFunction(const string& phone) const
{
    long long h = 0;
    for (int i = 0; i < (int)phone.length(); i++)
        h = (h * PHONE_SALT + (unsigned char)phone[i]) % capacity;
    return (int)h;
}

bool PhoneHashTable::insert(customer* c)
{
    if (c == NULL) return false;
    int index = hashFunction(c->phone);
    for (PhoneNode* t = table[index]; t != NULL; t = t->next)
        if (t->data->phone == c->phone)
        {
            cout << "Duplicate phone number!\n";
            return false;
        }
    PhoneNode* n = new PhoneNode(c);
    n->next = table[index];
    table[index] = n;
    customerCount++;
    if (customerCount * 4 > capacity * 3)       // more than 75% full
        resize();
    return true;
}

customer* PhoneHashTable::find(const string& phone)
{
    int index = hashFunction(phone);
    for (PhoneNode* t = table[index]; t != NULL; t = t->next)
        if (t->data->phone == phone) return t->data;
    return NULL;
}

bool PhoneHashTable::remove(const string& phone)
{
    int index = hashFunction(phone);
    PhoneNode* t = table[index];
    PhoneNode* prev = NULL;
    while (t != NULL)
    {
        if (t->data->phone == phone)
        {
            if (prev == NULL) table[index] = t->next;
            else prev->next = t->next;
            delete t;
            customerCount--;
            return true;
        }
        prev = t;
        t = t->next;
    }
    return false;
}

bool PhoneHashTable::isPrime(int n)
{
    if (n < 2) return false;
    for (int i = 2; (long long)i * i <= n; i++)
        if (n % i == 0) return false;
    return true;
}

int PhoneHashTable::nextPrime(int n)
{
    while (!isPrime(n)) n++;
    return n;
}

void PhoneHashTable::resize()
{
    int oldCapacity = capacity;
    PhoneNode** oldTable = table;

    capacity = nextPrime(oldCapacity * 2);
    table = new PhoneNode * [capacity];
    for (int i = 0; i < capacity; i++) table[i] = NULL;

    for (int i = 0; i < oldCapacity; i++)
    {
        PhoneNode* t = oldTable[i];
        while (t != NULL)
        {
            PhoneNode* nextNode = t->next;
            int ni = hashFunction(t->data->phone);
            t->next = table[ni];
            table[ni] = t;
            t = nextNode;
        }
    }
    delete[] oldTable;
    cout << "Hash table resized: " << oldCapacity << " -> " << capacity << " slots\n";
}

void PhoneHashTable::displayStats()
{
    int maxChain = 0;
    for (int i = 0; i < capacity; i++)
    {
        int c = 0;
        for (PhoneNode* t = table[i]; t != NULL; t = t->next) c++;
        if (c > maxChain) maxChain = c;
    }
    double load = (double)customerCount / capacity * 100.0;
    long long tenths = (long long)(load * 10 + 0.5);
    cout << "----- Phone Table Stats -----\n";
    cout << "Table size (slots): " << capacity << endl;
    cout << "Customers stored:   " << customerCount << endl;
    cout << "Load:               " << tenths / 10 << "." << tenths % 10 << "% full\n";
    cout << "Longest chain:      " << maxChain << " entries in one slot\n";
}

bool PhoneHashTable::check(int& entries, string& err)
{
    entries = 0;
    for (int i = 0; i < capacity; i++)
        for (PhoneNode* t = table[i]; t != NULL; t = t->next)
        {
            if (t->data == NULL) { err = "Phone table: empty customer pointer"; return false; }
            if (hashFunction(t->data->phone) != i)
            {
                err = "Phone table: " + t->data->phone + " is stored in the wrong slot";
                return false;
            }
            entries++;
        }
    if (entries != customerCount)
    {
        err = "Phone table: counter " + to_string(customerCount) + " differs from entries found " + to_string(entries);
        return false;
    }
    if (customerCount * 4 > capacity * 3)
    {
        err = "Phone table: more than 75% full but not resized";
        return false;
    }
    return true;
}
