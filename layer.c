#include "layer.h"
#include <stdlib.h>

void layer_init(Layer* layer, int n_neurons, int n_neurons_prev) {
    layer->num_neurons = n_neurons;
    
    // Aloca os neuronios para esta camada
    layer->neurons = (Neuron*)malloc(n_neurons * sizeof(Neuron));

    // Se n_neurons_prev > 0, significa que não é a camada de entrada, então tem pesos
    if (n_neurons_prev > 0) {
        layer->weights = (double**)malloc(n_neurons * sizeof(double*));
        
        for (int j = 0; j < n_neurons; j++) {
            layer->weights[j] = (double*)malloc(n_neurons_prev * sizeof(double));
            
            // Inicializa os pesos e o bias aleatoriamente
            layer->neurons[j].bias = random_weight();
            for (int k = 0; k < n_neurons_prev; k++) {
                layer->weights[j][k] = random_weight();
            }
        }
    } else {
        // Camada de entrada
        layer->weights = NULL;
        for (int j = 0; j < n_neurons; j++) {
            layer->neurons[j].bias = 0.0;
        }
    }
}

void layer_free(Layer* layer, int n_neurons_prev) {
    if (n_neurons_prev > 0 && layer->weights != NULL) {
        for (int j = 0; j < layer->num_neurons; j++) {
            free(layer->weights[j]);
        }
        free(layer->weights);
    }
    if (layer->neurons != NULL) {
        free(layer->neurons);
    }
}
