#include "include/raylib.h"
#include "nn.h"
#include "train.h"
#include "sim.h"
#include "draw.h"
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
int epochs_trained = 0;
double current_error = 0.0;
int frames_since_start = 0;

// Estado da UI
int target_inputs = 4; // Múltiplos de 4
int target_layers = 2;
int target_neurons = 8;
float target_speed = 4.0f;
float target_lr = 0.005f;

// Inicialização
void InitSimulation() {
    srand((unsigned int)time(NULL));

    robot.position = (Vector2D){ SIM_AREA_WIDTH / 2, SCREEN_HEIGHT / 2 };
    robot.velocity = (Vector2D){ 0, 0 };
    robot.angle = 0.0f;
    robot.radius = 15.0f;

    foods = create_entity_list();
    dangers = create_entity_list();
    trail = create_queue(100);
    undo_stack = create_stack();

    // 4 Entradas, 2 Ocultas, 1 SAÍDA (Volante)
    int architecture[] = {4, 8, 8, 1}; 
    nn = nn_create(4, architecture);
}

// Limpeza
void CloseSimulation() {
    list_free(foods);
    list_free(dangers);
    free_queue(trail);
    free_stack(undo_stack);
    nn_free(nn);
}

// Normaliza diferenca de angulo para o intervalo [-PI, PI]
float normalize_angle(float angle) {
    while (angle > PI) angle -= 2.0f * PI;
    while (angle < -PI) angle += 2.0f * PI;
    return angle;
}

static void add_unit_force(float* x, float* y, float dx, float dy, float weight) {
    float dist = sqrt(dx * dx + dy * dy);
    if (dist <= 0.001f) return;

    *x += (dx / dist) * weight;
    *y += (dy / dist) * weight;
}

static double calculate_expected_steer(NodeEntity** closest_foods, int num_foods, NodeEntity** closest_dangers, int num_dangers) {
    float desired_x = 0.0f;
    float desired_y = 0.0f;

    if (num_foods > 0 && closest_foods[0]) {
        float dx = closest_foods[0]->position.x - robot.position.x;
        float dy = closest_foods[0]->position.y - robot.position.y;
        add_unit_force(&desired_x, &desired_y, dx, dy, 1.0f);
    }

    for (int i = 0; i < num_dangers; i++) {
        if (!closest_dangers[i]) continue;

        float dx = robot.position.x - closest_dangers[i]->position.x;
        float dy = robot.position.y - closest_dangers[i]->position.y;
        float dist = sqrt(dx * dx + dy * dy);

        if (dist < 190.0f) {
            float weight = 2.2f * (1.0f - (dist / 190.0f));
            add_unit_force(&desired_x, &desired_y, dx, dy, weight);
        }
    }

    const float wall_range = 90.0f;
    if (robot.position.x < wall_range) {
        desired_x += 1.8f * (1.0f - (robot.position.x / wall_range));
    }
    if (robot.position.x > SIM_AREA_WIDTH - wall_range) {
        desired_x -= 1.8f * (1.0f - ((SIM_AREA_WIDTH - robot.position.x) / wall_range));
    }
    if (robot.position.y < wall_range) {
        desired_y += 1.8f * (1.0f - (robot.position.y / wall_range));
    }
    if (robot.position.y > SCREEN_HEIGHT - wall_range) {
        desired_y -= 1.8f * (1.0f - ((SCREEN_HEIGHT - robot.position.y) / wall_range));
    }

    if (fabs(desired_x) < 0.001f && fabs(desired_y) < 0.001f) {
        return 0.5;
    }

    float desired_angle = atan2(desired_y, desired_x);
    float diff_ideal = normalize_angle(desired_angle - robot.angle);

    return 1.0 / (1.0 + exp(-diff_ideal * 3.0f));
}

// Atualiza a Lógica do Robô
void UpdateRobot() {
    frames_since_start++;

    int k = nn->architecture[0] / 4; 
    
    NodeEntity* closest_foods[32] = {NULL};
    NodeEntity* closest_dangers[32] = {NULL};
    
    int num_foods = list_get_closest_k(foods, robot.position, k, closest_foods);
    int num_dangers = list_get_closest_k(dangers, robot.position, k, closest_dangers);

    if (num_foods > 0 && num_dangers > 0) {
        
        int total_inputs = nn->architecture[0];
        double* inputs = (double*)malloc(total_inputs * sizeof(double));
        
        int input_index = 0;
        for (int i = 0; i < k; i++) {
            // COMIDAS (Entradas em Coordenadas Polares Egocêntricas)
            if (i < num_foods && closest_foods[i]) {
                float dx = closest_foods[i]->position.x - robot.position.x;
                float dy = closest_foods[i]->position.y - robot.position.y;
                float dist = sqrt(dx*dx + dy*dy);
                float angle_to_obj = atan2(dy, dx);
                float diff = normalize_angle(angle_to_obj - robot.angle);
                
                inputs[input_index++] = dist / SIM_AREA_WIDTH;          // Distância Normalizada
                inputs[input_index++] = (diff / PI) / 2.0f + 0.5f;      // Ângulo Normalizado (0 a 1)
            } else {
                inputs[input_index++] = 1.0; // Distancia máxima
                inputs[input_index++] = 0.5; // Angulo neutro
            }
            
            // PERIGOS
            if (i < num_dangers && closest_dangers[i]) {
                float dx = closest_dangers[i]->position.x - robot.position.x;
                float dy = closest_dangers[i]->position.y - robot.position.y;
                float dist = sqrt(dx*dx + dy*dy);
                float angle_to_obj = atan2(dy, dx);
                float diff = normalize_angle(angle_to_obj - robot.angle);
                
                inputs[input_index++] = dist / SIM_AREA_WIDTH;
                inputs[input_index++] = (diff / PI) / 2.0f + 0.5f;
            } else {
                inputs[input_index++] = 1.0;
                inputs[input_index++] = 0.5;
            }
        }

        // 1. Calcula o gabarito antes de alterar o estado usado como entrada.
        double expected_steer = calculate_expected_steer(closest_foods, num_foods, closest_dangers, num_dangers);
        double expected[1] = { expected_steer };

        // 2. Feedforward
        nn_feedforward(nn, inputs);
        free(inputs);
        
        // Saída Única: Volante (Steering)
        int out_layer = nn->num_layers - 1;
        double out_steer = nn->layers[out_layer].neurons[0].value;

        // Física Não-Holonômica (Carro)
        float max_turn_rate = 0.25f; // Radianos por frame (Giro mais ágil)
        float steering = (out_steer - 0.5f) * 2.0f * max_turn_rate;

        // Exploracao inicial: alterna o volante em blocos curtos para evitar
        // que uma rede ainda aleatoria fique presa em circulos desde o inicio.
        if (epochs_trained < 350) {
            int direction = ((frames_since_start / 45) % 2 == 0) ? 1 : -1;
            float exploration_strength = 1.0f - ((float)epochs_trained / 350.0f);
            steering += direction * 0.10f * exploration_strength;
        }
        
        robot.angle += steering;
        robot.angle = normalize_angle(robot.angle);
        
        // Freio Mecânico: Um carro de verdade freia para fazer curvas!
        // Quanto mais o volante está virado (turn_intensity vai de 0 a 1), mais ele reduz a velocidade (até 65%).
        float turn_intensity = fabs(out_steer - 0.5f) * 2.0f;
        float actual_speed = target_speed * (1.0f - (turn_intensity * 0.65f));
        
        robot.velocity.x = cos(robot.angle) * actual_speed;
        robot.velocity.y = sin(robot.angle) * actual_speed;

        current_error = pow(expected[0] - out_steer, 2);

        // 3. Treina na hora (Backpropagation) com Margem de Tolerância (Deadzone)
        // Só atualizamos os pesos se o erro for significativo. Isso previne o robô de viciar (Overfitting).
        if (current_error > 0.005) {
            nn_backpropagation(nn, expected, target_lr);
            epochs_trained++;
        }
    } else {
        robot.velocity.x = 0; robot.velocity.y = 0;
    }

    // Aplica movimento
    robot.position.x += robot.velocity.x;
    robot.position.y += robot.velocity.y;

    // Limites da tela
    if (robot.position.x < robot.radius) robot.position.x = robot.radius;
    if (robot.position.x > SIM_AREA_WIDTH - robot.radius) robot.position.x = SIM_AREA_WIDTH - robot.radius;
    if (robot.position.y < robot.radius) robot.position.y = robot.radius;
    if (robot.position.y > SCREEN_HEIGHT - robot.radius) robot.position.y = SCREEN_HEIGHT - robot.radius;

    // Registra rastro
    static int frame_count = 0;
    if (frame_count++ % 5 == 0 && (robot.velocity.x != 0 || robot.velocity.y != 0)) {
        enqueue(trail, robot.position.x, robot.position.y);
    }

    // Colisão com Maçã
    NodeEntity* current_food = foods->head;
    while (current_food != NULL) {
        float dx = current_food->position.x - robot.position.x;
        float dy = current_food->position.y - robot.position.y;
        if (sqrt(dx*dx + dy*dy) < robot.radius + 10.0f) { 
            NodeEntity* next = current_food->next;
            list_remove_node(foods, current_food);
            list_add(foods, GetRandomValue(50, SIM_AREA_WIDTH - 50), GetRandomValue(50, SCREEN_HEIGHT - 50));
            current_food = next;
        } else {
            current_food = current_food->next;
        }
    }

    // Colisão com Dinamite
    NodeEntity* current_danger = dangers->head;
    while (current_danger != NULL) {
        float dx = current_danger->position.x - robot.position.x;
        float dy = current_danger->position.y - robot.position.y;
        if (sqrt(dx*dx + dy*dy) < robot.radius + 12.0f) { 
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
        UpdateRobot();

        // === DRAW ===
        BeginDrawing();
        ClearBackground((Color){20, 20, 30, 255});

        draw_trail(trail);
        draw_dynamites(dangers);
        draw_apples(foods);
        
        int k = nn->architecture[0] / 4;
        NodeEntity* c_foods[32] = {NULL};
        NodeEntity* c_dangers[32] = {NULL};
        list_get_closest_k(foods, robot.position, k, c_foods);
        list_get_closest_k(dangers, robot.position, k, c_dangers);
        
        draw_robot(&robot, c_foods, k, c_dangers, k);

        UI_Clicks clicks = draw_ui(SIM_AREA_WIDTH, SCREEN_WIDTH, SCREEN_HEIGHT, epochs_trained, current_error, foods, dangers, nn, target_inputs, target_layers, target_neurons, target_speed, target_lr);

        if (clicks.input_minus && target_inputs > 4) target_inputs -= 4;
        if (clicks.input_plus && target_inputs < 32) target_inputs += 4;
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
            
            // Monta a nova arquitetura com 1 SAÍDA
            int new_arch_size = target_layers + 2;
            int* new_arch = (int*)malloc(new_arch_size * sizeof(int));
            new_arch[0] = target_inputs; 
            for(int i = 1; i <= target_layers; i++) {
                new_arch[i] = target_neurons;
            }
            new_arch[new_arch_size - 1] = 1; // 1 Saída!
            
            nn = nn_create(new_arch_size, new_arch);
            free(new_arch);

            epochs_trained = 0;
            current_error = 0.0;
            frames_since_start = 0;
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
