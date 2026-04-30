#include "draw.h"
#include "include/raylib.h"
#include <math.h>
#include <stdlib.h>

void draw_trail(TrailQueue* trail) {
    for (int i = 0; i < trail->count; i++) {
        int index = (trail->head + i) % trail->capacity;
        DrawCircle(trail->positions[index].x, trail->positions[index].y, 2, DARKGRAY);
    }
}

void draw_dynamites(EntityList* dangers) {
    NodeEntity* curr_danger = dangers->head;
    while (curr_danger != NULL) {
        float x = curr_danger->position.x;
        float y = curr_danger->position.y;
        
        // Dinamite (Corpo vermelho inclinado)
        // Como o DrawRectangle n rotaciona facilmente pelo centro sem RectanglePro, desenhamos com DrawPoly ou desenhamos retas grossas
        DrawLineEx((Vector2){x - 8, y + 8}, (Vector2){x + 8, y - 8}, 10, RED);
        DrawLineEx((Vector2){x - 8, y + 8}, (Vector2){x + 8, y - 8}, 4, MAROON); // Detalhe interno
        
        // Pavio
        DrawLineEx((Vector2){x + 8, y - 8}, (Vector2){x + 12, y - 14}, 2, DARKGRAY);
        
        // Faisca
        DrawCircle(x + 13, y - 15, 3, ORANGE);
        DrawCircle(x + 13, y - 15, 1, YELLOW);

        curr_danger = curr_danger->next;
    }
}

void draw_apples(EntityList* foods) {
    NodeEntity* curr_food = foods->head;
    while (curr_food != NULL) {
        float x = curr_food->position.x;
        float y = curr_food->position.y;
        
        // Corpo da Maçã (Vermelho/Rosa)
        DrawCircle(x - 3, y, 7, RED);
        DrawCircle(x + 3, y, 7, RED);
        DrawCircle(x, y + 2, 7, RED);
        
        // Brilho
        DrawCircle(x - 4, y - 2, 2, Fade(WHITE, 0.5f));
        
        // Cabinho e Folha
        DrawLineEx((Vector2){x, y - 5}, (Vector2){x + 2, y - 10}, 2, MAROON);
        DrawEllipse(x + 5, y - 8, 4, 2, GREEN);

        curr_food = curr_food->next;
    }
}

void draw_robot(Robot* robot, NodeEntity** closest_foods, int foods_count, NodeEntity** closest_dangers, int dangers_count) {
    // Linhas de Sensor para Múltiplas Comidas
    for (int i = 0; i < foods_count; i++) {
        if (closest_foods[i]) {
            // Desenha linha laser verde com opacidade baseada na distância/importância
            float alpha = 0.6f - (0.1f * i);
            if (alpha < 0.1f) alpha = 0.1f;
            DrawLineEx((Vector2){robot->position.x, robot->position.y}, 
                       (Vector2){closest_foods[i]->position.x, closest_foods[i]->position.y}, 
                       2.0f, Fade(GREEN, alpha));
        }
    }

    // Linhas de Sensor para Múltiplos Perigos
    for (int i = 0; i < dangers_count; i++) {
        if (closest_dangers[i]) {
            float alpha = 0.6f - (0.1f * i);
            if (alpha < 0.1f) alpha = 0.1f;
            DrawLineEx((Vector2){robot->position.x, robot->position.y}, 
                       (Vector2){closest_dangers[i]->position.x, closest_dangers[i]->position.y}, 
                       2.0f, Fade(RED, alpha));
        }
    }

    // Corpo do Robo
    DrawCircle(robot->position.x, robot->position.y, robot->radius, DARKBLUE);
    
    // Usa o Ângulo Real do Robô (Holonômico/Volante)
    float angle = robot->angle;

    // Posições dos Olhos
    float eye_offset_x = cos(angle) * (robot->radius * 0.4f);
    float eye_offset_y = sin(angle) * (robot->radius * 0.4f);
    float eye_spread_x = cos(angle + PI/2) * (robot->radius * 0.45f);
    float eye_spread_y = sin(angle + PI/2) * (robot->radius * 0.45f);

    Vector2 left_eye = { robot->position.x + eye_offset_x + eye_spread_x, robot->position.y + eye_offset_y + eye_spread_y };
    Vector2 right_eye = { robot->position.x + eye_offset_x - eye_spread_x, robot->position.y + eye_offset_y - eye_spread_y };

    DrawCircleV(left_eye, 5, WHITE);
    DrawCircleV(right_eye, 5, WHITE);
    
    DrawCircle(left_eye.x + cos(angle)*2.0f, left_eye.y + sin(angle)*2.0f, 2, BLACK);
    DrawCircle(right_eye.x + cos(angle)*2.0f, right_eye.y + sin(angle)*2.0f, 2, BLACK);
}

void draw_genetic_agents(GeneticPopulation* population) {
    if (!population) return;

    for (int i = 0; i < population->size; i++) {
        Agent* agent = &population->agents[i];
        Color color = agent->alive ? Fade(SKYBLUE, 0.75f) : Fade(DARKGRAY, 0.35f);

        if (i == population->best_index) {
            color = agent->alive ? GOLD : ORANGE;
        }

        DrawCircle(agent->robot.position.x, agent->robot.position.y, agent->robot.radius, color);

        if (agent->alive) {
            float x2 = agent->robot.position.x + cos(agent->robot.angle) * agent->robot.radius * 1.4f;
            float y2 = agent->robot.position.y + sin(agent->robot.angle) * agent->robot.radius * 1.4f;
            DrawLineEx((Vector2){agent->robot.position.x, agent->robot.position.y}, (Vector2){x2, y2}, 2.0f, RAYWHITE);
        }
    }
}

UI_Clicks draw_ui(int sim_area_width, int screen_width, int screen_height, int learning_mode, int epochs, double current_error, EntityList* foods, EntityList* dangers, NeuralNetwork* nn, GeneticPopulation* population, int target_inputs, int target_layers, int target_neurons, int target_population, float target_speed, float target_lr) {
    UI_Clicks clicks = {false, false, false, false, false, false, false, false, false, false, false, false, false, false, false};
    Vector2 mouse = GetMousePosition();
    bool clicked = IsMouseButtonPressed(MOUSE_LEFT_BUTTON);

    DrawRectangle(sim_area_width, 0, screen_width - sim_area_width, screen_height, (Color){30, 30, 46, 255});
    DrawLine(sim_area_width, 0, sim_area_width, screen_height, (Color){69, 71, 90, 255});

    int panel_x = sim_area_width + 20;
    int y = 20;

    DrawText("Rede Neural", panel_x, y, 22, RAYWHITE); y += 30;
    DrawText("Robo Aprendiz", panel_x, y, 16, GRAY); y += 40;

    Rectangle btn_backprop = { (float)panel_x, (float)y, 78, 28 };
    Rectangle btn_genetic = { (float)panel_x + 86, (float)y, 78, 28 };
    if (CheckCollisionPointRec(mouse, btn_backprop) && clicked) clicks.mode_backprop = true;
    if (CheckCollisionPointRec(mouse, btn_genetic) && clicked) clicks.mode_genetic = true;

    DrawRectangleRec(btn_backprop, learning_mode == LEARNING_BACKPROP ? BLUE : DARKGRAY);
    DrawRectangleRec(btn_genetic, learning_mode == LEARNING_GENETIC ? BLUE : DARKGRAY);
    DrawText("Backprop", panel_x + 8, y + 7, 12, RAYWHITE);
    DrawText("Genetico", panel_x + 94, y + 7, 12, RAYWHITE);
    y += 42;

    if (learning_mode == LEARNING_BACKPROP) {
        DrawText(TextFormat("Epocas: %d", epochs), panel_x, y, 16, SKYBLUE); y += 20;
        DrawText(TextFormat("Erro: %.4f", current_error), panel_x, y, 16, RED); y += 30;
    } else if (population) {
        DrawText(TextFormat("Geracao: %d", population->generation), panel_x, y, 16, SKYBLUE); y += 20;
        DrawText(TextFormat("Vivos: %d/%d", population->alive_count, population->size), panel_x, y, 16, RAYWHITE); y += 20;
        DrawText(TextFormat("Melhor: %.0f", population->best_fitness), panel_x, y, 16, GOLD); y += 20;
        DrawText(TextFormat("Media: %.0f", population->average_fitness), panel_x, y, 16, GRAY); y += 20;
        DrawText(TextFormat("Comidas: %d", population->best_foods), panel_x, y, 16, GREEN); y += 30;
    }

    // ==========================================
    // Controles de Configuração da Rede
    // ==========================================
    DrawText("Configurar Arquitetura:", panel_x, y, 16, RAYWHITE); y += 30;

    // Spinner: Entradas (Múltiplos de 4)
    Rectangle i_minus = { (float)panel_x, (float)y, 25, 25 };
    Rectangle i_plus = { (float)panel_x + 140, (float)y, 25, 25 };
    if (CheckCollisionPointRec(mouse, i_minus) && clicked) clicks.input_minus = true;
    if (CheckCollisionPointRec(mouse, i_plus) && clicked) clicks.input_plus = true;
    
    DrawRectangleRec(i_minus, CheckCollisionPointRec(mouse, i_minus) ? GRAY : DARKGRAY);
    DrawText("-", i_minus.x + 8, i_minus.y + 4, 20, RAYWHITE);
    DrawText(TextFormat("%d Entradas", target_inputs), panel_x + 35, y + 4, 16, RAYWHITE);
    DrawRectangleRec(i_plus, CheckCollisionPointRec(mouse, i_plus) ? GRAY : DARKGRAY);
    DrawText("+", i_plus.x + 6, i_plus.y + 4, 20, RAYWHITE);
    y += 35;

    // Spinner: Camadas Ocultas
    Rectangle l_minus = { (float)panel_x, (float)y, 25, 25 };
    Rectangle l_plus = { (float)panel_x + 140, (float)y, 25, 25 };
    if (CheckCollisionPointRec(mouse, l_minus) && clicked) clicks.layer_minus = true;
    if (CheckCollisionPointRec(mouse, l_plus) && clicked) clicks.layer_plus = true;
    
    DrawRectangleRec(l_minus, CheckCollisionPointRec(mouse, l_minus) ? GRAY : DARKGRAY);
    DrawText("-", l_minus.x + 8, l_minus.y + 4, 20, RAYWHITE);
    DrawText(TextFormat("%d Camadas", target_layers), panel_x + 35, y + 4, 16, RAYWHITE);
    DrawRectangleRec(l_plus, CheckCollisionPointRec(mouse, l_plus) ? GRAY : DARKGRAY);
    DrawText("+", l_plus.x + 6, l_plus.y + 4, 20, RAYWHITE);
    y += 35;

    // Spinner: Neurônios por Camada
    Rectangle n_minus = { (float)panel_x, (float)y, 25, 25 };
    Rectangle n_plus = { (float)panel_x + 140, (float)y, 25, 25 };
    if (CheckCollisionPointRec(mouse, n_minus) && clicked) clicks.neuron_minus = true;
    if (CheckCollisionPointRec(mouse, n_plus) && clicked) clicks.neuron_plus = true;
    
    DrawRectangleRec(n_minus, CheckCollisionPointRec(mouse, n_minus) ? GRAY : DARKGRAY);
    DrawText("-", n_minus.x + 8, n_minus.y + 4, 20, RAYWHITE);
    DrawText(TextFormat("%d Neur/Cam", target_neurons), panel_x + 35, y + 4, 16, RAYWHITE);
    DrawRectangleRec(n_plus, CheckCollisionPointRec(mouse, n_plus) ? GRAY : DARKGRAY);
    DrawText("+", n_plus.x + 6, n_plus.y + 4, 20, RAYWHITE);
    y += 35;

    if (learning_mode == LEARNING_GENETIC) {
        Rectangle p_minus = { (float)panel_x, (float)y, 25, 25 };
        Rectangle p_plus = { (float)panel_x + 140, (float)y, 25, 25 };
        if (CheckCollisionPointRec(mouse, p_minus) && clicked) clicks.population_minus = true;
        if (CheckCollisionPointRec(mouse, p_plus) && clicked) clicks.population_plus = true;

        DrawRectangleRec(p_minus, CheckCollisionPointRec(mouse, p_minus) ? GRAY : DARKGRAY);
        DrawText("-", p_minus.x + 8, p_minus.y + 4, 20, RAYWHITE);
        DrawText(TextFormat("%d Robos", target_population), panel_x + 35, y + 4, 16, RAYWHITE);
        DrawRectangleRec(p_plus, CheckCollisionPointRec(mouse, p_plus) ? GRAY : DARKGRAY);
        DrawText("+", p_plus.x + 6, p_plus.y + 4, 20, RAYWHITE);
        y += 35;
    }

    // Spinner: Velocidade
    Rectangle s_minus = { (float)panel_x, (float)y, 25, 25 };
    Rectangle s_plus = { (float)panel_x + 140, (float)y, 25, 25 };
    if (CheckCollisionPointRec(mouse, s_minus) && clicked) clicks.speed_minus = true;
    if (CheckCollisionPointRec(mouse, s_plus) && clicked) clicks.speed_plus = true;
    
    DrawRectangleRec(s_minus, CheckCollisionPointRec(mouse, s_minus) ? GRAY : DARKGRAY);
    DrawText("-", s_minus.x + 8, s_minus.y + 4, 20, RAYWHITE);
    DrawText(TextFormat("Veloc.: %.1f", target_speed), panel_x + 35, y + 4, 16, RAYWHITE);
    DrawRectangleRec(s_plus, CheckCollisionPointRec(mouse, s_plus) ? GRAY : DARKGRAY);
    DrawText("+", s_plus.x + 6, s_plus.y + 4, 20, RAYWHITE);
    y += 35;

    if (learning_mode == LEARNING_BACKPROP) {
        // Spinner: Learning Rate
        Rectangle lr_minus = { (float)panel_x, (float)y, 25, 25 };
        Rectangle lr_plus = { (float)panel_x + 140, (float)y, 25, 25 };
        if (CheckCollisionPointRec(mouse, lr_minus) && clicked) clicks.lr_minus = true;
        if (CheckCollisionPointRec(mouse, lr_plus) && clicked) clicks.lr_plus = true;

        DrawRectangleRec(lr_minus, CheckCollisionPointRec(mouse, lr_minus) ? GRAY : DARKGRAY);
        DrawText("-", lr_minus.x + 8, lr_minus.y + 4, 20, RAYWHITE);
        DrawText(TextFormat("LR: %.3f", target_lr), panel_x + 35, y + 4, 16, RAYWHITE);
        DrawRectangleRec(lr_plus, CheckCollisionPointRec(mouse, lr_plus) ? GRAY : DARKGRAY);
        DrawText("+", lr_plus.x + 6, lr_plus.y + 4, 20, RAYWHITE);
        y += 35;
    }

    // Botão Recomeçar
    Rectangle btn_restart = { (float)panel_x, (float)y, 165, 30 };
    if (CheckCollisionPointRec(mouse, btn_restart) && clicked) clicks.restart = true;
    DrawRectangleRec(btn_restart, CheckCollisionPointRec(mouse, btn_restart) ? RED : MAROON);
    DrawText("RECOMEÇAR TREINO", panel_x + 10, y + 6, 14, RAYWHITE);
    y += 40;

    // Atalhos
    DrawText("[C] Add Maçã [P] Add Dinamite", panel_x, y, 10, GRAY); y += 30;

    // ==========================================
    // Desenho da Rede Neural
    // ==========================================
    if (learning_mode == LEARNING_GENETIC) {
        DrawText("Evolucao:", panel_x, y, 16, RAYWHITE); y += 24;
        DrawText("Azul: agente vivo", panel_x, y, 12, SKYBLUE); y += 18;
        DrawText("Dourado: melhor atual", panel_x, y, 12, GOLD); y += 18;
        DrawText("Cinza: morreu", panel_x, y, 12, GRAY); y += 18;
        DrawText("A rede do melhor muda", panel_x, y, 12, GRAY); y += 16;
        DrawText("a cada geracao.", panel_x, y, 12, GRAY); y += 16;
        return clicks;
    }

    DrawText("Arquitetura Viva:", panel_x, y, 16, RAYWHITE); y += 20;

    if (nn) {
        int nn_draw_x = panel_x + 15;
        int nn_draw_y = y;
        int nn_draw_w = 140;
        int nn_draw_h = 200;
        
        float layer_spacing = (float)nn_draw_w / (nn->num_layers > 1 ? nn->num_layers - 1 : 1);
        Vector2 node_pos[10][32]; // Suporta até 32 neurônios na interface
        
        for (int i=0; i<nn->num_layers; i++) {
            int n = nn->layers[i].num_neurons;
            if (n > 32) n = 32; // Limite visual
            float neuron_spacing = (float)nn_draw_h / n;
            for (int j=0; j<n; j++) {
                node_pos[i][j].x = nn_draw_x + i * layer_spacing;
                node_pos[i][j].y = nn_draw_y + j * neuron_spacing + neuron_spacing/2.0f;
            }
        }
        
        // Desenha Linhas (Pesos)
        for (int i=1; i<nn->num_layers; i++) {
            int n_curr = nn->layers[i].num_neurons > 32 ? 32 : nn->layers[i].num_neurons;
            int n_prev = nn->layers[i-1].num_neurons > 32 ? 32 : nn->layers[i-1].num_neurons;
            for (int j=0; j<n_curr; j++) {
                for (int k=0; k<n_prev; k++) {
                    float weight = nn->layers[i].weights[j][k];
                    Color c = (weight > 0) ? Fade(SKYBLUE, 0.6f) : Fade(RED, 0.6f);
                    float thick = fabs(weight) * 2.0f;
                    if (thick > 3.0f) thick = 3.0f;
                    DrawLineEx(node_pos[i-1][k], node_pos[i][j], thick, c);
                }
            }
        }
        
        // Desenha Neurônios e Bias
        for (int i=0; i<nn->num_layers; i++) {
            int n = nn->layers[i].num_neurons > 32 ? 32 : nn->layers[i].num_neurons;
            for (int j=0; j<n; j++) {
                float val = nn->layers[i].neurons[j].value;
                Color fill = (Color){ (unsigned char)(val*255), (unsigned char)(val*255), (unsigned char)(val*255), 255 };
                DrawCircle(node_pos[i][j].x, node_pos[i][j].y, 4, fill);
                DrawCircleLines(node_pos[i][j].x, node_pos[i][j].y, 4, GRAY);
            }
        }
    }
    return clicks;
}
