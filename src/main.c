#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include "map.h"
#include "player.h"
#include "utils.h"

#define max_work_hours 24
typedef enum {
    MENU_EXIT, MENU_CREATE, MENU_CARD, MENU_INVENTORY, MENU_PUT, MENU_DROP,
    MENU_DEDUPLICATE, MENU_SEARCH, MENU_DIARY, MENU_UNPACK, MENU_ADVENTURE,
    MENU_TIME, MENU_UPGRADE_HOUSE
} MenuAction;

static void print_menu(const Player *player)
{
    puts("\n===== Весёлый фермер =====");
    if (player != NULL) {
        printf("Привет, %s!\n", player->name);
    }
    puts("[0] Выход\n[1] Создать / пересоздать персонажа\n"
         "[2] Карточка персонажа\n[3] Посмотреть инвентарь\n"
         "[4] Положить предмет в слот\n[5] Выбросить предмет\n"
         "[6] Устранить дубликаты\n[7] Найти предмет по названию\n"
         "[8] Записать состояние в дневник\n[9] Расшифровать карту (input.txt)\n"
         "[10] Отправиться в приключение\n[11] Время и режим дня\n[12] Улучшить жильё");
}

static void recreate_player(Player **player)
{
    int confirm;
    if (*player != NULL &&
        (!read_int("Удалить старого персонажа? 0 — нет, 1 — да", 0, 1, &confirm) ||
         !confirm)) {
        return;
    }
    Player *replacement = player_create();
    if (replacement != NULL) {
        player_destroy(*player);
        *player = replacement;
    }
}

static int needs_player(MenuAction action)
{
    return (action >= MENU_CARD && action <= MENU_DIARY) ||
           action == MENU_ADVENTURE || action == MENU_UPGRADE_HOUSE;
}

static void time_menu(GameTime *clock, Player *player)
{
    enum { BACK, SHOW_CLOCK, WAIT, SLEEP };
    int action;
    while (read_int("\n[0] Назад | [1] Часы | [2] Ждать | [3] Лечь спать",
                    BACK, SLEEP, &action) && action != BACK) {
        if (action == SHOW_CLOCK) {
            print_time(clock->day, clock->hour);
        } else if (action == WAIT) {
            int limit = hours_until_night(clock);
            int hours;
            if (limit == 0) {
                puts("Уже 02:00. Чтобы продолжить, нужно лечь спать.");
            } else if (read_int("Сколько часов ждать", 1, limit, &hours)) {
                advance_time(clock, hours);
                print_time(clock->day, clock->hour);
            }
        } else if (player == NULL) {
            puts("Сначала создайте персонажа в пункте [1].");
        } else {
            sleep_until_morning(clock);
            player_rest(player);
            puts("Вы отдохнули.");
            print_time(clock->day, clock->hour);
        }
    }
}

static void dispatch(MenuAction action, Player **player, GameTime *clock,
                     char item_names[max_items][max_name_len])
{
    Player *hero = *player;
    if (hero == NULL && needs_player(action)) {
        puts("Сначала создайте персонажа в пункте [1].");
        return;
    }
    switch (action) {
        case MENU_CREATE: recreate_player(player); break;
        case MENU_CARD: player_card(hero, clock->day, clock->hour, item_names); break;
        case MENU_INVENTORY: write_inventory(stdout, hero->inventory, item_names); break;
        case MENU_PUT: menu_put_item(hero, item_names); break;
        case MENU_DROP: menu_drop_item(hero, item_names); break;
        case MENU_DEDUPLICATE: menu_remove_duplicates(hero, item_names); break;
        case MENU_SEARCH: menu_search_item(hero, item_names); break;
        case MENU_DIARY: menu_diary(hero, clock->day, clock->hour, item_names); break;
        case MENU_UNPACK: menu_unpack_map(); break;
        case MENU_ADVENTURE: adventure(hero, clock, item_names); break;
        case MENU_TIME: time_menu(clock, hero); break;
        case MENU_UPGRADE_HOUSE: menu_upgrade_house(hero); break;
        case MENU_EXIT: break;
    }
}

int main(void)
{
    GameTime clock = {.day = 1, .hour = MORNING_HOUR};
    Player *player = NULL;
    char item_names[max_items][max_name_len];
    int choice;

    srand((unsigned int)time(NULL));
    set_default_names(item_names);
    int loaded = load_item_names(item_names, items_file);
    if (loaded < max_items) {
        printf("Предупреждение: загружено %d из %d названий из %s. "
               "Для остальных используются стандартные названия.\n",
               loaded, max_items, items_file);
    }
    while (!feof(stdin) && !ferror(stdin)) {
        print_menu(player);
        if (!read_int("Введите действие", MENU_EXIT, MENU_UPGRADE_HOUSE, &choice) ||
            choice == MENU_EXIT) {
            break;
        }
        dispatch((MenuAction)choice, &player, &clock, item_names);
    }
    player_destroy(player);
    puts("Вы вышли из игры");
    return 0;
}
