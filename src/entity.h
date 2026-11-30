#ifndef ENTITY_H
#define ENTITY_H

typedef enum EntityType {
    ENT_NONE, ENT_TREE = 'T', ENT_ROCK = 'R', ENT_HEAL = '+', ENT_MONSTER = 'M', ENT_BOSS = 'B'
} EntityType;

typedef struct Entity {
    EntityType type;
    int hp, attack, defense, drop_item_id;
} Entity;

#include "player.h"

#define EVENT_SIZE 256
typedef struct Trip {
    char event[EVENT_SIZE];
    int resources, victories;
} Trip;

void entity_interact(Entity *entity, Player *player, Trip *trip,
                     char names[max_items][max_name_len]);
Entity entity_create(EntityType type, int floor);
#endif
