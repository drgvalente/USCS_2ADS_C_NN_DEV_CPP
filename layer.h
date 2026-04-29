#ifndef LAYER_H
#define LAYER_H

#include "neuron.h"

// Estrutura para representar uma Camada (Layer)
typedef struct {
    int num_neurons;
    Neuron* neurons;   // Array dinamico de neuronios (malloc)
    double** weights;  // Matriz de pesos: weights[neuronio_atual][neuronio_anterior]
} Layer;

// Funções de gerenciamento de Camadas
void layer_init(Layer* layer, int n_neurons, int n_neurons_prev);
void layer_free(Layer* layer, int n_neurons_prev);

#endif // LAYER_H
