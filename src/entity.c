#include "entity.h"
#include <stdlib.h>
#include <limits.h> /* задаёт верхнюю границу для счётчиков и золота */

Entity entity_create(EntityType type, int floor)
{
    enum { DEPTH_GROWTH = 1, ROCK_HP = 6, TREE_HP = 4, MONSTER_HP = 2,
           MONSTER_ATTACK = 1, MONSTER_DEFENSE = 0, WOOD_ID = 1, STONE_ID = 2 };
    enum { BOSS_MULTIPLIER = 3 };
    int growth = DEPTH_GROWTH * (floor - 1);
    Entity entity = {.type = type};
    if (type == ENT_TREE || type == ENT_ROCK) {
        entity.hp = (type == ENT_TREE ? TREE_HP : ROCK_HP) + growth;
        entity.drop_item_id = type == ENT_TREE ? WOOD_ID : STONE_ID;
    } else if (type == ENT_MONSTER || type == ENT_BOSS) {
        int scale = type == ENT_BOSS ? BOSS_MULTIPLIER : 1;
        entity.hp = (MONSTER_HP + growth) * scale;
        entity.attack = (MONSTER_ATTACK + growth) * scale;
        entity.defense = (MONSTER_DEFENSE + growth) * scale;
    }
    return entity;
}

static int store_item(Player *player, int id)
{
    for (int i = 0; i < inventory_size; ++i) {
        if (player->inventory[i] == item_empty) {
            player->inventory[i] = id;
            return 1;
        }
    }
    return 0;
}

static int damage(int attack, int defense)
{
    int hit = attack - defense / 2;
    return hit > 0 ? hit : 1;
}

void entity_interact(Entity *entity, Player *player, Trip *trip,
                     char names[max_items][max_name_len])
{
    enum { ACTION_COST = 2, HEAL_HP = 20, MONSTER_GOLD = 10, LOOT_ODDS = 4, LOOT_ID = 2 };
    Stats *stats = &player->stats; /* получает статистику героя для обновления после действия */
    player->stamina = player->stamina > ACTION_COST ? player->stamina - ACTION_COST : 0;
    if (entity->type == ENT_HEAL) {
        int missing = player->max_hp - player->hp;
        int gain = missing < HEAL_HP ? missing : HEAL_HP;
        player->hp += gain;
        if (stats->berries < INT_MAX) ++stats->berries; /* учитывает собранную ягоду даже при полном здоровье */
        snprintf(trip->event, EVENT_SIZE, "Ягоды восстановили %d HP.", gain);
        entity->type = ENT_NONE;
        return;
    }
    int hit = damage(player->attack, entity->defense);
    if (hit > stats->max_dealt) stats->max_dealt = hit; /* обновляет рекорд нанесённого урона */
    entity->hp -= hit;
    if (entity->hp > 0) {
        int reply = (entity->type == ENT_MONSTER || entity->type == ENT_BOSS) ? damage(entity->attack, player->defense) : 0;
        if (reply > stats->max_received) stats->max_received = reply; /* обновляет рекорд полученного урона */
        player->hp = player->hp > reply ? player->hp - reply : 0;
        snprintf(trip->event, EVENT_SIZE, "Удар по %c: %d. Осталось HP: %d. Потеря HP героя: %d.",
                 entity->type, hit, entity->hp, reply);
        return;
    }
    if ((entity->type == ENT_MONSTER || entity->type == ENT_BOSS) && stats->enemies < INT_MAX) { /* считает поверженных противников */
        ++stats->enemies; /* добавляет победу в общую статистику */
    } /* завершает учёт победы */
    if (entity->type == ENT_BOSS) {
        enum { GUARDIAN_GOLD = 100 };
        ++trip->victories;
        if (player->guardian_seals < INT_MAX) ++player->guardian_seals; /* выдаёт печать до предела её счётчика */
        player->gold += player->gold > INT_MAX - GUARDIAN_GOLD ? INT_MAX - player->gold : GUARDIAN_GOLD; /* начисляет награду без переполнения золота */
        snprintf(trip->event, EVENT_SIZE, "Хранитель побеждён! Печать и %d золота. Решётка открыта.", GUARDIAN_GOLD);
    } else if (entity->type == ENT_MONSTER) {
        ++trip->victories;
        player->gold += player->gold > INT_MAX - MONSTER_GOLD ? INT_MAX - player->gold : MONSTER_GOLD; /* начисляет золото за монстра до предела поля */
        const char *loot = "Трофея нет.";
        if (rand() % LOOT_ODDS == 0) {
            loot = store_item(player, LOOT_ID) ? names[LOOT_ID] : "Рюкзак полон!";
        }
        snprintf(trip->event, EVENT_SIZE, "Победа! +%d золота. %s", MONSTER_GOLD, loot);
    } else {
        ++trip->resources;
        int *gathered = entity->type == ENT_TREE ? &stats->wood : &stats->stone; /* выбирает счётчик добытого ресурса */
        if (*gathered < INT_MAX) ++*gathered; /* увеличивает счётчик добычи без переполнения */
        int id = entity->drop_item_id;
        snprintf(trip->event, EVENT_SIZE, "Добыто: %s. %s", names[id],
                 store_item(player, id) ? "Предмет в рюкзаке." : "Рюкзак полон!");
    }
    entity->type = ENT_NONE;
}
