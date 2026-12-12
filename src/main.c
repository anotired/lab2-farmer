#include <ctype.h> /* разбираем буквенные команды и пробелы */
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include "map.h"
#include "player.h"
#include "save.h" /* подключаем сохранение и загрузку героя */
#include "utils.h"

#define max_work_hours 24
typedef enum {
    MENU_EXIT, MENU_CREATE, MENU_CARD, MENU_INVENTORY, MENU_PUT, MENU_DROP,
    MENU_DEDUPLICATE, MENU_SEARCH, MENU_DIARY, MENU_UNPACK, MENU_ADVENTURE,
    MENU_TIME, MENU_UPGRADE_HOUSE, /* сохраняем номера существующих действий */
    MENU_SAVE, MENU_LOAD, MENU_STATS /* добавляем команды сохранения, загрузки и статистики */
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
         "[10] Отправиться в приключение\n[11] Время и режим дня\n[12] Улучшить жильё\n" /* сохраняем прежние пункты меню */
         "[S] Сохранить персонажа\n[L] Загрузить персонажа\n[P] Показать статистику"); /* показываем новые буквенные команды */
}

static MenuAction read_menu_action(void) /* принимаем номер старого пункта или букву новой команды */
{ /* начинаем чтение выбора */
    char line[line_size]; /* готовим буфер для введённой строки */
    for (;;) { /* повторяем запрос при неверном выборе */
        printf("Введите действие (0-12, S/L/P): "); /* подсказываем допустимые команды */
        if (!read_line(line, sizeof(line))) return MENU_EXIT; /* завершаем меню при закрытии ввода */
        char command, extra; /* храним команду и возможный лишний символ */
        if (sscanf(line, " %c %c", &command, &extra) == 1) { /* проверяем ввод одной буквы */
            switch (toupper((unsigned char)command)) { /* приводим букву к общему регистру */
                case 'S': return MENU_SAVE; /* выбираем запись текущего героя */
                case 'L': return MENU_LOAD; /* выбираем чтение сохранения */
                case 'P': return MENU_STATS; /* выбираем просмотр статистики */
            } /* заканчиваем разбор буквенной команды */
        } /* переходим к проверке числового варианта */
        char *end; /* сохраняем позицию после числа */
        long value = strtol(line, &end, 10); /* читаем номер пункта без риска переполнить целое поле */
        if (end != line && value >= MENU_EXIT && value <= MENU_UPGRADE_HOUSE) { /* принимаем известные номера */
            while (isspace((unsigned char)*end)) ++end; /* пропускаем конечные пробелы */
            if (*end == '\0') return (MenuAction)value; /* возвращаем команду, если лишних символов нет */
        } /* заканчиваем проверку номера */
        puts("Ошибка: введите число от 0 до 12 или команду S, L, P."); /* объясняем, как исправить ввод */
    } /* возвращаемся к запросу команды */
} /* заканчиваем чтение выбора */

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
           action == MENU_ADVENTURE || action == MENU_UPGRADE_HOUSE || /* сохраняем проверку похода и жилья */
           action == MENU_SAVE || action == MENU_STATS; /* для записи и просмотра статистики нужен герой */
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
        case MENU_SAVE: player_save(hero, clock); break; /* записываем героя и часы в основной файл */
        case MENU_LOAD: player_load(PLAYER_SAVE_FILE, player, clock); break; /* загружаем основной файл в меню фермы */
        case MENU_STATS: player_print_stats(hero); break; /* выводим статистику созданного героя */
        case MENU_EXIT: break;
    }
}

int main(int argc, char *argv[]) /* принимаем необязательное имя сохранения при запуске */
{
    if (argc > 2) { /* проверяем число аргументов запуска */
        fprintf(stderr, "Использование: %s [файл сохранения]\n", argv[0]); /* показываем ожидаемую команду */
        return EXIT_FAILURE; /* завершаемся при лишних аргументах */
    } /* заканчиваем проверку аргументов */
    GameTime clock = {.day = 1, .hour = MORNING_HOUR};
    Player *player = NULL;
    char item_names[max_items][max_name_len];

    srand((unsigned int)time(NULL));
    set_default_names(item_names);
    int loaded = load_item_names(item_names, items_file);
    if (loaded < max_items) {
        printf("Предупреждение: загружено %d из %d названий из %s. "
               "Для остальных используются стандартные названия.\n",
               loaded, max_items, items_file);
    }
    if (argc == 2) player_load(argv[1], &player, &clock); /* пробуем загрузить указанный файл перед открытием меню */
    while (!feof(stdin) && !ferror(stdin)) {
        print_menu(player);
        MenuAction choice = read_menu_action(); /* читаем буквенный или числовой пункт */
        if (choice == MENU_EXIT) { /* выходим из цикла после команды завершения */
            break;
        }
        dispatch(choice, &player, &clock, item_names); /* передаём выбранное действие обработчику меню */
    }
    player_destroy(player);
    puts("Вы вышли из игры");
    return 0;
}
