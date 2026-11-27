#ifndef ENTITY_H
#define ENTITY_H

typedef enum EntityType {
    ENT_NONE, ENT_TREE = 'T', ENT_ROCK = 'R', ENT_HEAL = '+', ENT_MONSTER = 'M'
} EntityType;

typedef struct Entity {
    EntityType type;
    int hp, attack, defense, drop_item_id;
} Entity;

Entity entity_create(EntityType type, int floor);
#endif
