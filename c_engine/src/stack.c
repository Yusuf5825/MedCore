#include <stdio.h>
#include <stdlib.h>

#include "stack.h"


void initStack(Stack* stack)
{
    stack->top = NULL;
    stack->size = 0;
}


int isEmpty(Stack* stack)
{
    return stack->top == NULL;
}


int push(Stack* stack, Action action)
{
    StackNode* newNode = malloc(sizeof(StackNode));

    if (newNode == NULL)
        return 0;

    newNode->action = action;

    newNode->next = stack->top;

    stack->top = newNode;

    stack->size++;

    return 1;
}


int pop(Stack* stack, Action* action)
{
    if (isEmpty(stack))
        return 0;

    StackNode* temp = stack->top;

    *action = temp->action;

    stack->top = temp->next;

    free(temp);

    stack->size--;

    return 1;
}


int peek(Stack* stack, Action* action)
{
    if (isEmpty(stack))
        return 0;

    *action = stack->top->action;

    return 1;
}


void clearStack(Stack* stack)
{
    Action action;

    while (!isEmpty(stack))
    {
        pop(stack, &action);
    }
}
int insertWithHistory(
    AVLNode** root,
    Stack* undoStack,
    Stack* redoStack,
    Patient patient
)
{
    // Hasta zaten mevcut mu?
    if (searchPatient(*root, patient.id) != NULL)
        return 0;

    Action action = {0};

    action.type = INSERT;
    action.after = patient;

    // Islemi Stack'e kaydet
    if (!push(undoStack, action))
        return 0;

    // AVL agacina ekle
    *root = insertPatient(*root, patient);

    // Eklemenin basarili oldugunu kontrol et
    if (searchPatient(*root, patient.id) == NULL)
    {
        pop(undoStack, &action);
        return 0;
    }

    // Yeni islem yapildigi icin Redo gecmisini temizle
    clearStack(redoStack);

    return 1;
}
int deleteWithHistory(
    AVLNode** root,
    Stack* undoStack,
    Stack* redoStack,
    int id
)
{
    AVLNode* found = searchPatient(*root, id);

    if (found == NULL)
        return 0;

    Action action = {0};

    action.type = DELETE;

    // Silmeden once hastanin bilgilerini sakla
    action.before = found->patient;

    if (!push(undoStack, action))
        return 0;

    // Hastayi sil
    *root = deletePatient(*root, id);

    clearStack(redoStack);

    return 1;
}
int updateWithHistory(
    AVLNode** root,
    Stack* undoStack,
    Stack* redoStack,
    Patient patient
)
{
    AVLNode* found = searchPatient(
        *root,
        patient.id
    );

    if (found == NULL)
        return 0;

    Action action = {0};

    action.type = UPDATE;

    // Eski ve yeni bilgileri sakla
    action.before = found->patient;
    action.after = patient;

    if (!push(undoStack, action))
        return 0;

    if (!updatePatient(*root, patient))
    {
        pop(undoStack, &action);
        return 0;
    }

    clearStack(redoStack);

    return 1;
}
int undo(
    AVLNode** root,
    Stack* undoStack,
    Stack* redoStack
)
{
    Action action;

    if (!peek(undoStack, &action))
    {
        printf("Geri alinacak islem yok!\n");
        return 0;
    }

    // Redo Stack icin once bellek ayir
    if (!push(redoStack, action))
        return 0;

    int success = 0;

    switch (action.type)
    {
        case INSERT:

            if (searchPatient(*root, action.after.id) != NULL)
            {
                *root = deletePatient(
                    *root,
                    action.after.id
                );

                success = 1;
            }

            break;

        case DELETE:

            if (searchPatient(*root, action.before.id) == NULL)
            {
                *root = insertPatient(
                    *root,
                    action.before
                );

                success = searchPatient(
                    *root,
                    action.before.id
                ) != NULL;
            }

            break;

        case UPDATE:

            success = updatePatient(
                *root,
                action.before
            );

            break;
    }

    if (!success)
    {
        pop(redoStack, &action);
        return 0;
    }

    pop(undoStack, &action);

    return 1;
}
int redo(
    AVLNode** root,
    Stack* undoStack,
    Stack* redoStack
)
{
    Action action;

    if (!peek(redoStack, &action))
    {
        printf("Yeniden yapilacak islem yok!\n");
        return 0;
    }

    if (!push(undoStack, action))
        return 0;

    int success = 0;

    switch (action.type)
    {
        case INSERT:

            if (searchPatient(*root, action.after.id) == NULL)
            {
                *root = insertPatient(
                    *root,
                    action.after
                );

                success = searchPatient(
                    *root,
                    action.after.id
                ) != NULL;
            }

            break;

        case DELETE:

            if (searchPatient(*root, action.before.id) != NULL)
            {
                *root = deletePatient(
                    *root,
                    action.before.id
                );

                success = 1;
            }

            break;

        case UPDATE:

            success = updatePatient(
                *root,
                action.after
            );

            break;
    }

    if (!success)
    {
        pop(undoStack, &action);
        return 0;
    }

    pop(redoStack, &action);

    return 1;
}