#ifndef NEURON_H
#define NEURON_H

// Estrutura para representar um Neuronio
typedef struct {
    double value;   // Valor de ativacao
    double error;   // Erro (delta) calculado no backpropagation
    double bias;    // Viés (bias) do neuronio
} Neuron;

// Funções utilitárias matemáticas para o neurônio
double random_weight();
double sigmoid(double x);
double d_sigmoid(double y);

#endif // NEURON_H
