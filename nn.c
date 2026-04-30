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

NeuralNetwork* nn_clone(NeuralNetwork* source) {
    NeuralNetwork* clone = nn_create(source->num_layers, source->architecture);
    nn_copy_weights(clone, source);
    return clone;
}

void nn_copy_weights(NeuralNetwork* dest, NeuralNetwork* source) {
    for (int i = 1; i < source->num_layers; i++) {
        Layer* source_layer = &source->layers[i];
        Layer* dest_layer = &dest->layers[i];
        int prev_count = source->layers[i - 1].num_neurons;

        for (int j = 0; j < source_layer->num_neurons; j++) {
            dest_layer->neurons[j].bias = source_layer->neurons[j].bias;

            for (int k = 0; k < prev_count; k++) {
                dest_layer->weights[j][k] = source_layer->weights[j][k];
            }
        }
    }
}

void nn_crossover(NeuralNetwork* child, NeuralNetwork* parent_a, NeuralNetwork* parent_b) {
    for (int i = 1; i < child->num_layers; i++) {
        Layer* child_layer = &child->layers[i];
        Layer* layer_a = &parent_a->layers[i];
        Layer* layer_b = &parent_b->layers[i];
        int prev_count = child->layers[i - 1].num_neurons;

        for (int j = 0; j < child_layer->num_neurons; j++) {
            child_layer->neurons[j].bias = (rand() % 2 == 0) ? layer_a->neurons[j].bias : layer_b->neurons[j].bias;

            for (int k = 0; k < prev_count; k++) {
                child_layer->weights[j][k] = (rand() % 2 == 0) ? layer_a->weights[j][k] : layer_b->weights[j][k];
            }
        }
    }
}

void nn_mutate(NeuralNetwork* nn, double mutation_rate, double strength) {
    for (int i = 1; i < nn->num_layers; i++) {
        Layer* layer = &nn->layers[i];
        int prev_count = nn->layers[i - 1].num_neurons;

        for (int j = 0; j < layer->num_neurons; j++) {
            if (((double)rand() / (double)RAND_MAX) < mutation_rate) {
                layer->neurons[j].bias += random_weight() * strength;
            }

            for (int k = 0; k < prev_count; k++) {
                if (((double)rand() / (double)RAND_MAX) < mutation_rate) {
                    layer->weights[j][k] += random_weight() * strength;
                }
            }
        }
    }
}
