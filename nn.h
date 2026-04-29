#ifndef NN_H
#define NN_H

#include "layer.h"

// Estrutura para representar a Rede Neural inteira
typedef struct {
    int num_layers;
    Layer* layers;     // Array dinamico de camadas
    int* architecture; // Ex: [4, 8, 8, 2]
} NeuralNetwork;

// Funções principais
NeuralNetwork* nn_create(int num_layers, int* architecture);
void nn_free(NeuralNetwork* nn);
void nn_feedforward(NeuralNetwork* nn, double* inputs);

#endif // NN_H
