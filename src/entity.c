#include "entity.h"

Entity entity_create(EntityType type, int floor)
{
    enum { DEPTH_GROWTH = 1, ROCK_HP = 6, TREE_HP = 4, MONSTER_HP = 8,
           MONSTER_ATTACK = 3, MONSTER_DEFENSE = 2, WOOD_ID = 1, STONE_ID = 2 };
    int scale = 1 + DEPTH_GROWTH * (floor - 1);
    Entity entity = {.type = type};
    if (type == ENT_TREE || type == ENT_ROCK) {
        entity.hp = (type == ENT_TREE ? TREE_HP : ROCK_HP) * scale;
        entity.drop_item_id = type == ENT_TREE ? WOOD_ID : STONE_ID;
    } else if (type == ENT_MONSTER) {
        entity.hp = MONSTER_HP * scale;
        entity.attack = MONSTER_ATTACK * scale;
        entity.defense = MONSTER_DEFENSE * scale;
    }
    return entity;
}
