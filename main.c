#include "include/raylib.h"
#include "nn.h"
#include "train.h"
#include "sim.h"
#include "draw.h"
#include "teacher.h"
#include "genetic.h"
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <time.h>

#define SCREEN_WIDTH 1000
#define SCREEN_HEIGHT 700
#define SIM_AREA_WIDTH 750

// Variáveis Globais
Robot robot;
EntityList* foods;
EntityList* dangers;
TrailQueue* trail;
PositionStack* undo_stack;
NeuralNetwork* nn;
GeneticPopulation* population;
int epochs_trained = 0;
double current_error = 0.0;
int frames_since_start = 0;
int learning_mode = LEARNING_BACKPROP;

// Estado da UI
int target_inputs = 4; // Múltiplos de 4
int target_layers = 2;
int target_neurons = 8;
int target_population = GENETIC_DEFAULT_POPULATION;
float target_speed = 4.0f;
float target_lr = 0.005f;

// Inicialização
void InitSimulation() {
    srand((unsigned int)time(NULL));
    target_inputs = TEACHER_INPUTS;
    target_lr = 0.020f;

    robot.position = (Vector2D){ SIM_AREA_WIDTH / 2, SCREEN_HEIGHT / 2 };
    robot.velocity = (Vector2D){ 0, 0 };
    robot.angle = 0.0f;
    robot.radius = 15.0f;

    foods = create_entity_list();
    dangers = create_entity_list();
    trail = create_queue(100);
    undo_stack = create_stack();

    int architecture[] = {TEACHER_INPUTS, 8, 8, TEACHER_OUTPUTS};
    nn = nn_create(4, architecture);
    population = genetic_create(target_population, 4, architecture);
}

// Limpeza
void CloseSimulation() {
    list_free(foods);
    list_free(dangers);
    free_queue(trail);
    free_stack(undo_stack);
    nn_free(nn);
    genetic_free(population);
}

// Normaliza diferenca de angulo para o intervalo [-PI, PI]
float normalize_angle(float angle) {
    while (angle > PI) angle -= 2.0f * PI;
    while (angle < -PI) angle += 2.0f * PI;
    return angle;
}

static float random_float(float min, float max) {
    return min + ((float)rand() / (float)RAND_MAX) * (max - min);
}

static void apply_inertia_movement(Robot* bot, double out_x, double out_y, float max_speed) {
    float acceleration = 0.35f;
    float friction = 0.96f;
    float ax = ((float)out_x * 2.0f - 1.0f) * acceleration;
    float ay = ((float)out_y * 2.0f - 1.0f) * acceleration;

    bot->velocity.x = (bot->velocity.x + ax) * friction;
    bot->velocity.y = (bot->velocity.y + ay) * friction;

    float speed = sqrt(bot->velocity.x * bot->velocity.x + bot->velocity.y * bot->velocity.y);
    if (speed > max_speed) {
        bot->velocity.x = (bot->velocity.x / speed) * max_speed;
        bot->velocity.y = (bot->velocity.y / speed) * max_speed;
        speed = max_speed;
    }

    if (speed > 0.05f) {
        bot->angle = atan2(bot->velocity.y, bot->velocity.x);
    }
}

void TrainNetworkOffline(int samples) {
    for (int i = 0; i < samples; i++) {
        Robot sample_robot;
        NodeEntity sample_food;
        NodeEntity sample_danger;
        double inputs[TEACHER_INPUTS];
        double expected[TEACHER_OUTPUTS];

        sample_robot.position.x = random_float(30.0f, SIM_AREA_WIDTH - 30.0f);
        sample_robot.position.y = random_float(30.0f, SCREEN_HEIGHT - 30.0f);
        sample_robot.angle = random_float(-PI, PI);
        sample_robot.radius = robot.radius;
        sample_robot.velocity = (Vector2D){0, 0};

        sample_food.position.x = random_float(40.0f, SIM_AREA_WIDTH - 40.0f);
        sample_food.position.y = random_float(40.0f, SCREEN_HEIGHT - 40.0f);
        sample_food.next = NULL;

        sample_danger.position.x = random_float(40.0f, SIM_AREA_WIDTH - 40.0f);
        sample_danger.position.y = random_float(40.0f, SCREEN_HEIGHT - 40.0f);
        sample_danger.next = NULL;

        teacher_build_inputs(&sample_robot, &sample_food, &sample_danger, inputs);
        teacher_calculate_expected(&sample_robot, &sample_food, &sample_danger, SIM_AREA_WIDTH, SCREEN_HEIGHT, expected);

        nn_feedforward(nn, inputs);

        int output_layer_index = nn->num_layers - 1;
        Layer* output_layer = &nn->layers[output_layer_index];
        double sample_error = 0.0;

        for (int j = 0; j < TEACHER_OUTPUTS; j++) {
            double diff = expected[j] - output_layer->neurons[j].value;
            sample_error += diff * diff;
        }

        current_error = sample_error / TEACHER_OUTPUTS;
        nn_backpropagation(nn, expected, target_lr);
        epochs_trained++;
    }
}

// Atualiza a Lógica do Robô
void UpdateRobot() {
    frames_since_start++;

    NodeEntity* closest_food = list_get_closest(foods, robot.position);
    NodeEntity* closest_danger = list_get_closest(dangers, robot.position);

    if (closest_food && closest_danger) {
        double inputs[TEACHER_INPUTS];
        double expected[TEACHER_OUTPUTS];

        teacher_build_inputs(&robot, closest_food, closest_danger, inputs);
        teacher_calculate_expected(&robot, closest_food, closest_danger, SIM_AREA_WIDTH, SCREEN_HEIGHT, expected);
        nn_feedforward(nn, inputs);

        int out_layer = nn->num_layers - 1;
        double out_x = nn->layers[out_layer].neurons[0].value;
        double out_y = nn->layers[out_layer].neurons[1].value;

        apply_inertia_movement(&robot, out_x, out_y, target_speed);

        current_error = (pow(expected[0] - out_x, 2) + pow(expected[1] - out_y, 2)) / 2.0;
    } else {
        robot.velocity.x = 0;
        robot.velocity.y = 0;
    }

    robot.position.x += robot.velocity.x;
    robot.position.y += robot.velocity.y;

    if (robot.position.x < robot.radius) robot.position.x = robot.radius;
    if (robot.position.x > SIM_AREA_WIDTH - robot.radius) robot.position.x = SIM_AREA_WIDTH - robot.radius;
    if (robot.position.y < robot.radius) robot.position.y = robot.radius;
    if (robot.position.y > SCREEN_HEIGHT - robot.radius) robot.position.y = SCREEN_HEIGHT - robot.radius;

    static int frame_count = 0;
    if (frame_count++ % 5 == 0 && (robot.velocity.x != 0 || robot.velocity.y != 0)) {
        enqueue(trail, robot.position.x, robot.position.y);
    }

    NodeEntity* current_food = foods->head;
    while (current_food != NULL) {
        float dx = current_food->position.x - robot.position.x;
        float dy = current_food->position.y - robot.position.y;
        if (sqrt(dx * dx + dy * dy) < robot.radius + 10.0f) {
            NodeEntity* next = current_food->next;
            list_remove_node(foods, current_food);
            list_add(foods, GetRandomValue(50, SIM_AREA_WIDTH - 50), GetRandomValue(50, SCREEN_HEIGHT - 50));
            current_food = next;
        } else {
            current_food = current_food->next;
        }
    }

    NodeEntity* current_danger = dangers->head;
    while (current_danger != NULL) {
        float dx = current_danger->position.x - robot.position.x;
        float dy = current_danger->position.y - robot.position.y;
        if (sqrt(dx * dx + dy * dy) < robot.radius + 12.0f) {
            NodeEntity* next = current_danger->next;
            list_remove_node(dangers, current_danger);
            list_add(dangers, GetRandomValue(50, SIM_AREA_WIDTH - 50), GetRandomValue(50, SCREEN_HEIGHT - 50));
            current_danger = next;
        } else {
            current_danger = current_danger->next;
        }
    }
}
int main(void) {
    InitWindow(SCREEN_WIDTH, SCREEN_HEIGHT, "Robo Aprendiz - Rede Neural (Carro)");
    SetTargetFPS(60);

    InitSimulation();
    TrainNetworkOffline(8000);

    for(int i=0; i<8; i++) list_add(foods, GetRandomValue(50, SIM_AREA_WIDTH-50), GetRandomValue(50, SCREEN_HEIGHT-50));
    for(int i=0; i<5; i++) list_add(dangers, GetRandomValue(50, SIM_AREA_WIDTH-50), GetRandomValue(50, SCREEN_HEIGHT-50));

    while (!WindowShouldClose()) {
        // === INPUT ===
        Vector2 mouse = GetMousePosition();
        
        if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON) && mouse.x < SIM_AREA_WIDTH) {
            if (IsKeyDown(KEY_C)) {
                list_add(foods, mouse.x, mouse.y);
                push(undo_stack, mouse.x, mouse.y);
            }
            if (IsKeyDown(KEY_P)) {
                list_add(dangers, mouse.x, mouse.y);
                push(undo_stack, mouse.x, mouse.y);
            }
        }

        if (IsKeyPressed(KEY_Z)) {
            if (!is_stack_empty(undo_stack)) {
                Vector2D last_pos = pop(undo_stack);
                NodeEntity* f = list_get_closest(foods, last_pos);
                NodeEntity* d = list_get_closest(dangers, last_pos);
                if (f && fabs(f->position.x - last_pos.x) < 1.0) list_remove_node(foods, f);
                else if (d && fabs(d->position.x - last_pos.x) < 1.0) list_remove_node(dangers, d);
            }
        }

        // === UPDATE ===
        if (learning_mode == LEARNING_BACKPROP) {
            UpdateRobot();
        } else {
            genetic_update(population, foods, dangers, target_speed, SIM_AREA_WIDTH, SCREEN_HEIGHT);
        }

        // === DRAW ===
        BeginDrawing();
        ClearBackground((Color){20, 20, 30, 255});

        if (learning_mode == LEARNING_BACKPROP) {
            draw_trail(trail);
        }
        draw_dynamites(dangers);
        draw_apples(foods);

        if (learning_mode == LEARNING_BACKPROP) {
            int k = nn->architecture[0] / 4;
            NodeEntity* c_foods[32] = {NULL};
            NodeEntity* c_dangers[32] = {NULL};
            list_get_closest_k(foods, robot.position, k, c_foods);
            list_get_closest_k(dangers, robot.position, k, c_dangers);

            draw_robot(&robot, c_foods, k, c_dangers, k);
        } else {
            draw_genetic_agents(population);
        }

        UI_Clicks clicks = draw_ui(SIM_AREA_WIDTH, SCREEN_WIDTH, SCREEN_HEIGHT, learning_mode, epochs_trained, current_error, foods, dangers, nn, population, target_inputs, target_layers, target_neurons, target_population, target_speed, target_lr);

        if (clicks.input_minus || clicks.input_plus) target_inputs = TEACHER_INPUTS;
        if (clicks.mode_backprop) learning_mode = LEARNING_BACKPROP;
        if (clicks.mode_genetic) learning_mode = LEARNING_GENETIC;
        if (clicks.population_minus && target_population > GENETIC_MIN_POPULATION) {
            target_population--;
            genetic_resize(&population, target_population);
        }
        if (clicks.population_plus && target_population < GENETIC_MAX_POPULATION) {
            target_population++;
            genetic_resize(&population, target_population);
        }
        if (clicks.layer_minus && target_layers > 1) target_layers--;
        if (clicks.layer_plus && target_layers < 8) target_layers++;
        if (clicks.neuron_minus && target_neurons > 2) target_neurons--;
        if (clicks.neuron_plus && target_neurons < 16) target_neurons++;
        if (clicks.speed_minus && target_speed > 1.0f) target_speed -= 1.0f;
        if (clicks.speed_plus && target_speed < 12.0f) target_speed += 1.0f;
        if (clicks.lr_minus && target_lr > 0.001f) target_lr -= 0.002f;
        if (clicks.lr_plus && target_lr < 0.05f) target_lr += 0.002f;

        if (clicks.restart) {
            nn_free(nn);
            
            // Monta a nova arquitetura com 2 saidas: aceleracao X e aceleracao Y.
            int new_arch_size = target_layers + 2;
            int* new_arch = (int*)malloc(new_arch_size * sizeof(int));
            new_arch[0] = TEACHER_INPUTS;
            for(int i = 1; i <= target_layers; i++) {
                new_arch[i] = target_neurons;
            }
            new_arch[new_arch_size - 1] = TEACHER_OUTPUTS;
            
            nn = nn_create(new_arch_size, new_arch);
            genetic_free(population);
            population = genetic_create(target_population, new_arch_size, new_arch);
            free(new_arch);

            epochs_trained = 0;
            current_error = 0.0;
            frames_since_start = 0;
            TrainNetworkOffline(8000);
            free_queue(trail);
            trail = create_queue(100);
            
            robot.position = (Vector2D){ SIM_AREA_WIDTH / 2, SCREEN_HEIGHT / 2 };
            robot.velocity = (Vector2D){ 0, 0 };
            robot.angle = 0.0f;
        }

        EndDrawing();
    }

    CloseSimulation();
    CloseWindow();

    return 0;
}
