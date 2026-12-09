#ifndef UNDOSTACK_H
#define UNDOSTACK_H

#include "order.h"
#include "restaurant.h"

enum UndoType
{
    UNDO_PLACE_ORDER,
    UNDO_CANCEL_ORDER,
    UNDO_ADD_MENU_ITEM,
    UNDO_REMOVE_MENU_ITEM
};

struct UndoAction
{
    UndoType type;
    Order* order;               // place / cancel
    int previousStatus;         // cancel: stage the order was in
    int restaurantID;           // menu actions
    int itemID;
    MenuItem* item;             // remove: the detached item is kept here until undone

    UndoAction* next;

    UndoAction()
    {
        type = UNDO_PLACE_ORDER;
        order = NULL;
        previousStatus = 0;
        restaurantID = 0;
        itemID = 0;
        item = NULL;
        next = NULL;
    }
};

// Linked-list stack: unlimited depth, push / pop are O(1).
class UndoStack
{
    UndoAction* top;
    UndoStack(const UndoStack&);
    UndoStack& operator=(const UndoStack&);
public:
    UndoStack();
    ~UndoStack();
    void push(UndoAction* action);
    UndoAction* pop();
    bool isEmpty();
};

#endif
