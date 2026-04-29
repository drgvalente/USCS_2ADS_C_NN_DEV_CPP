#include "sim.h"
#include <stdlib.h>
#include <math.h>

// ==========================================
// Lista Ligada (Comidas e Perigos)
// ==========================================

EntityList* create_entity_list() {
    EntityList* list = (EntityList*)malloc(sizeof(EntityList));
    list->head = NULL;
    list->count = 0;
    return list;
}

void list_add(EntityList* list, float x, float y) {
    // Aloca um novo nó
    NodeEntity* new_node = (NodeEntity*)malloc(sizeof(NodeEntity));
    new_node->position.x = x;
    new_node->position.y = y;
    
    // Insere no início da lista
    new_node->next = list->head;
    list->head = new_node;
    list->count++;
}

void list_remove_node(EntityList* list, NodeEntity* node_to_remove) {
    if (list->head == NULL || node_to_remove == NULL) return;

    // Se for o primeiro
    if (list->head == node_to_remove) {
        list->head = node_to_remove->next;
        free(node_to_remove);
        list->count--;
        return;
    }

    // Busca o anterior
    NodeEntity* current = list->head;
    while (current->next != NULL && current->next != node_to_remove) {
        current = current->next;
    }

    if (current->next == node_to_remove) {
        current->next = node_to_remove->next;
        free(node_to_remove);
        list->count--;
    }
}

void list_free(EntityList* list) {
    if (list == NULL) return;
    NodeEntity* current = list->head;
    while (current != NULL) {
        NodeEntity* next = current->next;
        free(current);
        current = next;
    }
    free(list);
}

// Retorna a entidade mais próxima de pos
NodeEntity* list_get_closest(EntityList* list, Vector2D pos) {
    if (list == NULL || list->head == NULL) return NULL;

    NodeEntity* closest = NULL;
    float min_dist_sq = -1;

    NodeEntity* current = list->head;
    while (current != NULL) {
        float dx = current->position.x - pos.x;
        float dy = current->position.y - pos.y;
        float dist_sq = dx * dx + dy * dy;

        if (min_dist_sq < 0 || dist_sq < min_dist_sq) {
            min_dist_sq = dist_sq;
            closest = current;
        }
        current = current->next;
    }

    return closest;
}

// Retorna os K nós mais próximos de pos em um array. Retorna a quantidade de nós encontrados.
int list_get_closest_k(EntityList* list, Vector2D pos, int k, NodeEntity** out_array) {
    if (list == NULL || list->head == NULL || k <= 0) return 0;

    NodeEntity* temp_nodes[200];
    float dists[200];
    int count = 0;

    NodeEntity* current = list->head;
    while (current != NULL && count < 200) {
        float dx = current->position.x - pos.x;
        float dy = current->position.y - pos.y;
        temp_nodes[count] = current;
        dists[count] = dx * dx + dy * dy;
        count++;
        current = current->next;
    }

    // Ordena pelo mais próximo (Bubble Sort simples, ótimo para ensinar algoritmos)
    for (int i = 0; i < count - 1; i++) {
        for (int j = 0; j < count - i - 1; j++) {
            if (dists[j] > dists[j + 1]) {
                float temp_d = dists[j]; dists[j] = dists[j + 1]; dists[j + 1] = temp_d;
                NodeEntity* temp_n = temp_nodes[j]; temp_nodes[j] = temp_nodes[j + 1]; temp_nodes[j + 1] = temp_n;
            }
        }
    }

    int return_count = (count < k) ? count : k;
    for (int i = 0; i < return_count; i++) {
        out_array[i] = temp_nodes[i];
    }
    return return_count;
}

// ==========================================
// Fila Circular (Rastro do Robô)
// ==========================================

TrailQueue* create_queue(int capacity) {
    TrailQueue* q = (TrailQueue*)malloc(sizeof(TrailQueue));
    q->positions = (Vector2D*)malloc(capacity * sizeof(Vector2D));
    q->capacity = capacity;
    q->head = 0;
    q->tail = 0;
    q->count = 0;
    return q;
}

void enqueue(TrailQueue* q, float x, float y) {
    if (q->count == q->capacity) {
        // Se esta cheio, avança o head (sobrescreve o mais antigo)
        q->head = (q->head + 1) % q->capacity;
        q->count--;
    }
    
    q->positions[q->tail].x = x;
    q->positions[q->tail].y = y;
    q->tail = (q->tail + 1) % q->capacity;
    q->count++;
}

void free_queue(TrailQueue* q) {
    if (q) {
        free(q->positions);
        free(q);
    }
}

// ==========================================
// Pilha (Stack de histórico)
// ==========================================

PositionStack* create_stack() {
    PositionStack* s = (PositionStack*)malloc(sizeof(PositionStack));
    s->top = NULL;
    s->count = 0;
    return s;
}

void push(PositionStack* s, float x, float y) {
    StackNode* new_node = (StackNode*)malloc(sizeof(StackNode));
    new_node->data.x = x;
    new_node->data.y = y;
    new_node->next = s->top;
    s->top = new_node;
    s->count++;
}

Vector2D pop(PositionStack* s) {
    Vector2D zero = {0, 0};
    if (is_stack_empty(s)) return zero;

    StackNode* top_node = s->top;
    Vector2D data = top_node->data;
    
    s->top = top_node->next;
    free(top_node);
    s->count--;
    
    return data;
}

bool is_stack_empty(PositionStack* s) {
    return s->count == 0;
}

void free_stack(PositionStack* s) {
    if (!s) return;
    while (!is_stack_empty(s)) {
        pop(s);
    }
    free(s);
}
