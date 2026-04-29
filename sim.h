#ifndef SIM_H
#define SIM_H

#include <stdbool.h>

// Estrutura para Posição 2D
typedef struct {
    float x;
    float y;
} Vector2D;

// Entidade generica para usar em Listas Ligadas (Comidas e Perigos)
typedef struct NodeEntity {
    Vector2D position;
    struct NodeEntity* next;
} NodeEntity;

// Lista Ligada para Comidas e Perigos
typedef struct {
    NodeEntity* head;
    int count;
} EntityList;

// Fila (Queue) para o rastro do robô (usada como um buffer circular com array alocado dinamicamente)
typedef struct {
    Vector2D* positions; // Array alocado via malloc
    int capacity;
    int head; // indice de remocao
    int tail; // indice de insercao
    int count;
} TrailQueue;

// Estrutura do Robô
typedef struct {
    Vector2D position;
    Vector2D velocity;
    float radius;
    float angle;
} Robot;

// Pilha (Stack) para salvar pontos de interesse ou operacoes de "Undo"
// Vamos usar para salvar posições anteriores do robô ou estados
typedef struct StackNode {
    Vector2D data;
    struct StackNode* next;
} StackNode;

typedef struct {
    StackNode* top;
    int count;
} PositionStack;

// ==========================================
// Funcoes de Gerenciamento das Estruturas
// ==========================================

// Lista Ligada
EntityList* create_entity_list();
void list_add(EntityList* list, float x, float y);
void list_remove_node(EntityList* list, NodeEntity* node_to_remove);
void list_free(EntityList* list);
NodeEntity* list_get_closest(EntityList* list, Vector2D pos);
int list_get_closest_k(EntityList* list, Vector2D pos, int k, NodeEntity** out_array);

// Fila Circular (Rastro)
TrailQueue* create_queue(int capacity);
void enqueue(TrailQueue* q, float x, float y);
void free_queue(TrailQueue* q);

// Pilha
PositionStack* create_stack();
void push(PositionStack* s, float x, float y);
Vector2D pop(PositionStack* s);
bool is_stack_empty(PositionStack* s);
void free_stack(PositionStack* s);

#endif // SIM_H
