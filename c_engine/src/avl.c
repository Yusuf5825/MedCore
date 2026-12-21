#include <stdio.h>
#include <stdlib.h>

#include "avl.h"


int max(int a, int b)
{
    return (a > b) ? a : b;
}


int getHeight(AVLNode* node)
{
    if (node == NULL)
        return 0;

    return node->height;
}


int getBalance(AVLNode* node)
{
    if (node == NULL)
        return 0;

    return getHeight(node->left)
         - getHeight(node->right);
}


AVLNode* createNode(Patient patient)
{
    AVLNode* node = malloc(sizeof(AVLNode));

    if (node == NULL)
    {
        fprintf(stderr, "Bellek ayirma hatasi!\n");
        return NULL;
    }

    node->patient = patient;

    node->height = 1;

    node->left = NULL;
    node->right = NULL;

    return node;
}
AVLNode* rightRotate(AVLNode* y)
{
    AVLNode* x = y->left;
    AVLNode* T2 = x->right;

    x->right = y;
    y->left = T2;

    y->height = 1 + max(
        getHeight(y->left),
        getHeight(y->right)
    );

    x->height = 1 + max(
        getHeight(x->left),
        getHeight(x->right)
    );

    return x;
}


AVLNode* leftRotate(AVLNode* x)
{
    AVLNode* y = x->right;
    AVLNode* T2 = y->left;

    y->left = x;
    x->right = T2;

    x->height = 1 + max(
        getHeight(x->left),
        getHeight(x->right)
    );

    y->height = 1 + max(
        getHeight(y->left),
        getHeight(y->right)
    );

    return y;
}
AVLNode* insertPatient(AVLNode* root, Patient patient)
{
    if (root == NULL)
        return createNode(patient);

    if (patient.id < root->patient.id)
        root->left = insertPatient(root->left, patient);

    else if (patient.id > root->patient.id)
        root->right = insertPatient(root->right, patient);

    else
    {
        printf("Bu ID zaten mevcut!\n");
        return root;
    }

    root->height = 1 + max(
        getHeight(root->left),
        getHeight(root->right)
    );

    int balance = getBalance(root);

    // LL
    if (balance > 1 &&
        patient.id < root->left->patient.id)
        return rightRotate(root);

    // RR
    if (balance < -1 &&
        patient.id > root->right->patient.id)
        return leftRotate(root);

    // LR
    if (balance > 1 &&
        patient.id > root->left->patient.id)
    {
        root->left = leftRotate(root->left);
        return rightRotate(root);
    }

    // RL
    if (balance < -1 &&
        patient.id < root->right->patient.id)
    {
        root->right = rightRotate(root->right);
        return leftRotate(root);
    }

    return root;
}
AVLNode* searchPatient(AVLNode* root, int id)
{
    if (root == NULL)
        return NULL;

    if (id == root->patient.id)
        return root;

    if (id < root->patient.id)
        return searchPatient(root->left, id);

    return searchPatient(root->right, id);
}


int updatePatient(AVLNode* root, Patient patient)
{
    AVLNode* found = searchPatient(root, patient.id);

    if (found == NULL)
        return 0;

    found->patient = patient;

    return 1;
}
static AVLNode* minValueNode(AVLNode* node)
{
    AVLNode* current = node;

    while (current->left != NULL)
        current = current->left;

    return current;
}


AVLNode* deletePatient(AVLNode* root, int id)
{
    if (root == NULL)
        return NULL;

    if (id < root->patient.id)
    {
        root->left = deletePatient(root->left, id);
    }

    else if (id > root->patient.id)
    {
        root->right = deletePatient(root->right, id);
    }

    else
    {
        // Tek cocuklu veya cocuksuz dugum
        if (root->left == NULL || root->right == NULL)
        {
            AVLNode* child;

            if (root->left != NULL)
                child = root->left;
            else
                child = root->right;

            free(root);

            return child;
        }

        // Iki cocuklu dugum
        AVLNode* temp = minValueNode(root->right);

        root->patient = temp->patient;

        root->right = deletePatient(
            root->right,
            temp->patient.id
        );
    }

    root->height = 1 + max(
        getHeight(root->left),
        getHeight(root->right)
    );

    int balance = getBalance(root);

    // LL
    if (balance > 1 && getBalance(root->left) >= 0)
        return rightRotate(root);

    // LR
    if (balance > 1 && getBalance(root->left) < 0)
    {
        root->left = leftRotate(root->left);
        return rightRotate(root);
    }

    // RR
    if (balance < -1 && getBalance(root->right) <= 0)
        return leftRotate(root);

    // RL
    if (balance < -1 && getBalance(root->right) > 0)
    {
        root->right = rightRotate(root->right);
        return leftRotate(root);
    }

    return root;
}
void inorderTraversal(AVLNode* root)
{
    if (root == NULL)
        return;

    inorderTraversal(root->left);

    printf(
        "ID: %d | Ad: %s %s | Yas: %d | Hastalik: %s\n",
        root->patient.id,
        root->patient.name,
        root->patient.surname,
        root->patient.age,
        root->patient.disease
    );

    inorderTraversal(root->right);
}


void printTree(AVLNode* root, int level)
{
    if (root == NULL)
        return;

    printTree(root->right, level + 1);

    for (int i = 0; i < level; i++)
        printf("        ");

    printf(
        "%d (H:%d, B:%d)\n",
        root->patient.id,
        root->height,
        getBalance(root)
    );

    printTree(root->left, level + 1);
}
int countPatients(AVLNode* root)
{
    if (root == NULL)
        return 0;

    return 1
         + countPatients(root->left)
         + countPatients(root->right);
}


void freeTree(AVLNode* root)
{
    if (root == NULL)
        return;

    freeTree(root->left);
    freeTree(root->right);

    free(root);
}
void treeToArray(
    AVLNode* root,
    Patient arr[],
    int* index
)
{
    if (root == NULL)
        return;

    treeToArray(root->left, arr, index);

    arr[*index] = root->patient;

    (*index)++;

    treeToArray(root->right, arr, index);
}