#ifndef AVL_H
#define AVL_H

#include "patient.h"

typedef struct AVLNode
{
    Patient patient;

    int height;

    struct AVLNode* left;
    struct AVLNode* right;

} AVLNode;


// Yardimci fonksiyonlar

AVLNode* createNode(Patient patient);

int getHeight(AVLNode* node);

int getBalance(AVLNode* node);

int max(int a, int b);


// Rotasyon fonksiyonlari

AVLNode* rightRotate(AVLNode* node);

AVLNode* leftRotate(AVLNode* node);


// Hasta islemleri

AVLNode* insertPatient(AVLNode* root, Patient patient);

AVLNode* searchPatient(AVLNode* root, int id);

AVLNode* deletePatient(AVLNode* root, int id);

int updatePatient(AVLNode* root, Patient patient);


// Listeleme ve bellek yonetimi

void inorderTraversal(AVLNode* root);

void printTree(AVLNode* root, int level);

int countPatients(AVLNode* root);

void freeTree(AVLNode* root);

void treeToArray(
    AVLNode* root,
    Patient arr[],
    int* index
);
#endif