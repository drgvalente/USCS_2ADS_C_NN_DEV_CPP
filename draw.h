#ifndef DRAW_H
#define DRAW_H

#include "sim.h"
#include "nn.h"
#include "genetic.h"

#define LEARNING_BACKPROP 0
#define LEARNING_GENETIC 1

void draw_trail(TrailQueue* trail);
void draw_dynamites(EntityList* dangers);
void draw_apples(EntityList* foods);
void draw_robot(Robot* robot, NodeEntity** closest_foods, int foods_count, NodeEntity** closest_dangers, int dangers_count);
void draw_genetic_agents(GeneticPopulation* population);

// Estrutura para retornar ações da Interface
typedef struct {
    bool input_minus;
    bool input_plus;
    bool layer_minus;
    bool layer_plus;
    bool neuron_minus;
    bool neuron_plus;
    bool speed_minus;
    bool speed_plus;
    bool lr_minus;
    bool lr_plus;
    bool population_minus;
    bool population_plus;
    bool mode_backprop;
    bool mode_genetic;
    bool restart;
} UI_Clicks;

// Função para desenhar toda a Interface de Usuário
UI_Clicks draw_ui(int sim_area_width, int screen_width, int screen_height, int learning_mode, int epochs, double current_error, EntityList* foods, EntityList* dangers, NeuralNetwork* nn, GeneticPopulation* population, int target_inputs, int target_layers, int target_neurons, int target_population, float target_speed, float target_lr);

#endif // DRAW_H
