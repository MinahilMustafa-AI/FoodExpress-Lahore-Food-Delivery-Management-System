#include "customer.h"
#include "phoneHash.h"
#include "util.h"

void printCustomer(const customer* c)
{
    cout << "ID: " << c->id << " | " << c->name << " | " << c->phone
        << " | Area " << c->homeArea
        << " | " << (c->premium ? "Premium" : "Regular")
        << " | Spent Rs. " << fmtMoney(c->totalSpent)
        << " | Orders " << c->totalOrders << endl;
}

customerTree::customerTree()
{
    root = NULL;
    count = 0;
    retired = NULL;
}

void customerTree::destroy(AVLNode* node)
{
    if (node == NULL) return;
    destroy(node->left);
    destroy(node->right);
    delete node->data;
    delete node;
}

customerTree::~customerTree()
{
    destroy(root);
    while (retired != NULL)
    {
        RetiredNode* n = retired->next;
        delete retired->data;
        delete retired;
        retired = n;
    }
}

int customerTree::getHeight(AVLNode* node) { return node == NULL ? 0 : node->height; }

int customerTree::getBalance(AVLNode* node)
{
    return node == NULL ? 0 : getHeight(node->left) - getHeight(node->right);
}

void customerTree::updateHeight(AVLNode* node)
{
    if (node == NULL) return;
    int lh = getHeight(node->left), rh = getHeight(node->right);
    node->height = 1 + (lh > rh ? lh : rh);
}

AVLNode* customerTree::rightRotate(AVLNode* y)
{
    AVLNode* x = y->left;
    y->left = x->right;
    x->right = y;
    updateHeight(y);
    updateHeight(x);
    return x;
}

AVLNode* customerTree::leftRotate(AVLNode* x)
{
    AVLNode* y = x->right;
    x->right = y->left;
    y->left = x;
    updateHeight(x);
    updateHeight(y);
    return y;
}

AVLNode* customerTree::rebalance(AVLNode* node)
{
    if (node == NULL) return NULL;
    updateHeight(node);
    int bf = getBalance(node);
    if (bf > 1)
    {
        if (getBalance(node->left) < 0) node->left = leftRotate(node->left);
        return rightRotate(node);
    }
    if (bf < -1)
    {
        if (getBalance(node->right) > 0) node->right = rightRotate(node->right);
        return leftRotate(node);
    }
    return node;
}

AVLNode* customerTree::insertNode(AVLNode* node, customer* c, bool& inserted)
{
    if (node == NULL)
    {
        inserted = true;
        return new AVLNode(c);
    }
    if (c->id < node->data->id) node->left = insertNode(node->left, c, inserted);
    else if (c->id > node->data->id) node->right = insertNode(node->right, c, inserted);
    else return node;
    return rebalance(node);
}

bool customerTree::addCustomer(customer* c)
{
    if (c == NULL) return false;
    bool inserted = false;
    root = insertNode(root, c, inserted);
    if (inserted) count++;
    return inserted;
}

AVLNode* customerTree::searchHelper(AVLNode* node, int id)
{
    while (node != NULL)
    {
        if (id == node->data->id) return node;
        node = (id < node->data->id) ? node->left : node->right;
    }
    return NULL;
}

customer* customerTree::searchCustomer(int id)
{
    AVLNode* n = searchHelper(root, id);
    return n == NULL ? NULL : n->data;
}

// removes the smallest node of a subtree, but does NOT free its customer
AVLNode* customerTree::removeMinNode(AVLNode* node)
{
    if (node->left == NULL)
    {
        AVLNode* r = node->right;
        delete node;
        return r;
    }
    node->left = removeMinNode(node->left);
    return rebalance(node);
}

AVLNode* customerTree::deleteHelper(AVLNode* node, int id, customer*& victim)
{
    if (node == NULL) return NULL;
    if (id < node->data->id) node->left = deleteHelper(node->left, id, victim);
    else if (id > node->data->id) node->right = deleteHelper(node->right, id, victim);
    else
    {
        victim = node->data;
        if (node->left == NULL || node->right == NULL)
        {
            AVLNode* child = node->left != NULL ? node->left : node->right;
            delete node;
            return child;
        }
        // two children: the in-order successor's record moves up (pointer move, record never copied)
        AVLNode* succ = node->right;
        while (succ->left != NULL) succ = succ->left;
        node->data = succ->data;
        node->right = removeMinNode(node->right);
    }
    return rebalance(node);
}

bool customerTree::removeCustomer(int id)
{
    customer* victim = NULL;
    root = deleteHelper(root, id, victim);
    if (victim == NULL) return false;
    count--;
    if (victim->orderRefs > 0)
    {
        victim->removed = true;
        RetiredNode* r = new RetiredNode();
        r->data = victim;
        r->next = retired;
        retired = r;
    }
    else delete victim;
    return true;
}

void customerTree::inorderHelper(AVLNode* node)
{
    if (node == NULL) return;
    inorderHelper(node->left);
    cout << node->data->id << "(" << node->data->name << ") ";
    inorderHelper(node->right);
}

void customerTree::preorderHelper(AVLNode* node)
{
    if (node == NULL) return;
    cout << node->data->id << "(" << node->data->name << ") ";
    preorderHelper(node->left);
    preorderHelper(node->right);
}

void customerTree::displayInorder()
{
    cout << "Inorder (sorted by ID): ";
    if (root == NULL) cout << "(empty)";
    inorderHelper(root);
    cout << endl;
}

void customerTree::displayPreorder()
{
    cout << "Preorder (root first): ";
    if (root == NULL) cout << "(empty)";
    preorderHelper(root);
    cout << endl;
}

void customerTree::displayLevelOrder()
{
    cout << "Level order:\n";
    if (root == NULL)
    {
        cout << "  (empty)\n";
        return;
    }
    NodeQueue q;
    q.enqueue(root);
    int level = 0;
    while (!q.isEmpty())
    {
        int n = q.size();
        cout << "  Level " << level << ": ";
        for (int i = 0; i < n; i++)
        {
            AVLNode* t = q.dequeue();
            cout << t->data->id << "(" << t->data->name << ") ";
            if (t->left) q.enqueue(t->left);
            if (t->right) q.enqueue(t->right);
        }
        cout << endl;
        level++;
    }
}

// only walks into subtrees that can hold IDs in [low, high]
void customerTree::rangeHelper(AVLNode* node, int low, int high, bool& found)
{
    if (node == NULL) return;
    if (node->data->id > low) rangeHelper(node->left, low, high, found);
    if (node->data->id >= low && node->data->id <= high)
    {
        printCustomer(node->data);
        found = true;
    }
    if (node->data->id < high) rangeHelper(node->right, low, high, found);
}

void customerTree::listCustomersInRange(int low, int high)
{
    if (low > high)
    {
        cout << "Invalid range (low is bigger than high).\n";
        return;
    }
    cout << "Customers with ID in [" << low << ", " << high << "]:\n";
    bool found = false;
    rangeHelper(root, low, high, found);
    if (!found) cout << "  No customers found.\n";
}

void customerTree::bestHelper(AVLNode* node, customer*& best)
{
    if (node == NULL) return;
    bestHelper(node->left, best);
    if (best == NULL || node->data->totalSpent > best->totalSpent) best = node->data;
    bestHelper(node->right, best);
}

void customerTree::displayTopSpender()
{
    customer* best = NULL;
    bestHelper(root, best);
    if (best == NULL)
    {
        cout << "No customers available.\n";
        return;
    }
    cout << "Top Spender: ";
    printCustomer(best);
}

void customerTree::top3Helper(AVLNode* node, customer* top[3])
{
    if (node == NULL) return;
    top3Helper(node->left, top);
    customer* c = node->data;
    if (top[0] == NULL || c->totalSpent > top[0]->totalSpent) { top[2] = top[1]; top[1] = top[0]; top[0] = c; }
    else if (top[1] == NULL || c->totalSpent > top[1]->totalSpent) { top[2] = top[1]; top[1] = c; }
    else if (top[2] == NULL || c->totalSpent > top[2]->totalSpent) top[2] = c;
    top3Helper(node->right, top);
}

void customerTree::topThree(customer* top[3])
{
    top[0] = top[1] = top[2] = NULL;
    top3Helper(root, top);
}

// ---------------- fxCheck support ----------------

int customerTree::checkNode(AVLNode* node, bool hasLo, int lo, bool hasHi, int hi, int& cnt, string& err)
{
    if (node == NULL) return 0;
    if (node->data == NULL) { err = "Customer tree: a node has no customer record"; return -1; }
    int id = node->data->id;
    if ((hasLo && id <= lo) || (hasHi && id >= hi))
    {
        err = "Customer tree: ID " + to_string(id) + " is in the wrong place (BST order broken)";
        return -1;
    }
    cnt++;
    int lh = checkNode(node->left, hasLo, lo, true, id, cnt, err);
    if (lh < 0) return -1;
    int rh = checkNode(node->right, true, id, hasHi, hi, cnt, err);
    if (rh < 0) return -1;
    if (node->height != 1 + (lh > rh ? lh : rh))
    {
        err = "Customer tree: stored height is wrong at ID " + to_string(id);
        return -1;
    }
    if (lh - rh > 1 || rh - lh > 1)
    {
        err = "Customer tree: AVL balance broken at ID " + to_string(id);
        return -1;
    }
    return node->height;
}

bool customerTree::check(int& nodesCounted, string& err)
{
    nodesCounted = 0;
    if (checkNode(root, false, 0, false, 0, nodesCounted, err) < 0) return false;
    if (nodesCounted != count)
    {
        err = "Customer tree: size counter (" + to_string(count) + ") differs from nodes found (" + to_string(nodesCounted) + ")";
        return false;
    }
    return true;
}

bool customerTree::phonesHelper(AVLNode* node, PhoneHashTable& h, string& err)
{
    if (node == NULL) return true;
    if (!phonesHelper(node->left, h, err)) return false;
    if (h.find(node->data->phone) != node->data)
    {
        err = "Customer ID " + to_string(node->data->id) + " is not found (or is a different record) in the phone table";
        return false;
    }
    return phonesHelper(node->right, h, err);
}

bool customerTree::verifyPhones(PhoneHashTable& h, string& err)
{
    return phonesHelper(root, h, err);
}

void customerTree::resetHelper(AVLNode* node)
{
    if (node == NULL) return;
    node->data->chkActive = node->data->chkDelivered = node->data->chkRefs = 0;
    resetHelper(node->left);
    resetHelper(node->right);
}

void customerTree::resetCheckCounters()
{
    resetHelper(root);
    for (RetiredNode* r = retired; r != NULL; r = r->next)
        r->data->chkActive = r->data->chkDelivered = r->data->chkRefs = 0;
}

bool customerTree::verifyOne(customer* c, string& err)
{
    if (c->chkActive != c->activeOrders)
    {
        err = "Customer " + to_string(c->id) + ": active order counter " + to_string(c->activeOrders) + " but orders show " + to_string(c->chkActive);
        return false;
    }
    if (c->chkDelivered != c->totalOrders)
    {
        err = "Customer " + to_string(c->id) + ": delivered counter " + to_string(c->totalOrders) + " but orders show " + to_string(c->chkDelivered);
        return false;
    }
    if (c->chkRefs != c->orderRefs)
    {
        err = "Customer " + to_string(c->id) + ": order reference counter is wrong";
        return false;
    }
    return true;
}

bool customerTree::verifyHelper(AVLNode* node, string& err)
{
    if (node == NULL) return true;
    if (!verifyHelper(node->left, err)) return false;
    if (!verifyOne(node->data, err)) return false;
    return verifyHelper(node->right, err);
}

bool customerTree::verifyCheckCounters(string& err)
{
    if (!verifyHelper(root, err)) return false;
    for (RetiredNode* r = retired; r != NULL; r = r->next)
        if (!verifyOne(r->data, err)) return false;
    return true;
}
