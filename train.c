#include "train.h"

void nn_backpropagation(NeuralNetwork* nn, double* expected_outputs, double learning_rate) {
    int last_layer_index = nn->num_layers - 1;
    Layer* output_layer = &nn->layers[last_layer_index];

    // 1. Calcula o erro (delta) na camada de SAÍDA
    for (int j = 0; j < output_layer->num_neurons; j++) {
        double output = output_layer->neurons[j].value;
        double error = expected_outputs[j] - output;
        
        output_layer->neurons[j].error = error * d_sigmoid(output);
    }

    // 2. Propaga o erro (delta) de trás para frente para as camadas OCULTAS
    for (int i = last_layer_index - 1; i > 0; i--) {
        Layer* hidden_layer = &nn->layers[i];
        Layer* next_layer = &nn->layers[i + 1];

        for (int j = 0; j < hidden_layer->num_neurons; j++) {
            double sum_error = 0.0;
            
            for (int k = 0; k < next_layer->num_neurons; k++) {
                sum_error += next_layer->neurons[k].error * next_layer->weights[k][j];
            }
            
            double output = hidden_layer->neurons[j].value;
            hidden_layer->neurons[j].error = sum_error * d_sigmoid(output);
        }
    }

    // 3. Atualiza os pesos e os bias (Gradiente Descendente)
    for (int i = 1; i < nn->num_layers; i++) {
        Layer* current_layer = &nn->layers[i];
        Layer* prev_layer = &nn->layers[i - 1];

        for (int j = 0; j < current_layer->num_neurons; j++) {
            current_layer->neurons[j].bias += learning_rate * current_layer->neurons[j].error;
            
            for (int k = 0; k < prev_layer->num_neurons; k++) {
                double delta_weight = learning_rate * current_layer->neurons[j].error * prev_layer->neurons[k].value;
                // Regularização L2 (Weight Decay) para evitar que a rede sature e morra
                current_layer->weights[j][k] = current_layer->weights[j][k] * 0.9999;
                current_layer->weights[j][k] += delta_weight;
            }
        }
    }
}
