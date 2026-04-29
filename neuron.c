#include "neuron.h"
#include <stdlib.h>
#include <math.h>

// Função Auxiliar: Gera um número aleatório entre -1 e 1
double random_weight() {
    return (((double)rand() / (double)RAND_MAX) * 2.0 - 1.0) * 0.5;
}

// Função de Ativação Sigmoide
double sigmoid(double x) {
    return 1.0 / (1.0 + exp(-x));
}

// Derivada da Sigmoide (assumindo que y = sigmoid(x))
double d_sigmoid(double y) {
    return y * (1.0 - y);
}
