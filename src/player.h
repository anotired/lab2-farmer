#ifndef PLAYER_H
#define PLAYER_H

#include <stdio.h>
#include <time.h> /* объявляет тип системного времени сессии */

#define inventory_size 10
#define max_item_id 9
#define item_empty 0
#define max_items 10
#define max_name_len 32
#define items_file "items.txt"

typedef enum HouseLevel {
    HOUSE_TENT, HOUSE_HUT, HOUSE_HOME, HOUSE_MANSION, HOUSE_LEVELS
} HouseLevel;

typedef struct Farmhouse {
    HouseLevel level;
    const char *name;
    int upgrade_cost;
    int comfort_percent;
    int morning_bonus;
} Farmhouse;

typedef struct Stats { /* объединяет накопленные показатели героя */
    int steps; /* считает успешные шаги в походах */
    int wood; /* считает добытые деревья */
    int stone; /* считает добытые камни */
    int berries; /* считает собранные ягоды */
    int enemies; /* считает побеждённых врагов, включая хранителей */
    int deepest_floor; /* хранит наибольший посещённый этаж */
    int max_dealt; /* хранит максимальный нанесённый урон за удар */
    int max_received; /* хранит максимальный полученный урон за удар */
    long long best_floor_seconds; /* хранит рекорд прохождения этажа в секундах */
    long long played_seconds; /* хранит время игры в прошлых сессиях */
} Stats; /* завершает описание статистики */

typedef struct Player {
    char name[max_name_len];
    int hp, max_hp;
    int stamina, max_stamina;
    int gold;
    int attack, defense;
    int guardian_seals;
    int x, y;
    int inventory[inventory_size];
    Farmhouse house;
    Stats stats; /* хранит статистику этого героя */
    time_t session_started; /* хранит время начала текущей сессии героя */
} Player;

Player *player_create(void);
void player_destroy(Player *player);
Farmhouse farmhouse_for_level(HouseLevel level); /* восстанавливает жильё по номеру уровня */
long long player_total_seconds(const Player *player); /* считает время всех сессий героя */
void player_print_stats(const Player *player); /* выводит статистику героя */
void player_rest(Player *player);
void menu_upgrade_house(Player *player);
void player_card(const Player *player, int day, int hour,
                 char item_names[max_items][max_name_len]);
void menu_put_item(Player *player, char item_names[max_items][max_name_len]);
void menu_drop_item(Player *player, char item_names[max_items][max_name_len]);
void menu_remove_duplicates(Player *player, char item_names[max_items][max_name_len]);
void set_default_names(char item_names[max_items][max_name_len]);
void write_inventory(FILE *out, const int inventory[], char item_names[max_items][max_name_len]);
int load_item_names(char item_names[max_items][max_name_len], const char *filename);



void menu_search_item(const Player *player, char item_names[max_items][max_name_len]);
void menu_diary(const Player *player, int day, int hour, char item_names[max_items][max_name_len]);

#endif
