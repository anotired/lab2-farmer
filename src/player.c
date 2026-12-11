#include "player.h"
#include "utils.h"
#include <string.h>
#include <stdlib.h>
#include <limits.h> /* задаёт границы целых чисел при расчёте времени и выносливости */

#define diary_file "diary.txt"
#define no_item (-1)
#define START_ATTACK 5
#define START_DEFENSE 2
#define START_HP 100
#define START_STAMINA 50

void set_default_names(char item_names[max_items][max_name_len])
{
    strcpy(item_names[0], "Пусто");
    strcpy(item_names[1], "Дерево");
    strcpy(item_names[2], "Камень");
    strcpy(item_names[3], "Семена");
    strcpy(item_names[4], "Кирка");
    strcpy(item_names[5], "Топор");
    strcpy(item_names[6], "Мотыга");
    strcpy(item_names[7], "Броня");
    strcpy(item_names[8], "Верстак");
    strcpy(item_names[9], "Печь");
}

void write_inventory(FILE *out, const int inventory[], char item_names[max_items][max_name_len])
{
    int i;

    for (i = 0; i < inventory_size; i++) {
        fprintf(out, "Слот %d: [%d] - %s\n", i, inventory[i], item_names[inventory[i]]);
    }
}

int load_item_names(char item_names[max_items][max_name_len], const char *filename)
{
    FILE *file;
    char line[line_size];
    int count = 0;

    file = fopen(filename, "r");
    if (file == NULL) {
        return 0;
    }

    while (count < max_items && fgets(line, line_size, file) != NULL) {
        remove_newline(line);
        if (strlen(line) > 0) {
            strncpy(item_names[count], line, max_name_len - 1);
            item_names[count][max_name_len - 1] = '\0';
        }
        count++;
    }

    fclose(file);
    return count;
}

static void remove_duplicates(int inventory[])
{
    int i;
    int j;

    for (i = 0; i < inventory_size; i++) {
        if (inventory[i] != item_empty) {
            for (j = i + 1; j < inventory_size; j++) {
                if (inventory[j] == inventory[i]) {
                    inventory[j] = item_empty;
                }
            }
        }
    }
}

static int find_item_id(char item_names[max_items][max_name_len], const char *name)
{
    int id;

    for (id = 0; id < max_items; id++) {
        if (strcmp(item_names[id], name) == 0) {
            return id;
        }
    }
    return no_item;
}

static int find_slots(const int inventory[], int item_id, int slots[])
{
    int i;
    int count = 0;

    for (i = 0; i < inventory_size; i++) {
        if (inventory[i] == item_id) {
            slots[count] = i;
            count++;
        }
    }
    return count;
}

static void write_diary_entry(FILE *out, const char *farmer_name, int day, int hour,
                       const int inventory[], char item_names[max_items][max_name_len])
{
    fprintf(out, "===== Запись дневника =====\n");
    fprintf(out, "Фермер: %s\n", farmer_name);
    fprintf(out, "Время: День %d, %02d:00\n", day, hour);
    fprintf(out, "Инвентарь:\n");
    write_inventory(out, inventory, item_names);
    fprintf(out, "\n");
}

void menu_search_item(const Player *player, char item_names[max_items][max_name_len])
{
    char name[max_name_len];
    int slots[inventory_size];
    int item_id;
    int count;
    int i;

    if (!read_text("Введите название предмета: ", name, max_name_len)) {
        return;
    }

    item_id = find_item_id(item_names, name);
    if (item_id == no_item) {
        printf("Предмета \"%s\" нет в каталоге.\n", name);
        return;
    }

    count = find_slots(player->inventory, item_id, slots);
    if (count == 0) {
        printf("Предмет \"%s\" (ID %d) есть в каталоге, но в рюкзаке его нет.\n", name, item_id);
        return;
    }

    printf("Предмет \"%s\" (ID %d) лежит в слотах:", name, item_id);
    for (i = 0; i < count; i++) {
        printf(" %d", slots[i]);
    }
    printf("\n");
}

void menu_diary(const Player *player, int day, int hour,
                char item_names[max_items][max_name_len])
{
    FILE *file;

    file = fopen(diary_file, "a");
    if (file == NULL) {
        printf("Ошибка: не удалось открыть файл %s для записи!\n", diary_file);
        return;
    }

    write_diary_entry(stdout, player->name, day, hour, player->inventory, item_names);
    write_diary_entry(file, player->name, day, hour, player->inventory, item_names);

    fclose(file);
    printf("Запись добавлена в %s\n", diary_file);
}


Farmhouse farmhouse_for_level(HouseLevel level) /* возвращает параметры сохранённого или нового уровня жилья */
{
    enum {
        NO_UPGRADE = 0, HUT_COST = 20, HOME_COST = 50, MANSION_COST = 100,
        TENT_COMFORT = 70, FULL_COMFORT = 100, NO_BONUS = 0,
        HOME_BONUS = 15, MANSION_BONUS = 30
    };
    const Farmhouse homes[HOUSE_LEVELS] = {
        [HOUSE_TENT] = {HOUSE_TENT, "Палатка", HUT_COST, TENT_COMFORT, NO_BONUS},
        [HOUSE_HUT] = {HOUSE_HUT, "Хижина", HOME_COST, FULL_COMFORT, NO_BONUS},
        [HOUSE_HOME] = {HOUSE_HOME, "Дом", MANSION_COST, FULL_COMFORT, HOME_BONUS},
        [HOUSE_MANSION] = {HOUSE_MANSION, "Особняк", NO_UPGRADE, FULL_COMFORT, MANSION_BONUS}
    };
    return homes[level];
}

void player_rest(Player *player)
{
    enum { PERCENT_BASE = 100 };
    player->hp = player->max_hp;
    long long rested = (long long)player->max_stamina * player->house.comfort_percent / PERCENT_BASE /* рассчитывает базовое восстановление без переполнения */
                       + player->house.morning_bonus; /* добавляет утренний бонус жилья */
    player->stamina = rested > INT_MAX ? INT_MAX : (int)rested; /* ограничивает запас значением, которое помещается в поле героя */
}

void menu_upgrade_house(Player *player)
{
    Farmhouse current = player->house;
    printf("Текущее жильё: %s. Золото: %d.\n", current.name, player->gold);
    if (current.level == HOUSE_MANSION) {
        puts("Жильё улучшено до максимального уровня.");
        return;
    }

    Farmhouse next = farmhouse_for_level(current.level + 1);
    printf("Следующий уровень: %s. Стоимость: %d золота.\n", next.name, current.upgrade_cost);
    if (player->gold < current.upgrade_cost) {
        puts("Недостаточно золота для улучшения.");
        return;
    }
    int confirm;
    if (read_int("Купить улучшение? 0 — нет, 1 — да", 0, 1, &confirm) && confirm) {
        player->gold -= current.upgrade_cost;
        player->house = next;
        printf("Жильё улучшено: %s. Осталось золота: %d.\n", next.name, player->gold);
    }
}

Player *player_create(void)
{
    Player initial = {
        .attack = START_ATTACK, .defense = START_DEFENSE,
        .hp = START_HP, .max_hp = START_HP,
        .stamina = START_STAMINA, .max_stamina = START_STAMINA,
        .inventory = {1, 2, 3, 4, 8, 2, 5, 7, 8, 1}
    };
    if (!read_text("Введите имя фермера: ", initial.name, sizeof(initial.name))) {
        return NULL;
    }
    Player *player = malloc(sizeof(*player));
    if (player == NULL) {
        puts("Не удалось выделить память для персонажа.");
        return NULL;
    }
    initial.house = farmhouse_for_level(HOUSE_TENT);
    initial.session_started = time(NULL); /* запоминает начало игры за нового героя */
    *player = initial;
    return player;
}

long long player_total_seconds(const Player *player) /* соединяет время текущей сессии с сохранённым итогом */
{ /* начинает расчёт времени героя */
    long long total = player->stats.played_seconds; /* берёт время прошлых сессий из статистики */
    time_t now = time(NULL); /* получает текущее реальное время */
    if (now == (time_t)-1 || player->session_started == (time_t)-1) return total; /* сохраняет прежний итог при ошибке часов */
    double elapsed = difftime(now, player->session_started); /* вычисляет длительность сессии в секундах */
    if (elapsed <= 0) return total; /* не уменьшает итог, если системные часы перевели назад */
    if (elapsed >= (double)(LLONG_MAX - total)) return LLONG_MAX; /* ограничивает итог диапазоном целого числа */
    return total + (long long)elapsed; /* возвращает накопленное время с новой сессией */
} /* завершает расчёт времени героя */

void player_print_stats(const Player *player) /* показывает накопленные показатели персонажа */
{ /* начинает вывод статистики */
    const Stats *stats = &player->stats; /* получает адрес статистики для чтения её полей */
    printf("\n===== Статистика: %s =====\n", player->name); /* выводит имя владельца статистики */
    printf("Шагов в походах: %d\n", stats->steps); /* показывает число успешных перемещений */
    printf("Добыто дерева: %d | Добыто камня: %d | Собрано ягод: %d\n", /* подписывает собранные ресурсы */
           stats->wood, stats->stone, stats->berries); /* передаёт три счётчика подстановки */
    printf("Побеждено противников: %d\n", stats->enemies); /* показывает число побед в бою */
    printf("Максимальный достигнутый этаж: %d\n", stats->deepest_floor); /* показывает рекорд глубины */
    printf("Максимальный урон за удар: нанесено %d | получено %d\n", /* подписывает рекорды урона за один удар */
           stats->max_dealt, stats->max_received); /* передаёт оба рекорда урона */
    if (stats->deepest_floor > 1) { /* определяет, завершал ли герой хотя бы один этаж */
        printf("Рекорд прохождения этажа: %lld сек.\n", stats->best_floor_seconds); /* показывает лучший результат, включая ноль секунд */
    } else { /* обрабатывает отсутствие законченных этажей */
        puts("Рекорд прохождения этажа: пока нет."); /* объясняет, почему время прохождения ещё не показано */
    } /* завершает проверку рекорда */
    printf("Общее время за героя: %lld сек.\n", player_total_seconds(player)); /* показывает время с учётом прошлых сессий */
} /* завершает вывод статистики */

void player_destroy(Player *player)
{
    if (player != NULL) {
        player_print_stats(player); /* показывает итог за героя перед освобождением памяти */
        printf("Память структуры по адресу %p освобождена\n", (void *)player);
        free(player);
    }
}

void player_card(const Player *player, int day, int hour,
                 char item_names[max_items][max_name_len])
{
    printf("\n===== Карточка: %s =====\n", player->name);
    printf("HP: %d/%d | Выносливость: %d/%d | Золото: %d\n",
           player->hp, player->max_hp, player->stamina, player->max_stamina, player->gold);
    printf("Жильё: %s | Восстановление выносливости: %d%% | Утренний бонус: +%d\n",
           player->house.name, player->house.comfort_percent, player->house.morning_bonus);
    printf("Атака: %d | Защита: %d\n", player->attack, player->defense);
    printf("Редкие трофеи — печати Хранителя: %d\n", player->guardian_seals);
    print_time(day, hour);
    write_inventory(stdout, player->inventory, item_names);
}

void menu_put_item(Player *player, char item_names[max_items][max_name_len])
{
    int slot, id;
    if (read_int("Номер слота", 0, inventory_size - 1, &slot) &&
        read_int("ID предмета", 0, max_item_id, &id)) {
        player->inventory[slot] = id;
        printf("В слот %d положен предмет: %s\n", slot, item_names[id]);
    }
}

void menu_drop_item(Player *player, char item_names[max_items][max_name_len])
{
    int slot;
    if (read_int("Номер слота", 0, inventory_size - 1, &slot)) {
        int id = player->inventory[slot];
        if (id == item_empty) {
            printf("Слот %d уже пуст.\n", slot);
        } else {
            printf("Выброшен предмет: %s\n", item_names[id]);
            player->inventory[slot] = item_empty;
        }
    }
}

void menu_remove_duplicates(Player *player, char item_names[max_items][max_name_len])
{
    puts("Инвентарь ДО:");
    write_inventory(stdout, player->inventory, item_names);
    remove_duplicates(player->inventory);
    puts("Инвентарь ПОСЛЕ:");
    write_inventory(stdout, player->inventory, item_names);
}
