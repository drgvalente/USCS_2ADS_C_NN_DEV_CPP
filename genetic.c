#include "genetic.h"
#include "teacher.h"
#include "include/raylib.h"
#include <math.h>
#include <stdlib.h>

static int clamp_int(int value, int min, int max) {
    if (value < min) return min;
    if (value > max) return max;
    return value;
}

static void reset_agent(Agent* agent, int area_width, int area_height) {
    agent->robot.position = (Vector2D){ area_width / 2.0f, area_height / 2.0f };
    agent->robot.velocity = (Vector2D){ 0, 0 };
    agent->robot.angle = ((float)rand() / (float)RAND_MAX) * 2.0f * PI - PI;
    agent->robot.radius = 8.0f;
    agent->foods_collected = 0;
    agent->dangers_hit = 0;
    agent->frames_alive = 0;
    agent->fitness = 0.0;
    agent->alive = true;

    for (int i = 0; i < GENETIC_MAX_FOODS_TRACKED; i++) {
        agent->collected_foods[i] = false;
    }
}

static void update_fitness(Agent* agent) {
    agent->fitness = agent->frames_alive + agent->foods_collected * 1000.0 - agent->dangers_hit * 800.0;
}

static void relocate_food(NodeEntity* food, int area_width, int area_height) {
    food->position.x = (float)GetRandomValue(50, area_width - 50);
    food->position.y = (float)GetRandomValue(50, area_height - 50);
}

static void apply_inertia_movement(Robot* robot, double out_x, double out_y, float max_speed) {
    float acceleration = 0.35f;
    float friction = 0.96f;
    float ax = ((float)out_x * 2.0f - 1.0f) * acceleration;
    float ay = ((float)out_y * 2.0f - 1.0f) * acceleration;

    robot->velocity.x = (robot->velocity.x + ax) * friction;
    robot->velocity.y = (robot->velocity.y + ay) * friction;

    float speed = sqrt(robot->velocity.x * robot->velocity.x + robot->velocity.y * robot->velocity.y);
    if (speed > max_speed) {
        robot->velocity.x = (robot->velocity.x / speed) * max_speed;
        robot->velocity.y = (robot->velocity.y / speed) * max_speed;
        speed = max_speed;
    }

    if (speed > 0.05f) {
        robot->angle = atan2(robot->velocity.y, robot->velocity.x);
    }
}

static void update_ranking(GeneticPopulation* population) {
    double total = 0.0;
    population->best_index = 0;
    population->best_fitness = -1000000000.0;
    population->best_foods = 0;
    population->alive_count = 0;

    for (int i = 0; i < population->size; i++) {
        update_fitness(&population->agents[i]);
        total += population->agents[i].fitness;

        if (population->agents[i].alive) {
            population->alive_count++;
        }

        if (population->agents[i].fitness > population->best_fitness) {
            population->best_index = i;
            population->best_fitness = population->agents[i].fitness;
            population->best_foods = population->agents[i].foods_collected;
        }
    }

    population->average_fitness = total / population->size;
}

static void sort_agents_by_fitness(GeneticPopulation* population) {
    for (int i = 0; i < population->size - 1; i++) {
        for (int j = 0; j < population->size - i - 1; j++) {
            if (population->agents[j].fitness < population->agents[j + 1].fitness) {
                Agent temp = population->agents[j];
                population->agents[j] = population->agents[j + 1];
                population->agents[j + 1] = temp;
            }
        }
    }
}

static void evolve_population(GeneticPopulation* population, int area_width, int area_height) {
    update_ranking(population);
    sort_agents_by_fitness(population);

    int survivors = population->size / 2;

    for (int i = survivors; i < population->size; i++) {
        int parent_a = rand() % survivors;
        int parent_b = rand() % survivors;

        nn_crossover(population->agents[i].brain, population->agents[parent_a].brain, population->agents[parent_b].brain);
        nn_mutate(population->agents[i].brain, 0.08, 0.35);
    }

    for (int i = 0; i < population->size; i++) {
        reset_agent(&population->agents[i], area_width, area_height);
    }

    population->generation++;
    population->frame = 0;
    update_ranking(population);
}

GeneticPopulation* genetic_create(int size, int architecture_size, int* architecture) {
    size = clamp_int(size, GENETIC_MIN_POPULATION, GENETIC_MAX_POPULATION);

    GeneticPopulation* population = (GeneticPopulation*)malloc(sizeof(GeneticPopulation));
    population->agents = (Agent*)malloc(size * sizeof(Agent));
    population->size = size;
    population->generation = 1;
    population->frame = 0;
    population->alive_count = size;
    population->best_index = 0;
    population->best_fitness = 0.0;
    population->average_fitness = 0.0;
    population->best_foods = 0;
    population->architecture_size = architecture_size;
    population->architecture = (int*)malloc(architecture_size * sizeof(int));

    for (int i = 0; i < architecture_size; i++) {
        population->architecture[i] = architecture[i];
    }

    for (int i = 0; i < size; i++) {
        population->agents[i].brain = nn_create(architecture_size, architecture);
        reset_agent(&population->agents[i], 750, 700);
    }

    return population;
}

void genetic_free(GeneticPopulation* population) {
    if (!population) return;

    for (int i = 0; i < population->size; i++) {
        nn_free(population->agents[i].brain);
    }

    free(population->agents);
    free(population->architecture);
    free(population);
}

void genetic_resize(GeneticPopulation** population, int new_size) {
    if (!population || !*population) return;

    new_size = clamp_int(new_size, GENETIC_MIN_POPULATION, GENETIC_MAX_POPULATION);
    GeneticPopulation* old_population = *population;
    GeneticPopulation* new_population = genetic_create(new_size, old_population->architecture_size, old_population->architecture);

    int copy_count = old_population->size < new_population->size ? old_population->size : new_population->size;
    for (int i = 0; i < copy_count; i++) {
        nn_copy_weights(new_population->agents[i].brain, old_population->agents[i].brain);
    }

    genetic_free(old_population);
    *population = new_population;
}

void genetic_update(GeneticPopulation* population, EntityList* foods, EntityList* dangers, float base_speed, int area_width, int area_height) {
    if (!population || !foods || !dangers) return;

    population->frame++;

    for (int i = 0; i < population->size; i++) {
        Agent* agent = &population->agents[i];
        if (!agent->alive) continue;

        NodeEntity* closest_food = list_get_closest(foods, agent->robot.position);
        NodeEntity* closest_danger = list_get_closest(dangers, agent->robot.position);
        double inputs[TEACHER_INPUTS];

        teacher_build_inputs(&agent->robot, closest_food, closest_danger, inputs);
        nn_feedforward(agent->brain, inputs);

        int out_layer = agent->brain->num_layers - 1;
        double out_x = agent->brain->layers[out_layer].neurons[0].value;
        double out_y = agent->brain->layers[out_layer].neurons[1].value;

        apply_inertia_movement(&agent->robot, out_x, out_y, base_speed);
        agent->robot.position.x += agent->robot.velocity.x;
        agent->robot.position.y += agent->robot.velocity.y;
        agent->frames_alive++;

        if (agent->robot.position.x < agent->robot.radius ||
            agent->robot.position.x > area_width - agent->robot.radius ||
            agent->robot.position.y < agent->robot.radius ||
            agent->robot.position.y > area_height - agent->robot.radius) {
            agent->alive = false;
            agent->dangers_hit++;
            continue;
        }

        for (NodeEntity* food = foods->head; food != NULL; food = food->next) {
            float dx = food->position.x - agent->robot.position.x;
            float dy = food->position.y - agent->robot.position.y;
            if (sqrt(dx * dx + dy * dy) < agent->robot.radius + 10.0f) {
                agent->foods_collected++;
                relocate_food(food, area_width, area_height);
            }
        }

        for (NodeEntity* danger = dangers->head; danger != NULL; danger = danger->next) {
            float dx = danger->position.x - agent->robot.position.x;
            float dy = danger->position.y - agent->robot.position.y;
            if (sqrt(dx * dx + dy * dy) < agent->robot.radius + 12.0f) {
                agent->alive = false;
                agent->dangers_hit++;
                break;
            }
        }
    }

    update_ranking(population);

    if (population->alive_count == 0 || population->frame >= GENETIC_MAX_FRAMES) {
        evolve_population(population, area_width, area_height);
    }
}

Agent* genetic_best_agent(GeneticPopulation* population) {
    if (!population || population->size == 0) return NULL;
    return &population->agents[population->best_index];
}
