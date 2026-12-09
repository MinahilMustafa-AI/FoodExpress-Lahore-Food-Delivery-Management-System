#ifndef customer_h
#define customer_h

#include <iostream>
#include <string>
using namespace std;

// One record per customer. Everything else (hash table, orders) holds a pointer to it.
struct customer
{
    int id;
    string name;
    string phone;
    int homeArea;
    bool premium;
    double totalSpent;
    int totalOrders;        // delivered orders

    int activeOrders;       // PLACED / READY / DISPATCHED orders (blocks removal)
    int orderRefs;          // every order that points at this record
    bool removed;           // removed from the system but still referenced by old orders

    int chkActive, chkDelivered, chkRefs;   // scratch counters used only by fxCheck

    customer()
    {
        id = 0; homeArea = 0; premium = false; totalSpent = 0; totalOrders = 0;
        activeOrders = 0; orderRefs = 0; removed = false;
        chkActive = chkDelivered = chkRefs = 0;
    }
};

void printCustomer(const customer* c);

struct AVLNode
{
    customer* data;
    AVLNode* left;
    AVLNode* right;
    int height;

    AVLNode(customer* c) { data = c; left = NULL; right = NULL; height = 1; }
};

struct RetiredNode
{
    customer* data;
    RetiredNode* next;
};

struct QueueNode
{
    AVLNode* data;
    QueueNode* next;
    QueueNode(AVLNode* n) { data = n; next = NULL; }
};

class NodeQueue
{
    QueueNode* front;
    QueueNode* rear;
    int count;
public:
    NodeQueue() { front = rear = NULL; count = 0; }
    ~NodeQueue() { while (!isEmpty()) dequeue(); }
    bool isEmpty() { return front == NULL; }
    int size() { return count; }
    void enqueue(AVLNode* node)
    {
        QueueNode* n = new QueueNode(node);
        if (rear == NULL) front = rear = n;
        else { rear->next = n; rear = n; }
        count++;
    }
    AVLNode* dequeue()
    {
        if (isEmpty()) return NULL;
        QueueNode* t = front;
        AVLNode* v = t->data;
        front = front->next;
        if (front == NULL) rear = NULL;
        delete t;
        count--;
        return v;
    }
};

class PhoneHashTable;

// AVL tree keyed by customer ID. The tree owns the customer records.
class customerTree
{
    AVLNode* root;
    int count;
    RetiredNode* retired;       // removed customers that old orders still point to

    int getHeight(AVLNode* node);
    int getBalance(AVLNode* node);
    void updateHeight(AVLNode* node);
    AVLNode* rightRotate(AVLNode* y);
    AVLNode* leftRotate(AVLNode* x);
    AVLNode* rebalance(AVLNode* node);
    AVLNode* insertNode(AVLNode* node, customer* c, bool& inserted);
    AVLNode* removeMinNode(AVLNode* node);
    AVLNode* deleteHelper(AVLNode* node, int id, customer*& victim);
    void inorderHelper(AVLNode* node);
    void preorderHelper(AVLNode* node);
    AVLNode* searchHelper(AVLNode* node, int id);
    void rangeHelper(AVLNode* node, int low, int high, bool& found);
    void bestHelper(AVLNode* node, customer*& best);
    void top3Helper(AVLNode* node, customer* top[3]);
    void destroy(AVLNode* node);
    int checkNode(AVLNode* node, bool hasLo, int lo, bool hasHi, int hi, int& cnt, string& err);
    bool phonesHelper(AVLNode* node, PhoneHashTable& h, string& err);
    void resetHelper(AVLNode* node);
    bool verifyHelper(AVLNode* node, string& err);
    bool verifyOne(customer* c, string& err);

    customerTree(const customerTree&);
    customerTree& operator=(const customerTree&);
public:
    customerTree();
    ~customerTree();

    int size() const { return count; }
    bool addCustomer(customer* c);              // takes ownership; false if the ID exists
    bool removeCustomer(int id);                // unlinks; frees (or retires) the record
    customer* searchCustomer(int id);
    void listCustomersInRange(int low, int high);
    void displayTopSpender();
    void topThree(customer* top[3]);

    void displayInorder();
    void displayPreorder();
    void displayLevelOrder();

    // fxCheck support
    bool check(int& nodesCounted, string& err);
    bool verifyPhones(PhoneHashTable& h, string& err);
    void resetCheckCounters();
    bool verifyCheckCounters(string& err);
};

#endif
