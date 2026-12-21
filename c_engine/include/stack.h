#ifndef STACK_H
#define STACK_H

#include "patient.h"
#include "avl.h"

// Islem turleri
typedef enum
{
    INSERT,
    DELETE,
    UPDATE

} ActionType;


// Hasta uzerinde yapilan islem
typedef struct
{
    ActionType type;

    Patient before;
    Patient after;

} Action;


// Stack dugumu
typedef struct StackNode
{
    Action action;

    struct StackNode* next;

} StackNode;


// Stack yapisi
typedef struct
{
    StackNode* top;
    int size;

} Stack;


// Temel Stack fonksiyonlari
void initStack(Stack* stack);

int push(Stack* stack, Action action);

int pop(Stack* stack, Action* action);

int peek(Stack* stack, Action* action);

int isEmpty(Stack* stack);

void clearStack(Stack* stack);


// Geri alma ve yeniden yapma
int undo(AVLNode** root, Stack* undoStack, Stack* redoStack);

int redo(AVLNode** root, Stack* undoStack, Stack* redoStack);

// Gecmis kaydi tutan hasta islemleri

int insertWithHistory(
    AVLNode** root,
    Stack* undoStack,
    Stack* redoStack,
    Patient patient
);

int deleteWithHistory(
    AVLNode** root,
    Stack* undoStack,
    Stack* redoStack,
    int id
);

int updateWithHistory(
    AVLNode** root,
    Stack* undoStack,
    Stack* redoStack,
    Patient patient
);
#endif