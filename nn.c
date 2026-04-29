#include "nn.h"
#include <stdlib.h>

NeuralNetwork* nn_create(int num_layers, int* architecture) {
    NeuralNetwork* nn = (NeuralNetwork*)malloc(sizeof(NeuralNetwork));
    nn->num_layers = num_layers;
    
    // Aloca array para guardar a arquitetura
    nn->architecture = (int*)malloc(num_layers * sizeof(int));
    for (int i = 0; i < num_layers; i++) {
        nn->architecture[i] = architecture[i];
    }

    // Aloca as camadas
    nn->layers = (Layer*)malloc(num_layers * sizeof(Layer));

    for (int i = 0; i < num_layers; i++) {
        int n_neurons = architecture[i];
        int n_neurons_prev = (i == 0) ? 0 : architecture[i - 1];
        
        layer_init(&nn->layers[i], n_neurons, n_neurons_prev);
    }

    return nn;
}

void nn_free(NeuralNetwork* nn) {
    if (!nn) return;

    for (int i = 0; i < nn->num_layers; i++) {
        int n_neurons_prev = (i == 0) ? 0 : nn->architecture[i - 1];
        layer_free(&nn->layers[i], n_neurons_prev);
    }
    
    free(nn->layers);
    free(nn->architecture);
    free(nn);
}

void nn_feedforward(NeuralNetwork* nn, double* inputs) {
    // Preenche a camada de entrada
    for (int i = 0; i < nn->architecture[0]; i++) {
        nn->layers[0].neurons[i].value = inputs[i];
    }

    // Calcula as proximas camadas
    for (int i = 1; i < nn->num_layers; i++) {
        for (int j = 0; j < nn->layers[i].num_neurons; j++) {
            double sum = nn->layers[i].neurons[j].bias;
            
            for (int k = 0; k < nn->layers[i - 1].num_neurons; k++) {
                sum += nn->layers[i - 1].neurons[k].value * nn->layers[i].weights[j][k];
            }
            
            nn->layers[i].neurons[j].value = sigmoid(sum);
        }
    }
}
