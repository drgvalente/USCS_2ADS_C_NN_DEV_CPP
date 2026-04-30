#ifndef GENETIC_H
#define GENETIC_H

#include "nn.h"
#include "sim.h"
#include <stdbool.h>

#define GENETIC_MIN_POPULATION 20
#define GENETIC_MAX_POPULATION 50
#define GENETIC_DEFAULT_POPULATION 30
#define GENETIC_MAX_FOODS_TRACKED 64
#define GENETIC_MAX_FRAMES 1800

typedef struct {
    Robot robot;
    NeuralNetwork* brain;
    int foods_collected;
    int dangers_hit;
    int frames_alive;
    double fitness;
    bool alive;
    bool collected_foods[GENETIC_MAX_FOODS_TRACKED];
} Agent;

typedef struct {
    Agent* agents;
    int size;
    int generation;
    int frame;
    int alive_count;
    int best_index;
    double best_fitness;
    double average_fitness;
    int best_foods;
    int architecture_size;
    int* architecture;
} GeneticPopulation;

GeneticPopulation* genetic_create(int size, int architecture_size, int* architecture);
void genetic_free(GeneticPopulation* population);
void genetic_resize(GeneticPopulation** population, int new_size);
void genetic_update(GeneticPopulation* population, EntityList* foods, EntityList* dangers, float base_speed, int area_width, int area_height);
Agent* genetic_best_agent(GeneticPopulation* population);

#endif
