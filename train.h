#ifndef TRAIN_H
#define TRAIN_H

#include "nn.h"

void nn_backpropagation(NeuralNetwork* nn, double* expected_outputs, double learning_rate);

#endif // TRAIN_H
