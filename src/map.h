#ifndef MAP_H
#define MAP_H

#include "player.h"
#include "entity.h"
#include "utils.h"
#define forest_min_size 5
#define forest_max_size 30
#define forest_obstacle_percent 20
#define forest_gate 'X'
#define forest_portal_crossings 3
#define forest_empty '.'
#define forest_tree 'T'
#define forest_rock 'R'
#define forest_camp '^'
#define forest_gate 'X'
#define forest_portal 'P'
#define forest_hero '@'

typedef struct Map {
    char **cells;
    Entity *entities; /* Индекс клетки: y * width + x. */
    int width;
    int height;
    int distance;
    int crossings;
    int has_portal;
    int gate_x, gate_y;
} Map;

void forest_free(Map *forest);
int forest_generate(Map *forest, Player *player);
void forest_draw(const Map *forest, const Player *player);
int forest_move(Map *forest, Player *player, int dx, int dy);
int forest_act(Map *forest, Player *player, int dx, int dy, Trip *trip,
               char names[max_items][max_name_len], EntityType *action_type);
void adventure(Player *player, GameTime *clock, char names[max_items][max_name_len]);

#endif
