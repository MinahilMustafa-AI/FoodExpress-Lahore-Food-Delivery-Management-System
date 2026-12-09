#include "undostack.h"

UndoStack::UndoStack() { top = NULL; }

UndoStack::~UndoStack()
{
    while (top != NULL)
    {
        UndoAction* t = top;
        top = top->next;
        if (t->type == UNDO_REMOVE_MENU_ITEM)
            delete t->item;             // removed item that was never restored
        delete t;
    }
}

void UndoStack::push(UndoAction* action)
{
    action->next = top;
    top = action;
}

UndoAction* UndoStack::pop()
{
    if (top == NULL) return NULL;
    UndoAction* t = top;
    top = top->next;
    t->next = NULL;
    return t;
}

bool UndoStack::isEmpty() { return top == NULL; }
