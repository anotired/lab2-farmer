#include "map.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <limits.h>

#define STEP_STAMINA 1
#define PORTAL_STAMINA 5
#define PORTAL_HOURS 1
#define GOLD_PER_FLOOR 10

void forest_free(Map *forest)
{
    int y;
    if (forest->cells != NULL) {
        for (y = 0; y < forest->height; y++) {
            free(forest->cells[y]);
        }
        free(forest->cells);
    }
    forest->cells = NULL;
    if (forest->entities != NULL) {
        printf("Память массива сущностей по адресу %p освобождена\n", (void *)forest->entities);
        free(forest->entities);
        forest->entities = NULL;
    }
}

static int populate_floor(Map *forest, const Player *player)
{
    enum { PERCENT = 100, HEAL_CHANCE = 4, MONSTER_CHANCE = 6 };
    int area = forest->width * forest->height;
    forest->entities = calloc((size_t)area, sizeof(*forest->entities));
    if (forest->entities == NULL) {
        return 0;
    }
    for (int i = 0; i < area; ++i) {
        int x = i % forest->width, y = i / forest->width;
        char tile = forest->cells[y][x];
        if (tile == forest_empty && (x != player->x || y != player->y)) {
            int roll = rand() % PERCENT;
            if (roll < HEAL_CHANCE) tile = ENT_HEAL;
            else if (roll < HEAL_CHANCE + MONSTER_CHANCE) tile = ENT_MONSTER;
        }
        if (tile == ENT_TREE || tile == ENT_ROCK || tile == ENT_HEAL || tile == ENT_MONSTER) {
            forest->entities[i] = entity_create((EntityType)tile, forest->distance + 1);
            forest->cells[y][x] = tile;
        }
    }
    return 1;
}

static void place_guardian(Map *forest, const Player *player)
{
    enum { GUARDIAN_INTERVAL = 3 };
    int floor = forest->distance + 1;
    if (floor % GUARDIAN_INTERVAL != 0) return;

    int area = forest->width * forest->height;
    int start = rand() % area;
    int placed = 0;
    for (int n = 0; n < area && placed < 2; ++n) {
        int i = (start + n) % area;
        int x = i % forest->width, y = i / forest->width;
        if ((player->x == x && player->y == y) || forest->cells[y][x] == forest_camp) continue;
        if (placed == 0) {
            forest->entities[i] = entity_create(ENT_BOSS, floor);
            forest->cells[y][x] = ENT_BOSS;
        } else {
            forest->entities[i] = (Entity){0};
            forest->cells[y][x] = forest_gate;
            forest->gate_x = x;
            forest->gate_y = y;
            forest->has_portal = 1;
        }
        ++placed;
    }
}

int forest_generate(Map *forest, Player *player)
{
    int x;
    int y;
    int camp_x;
    int camp_y;
    forest_free(forest);
    forest->width = forest_min_size + rand() % (forest_max_size - forest_min_size + 1);
    forest->height = forest_min_size + rand() % (forest_max_size - forest_min_size + 1);
    forest->crossings = 0;
    forest->has_portal = 0;
    forest->cells = calloc((size_t)forest->height, sizeof(*forest->cells));
    if (forest->cells == NULL) {
        return 0;
    }
    for (y = 0; y < forest->height; y++) {
        forest->cells[y] = malloc((size_t)forest->width * sizeof(**forest->cells));
        if (forest->cells[y] == NULL) {
            forest_free(forest);
            return 0;
        }
        for (x = 0; x < forest->width; x++) {
            forest->cells[y][x] = rand() % 100 < forest_obstacle_percent
                ? (rand() % 2 == 0 ? forest_tree : forest_rock) : forest_empty;
        }
    }
    player->x = rand() % forest->width;
    player->y = rand() % forest->height;
    camp_x = rand() % forest->width;
    camp_y = rand() % forest->height;
    /* Свободные строка и столбец связывают старт с лагерем и краями. */
    for (x = 0; x < forest->width; x++) {
        forest->cells[player->y][x] = forest_empty;
    }
    for (y = 0; y < forest->height; y++) {
        forest->cells[y][camp_x] = forest_empty;
    }
    forest->cells[camp_y][camp_x] = forest_camp;
    if (!populate_floor(forest, player)) return 0;
    place_guardian(forest, player);
    return 1;
}

void forest_draw(const Map *forest, const Player *player)
{
    int x;
    int y;
    printf("\nЛес %dx%d. Дальность от дома: %d. Переходов через край: %d.\n",
           forest->width, forest->height, forest->distance, forest->crossings);
    for (y = 0; y < forest->height; y++) {
        for (x = 0; x < forest->width; x++) {
            putchar(x == player->x && y == player->y ? forest_hero : forest->cells[y][x]);
        }
        putchar('\n');
    }
    puts("@ — герой, T — дерево, R — камень, ^ — лагерь, P — портал, + — ягоды, M — монстр, B — Хранитель, X — решётка.");
}

static int forest_place_portal(Map *forest, const Player *player)
{
    int total = forest->width * forest->height;
    int *queue = malloc((size_t)total * sizeof(*queue));
    unsigned char *seen = calloc((size_t)total, sizeof(*seen));
    const int dx[] = {0, -1, 0, 1};
    const int dy[] = {-1, 0, 1, 0};
    int head = 0;
    int tail = 0;
    int selected = -1;
    int count = 0;
    int i;
    if (queue == NULL || seen == NULL) {
        free(queue);
        free(seen);
        return 0;
    }
    queue[tail++] = player->y * forest->width + player->x;
    seen[queue[0]] = 1;
    while (head < tail) {
        int cell = queue[head++];
        int x = cell % forest->width;
        int y = cell / forest->width;
        if (forest->cells[y][x] == forest_empty &&
            (x != player->x || y != player->y)) {
            count++;
            if (rand() % count == 0) {
                selected = cell;
            }
        }
        for (i = 0; i < (int)(sizeof(dx) / sizeof(dx[0])); i++) {
            int nx = (x + dx[i] + forest->width) % forest->width;
            int ny = (y + dy[i] + forest->height) % forest->height;
            int next = ny * forest->width + nx;
            char tile = forest->cells[ny][nx];
            if (!seen[next] && tile != forest_tree && tile != forest_rock) {
                seen[next] = 1;
                queue[tail++] = next;
            }
        }
    }
    free(queue);
    free(seen);
    if (selected < 0) {
        return 0;
    }
    forest->cells[selected / forest->width][selected % forest->width] = forest_portal;
    forest->has_portal = 1;
    puts("Вы заблудились! В лесу появился портал P.");
    return 1;
}

int forest_move(Map *forest, Player *player, int dx, int dy)
{
    int x = player->x + dx;
    int y = player->y + dy;
    int crossed = x < 0 || x >= forest->width || y < 0 || y >= forest->height;
    x = (x + forest->width) % forest->width;
    y = (y + forest->height) % forest->height;
    if (forest->cells[y][x] == forest_gate) {
        puts("Решётка закрыта. Победите Хранителя B.");
        return 0;
    }
    if (forest->cells[y][x] == forest_tree || forest->cells[y][x] == forest_rock) {
        puts("Путь закрыт препятствием.");
        return 0;
    }
    player->x = x;
    player->y = y;
    if (crossed) {
        if (forest->crossings < INT_MAX) {
            forest->crossings++;
        }
        puts("Вы пересекли край и оказались на другой стороне того же леса.");
    }
    if (forest->cells[y][x] == forest_portal) {
        if (forest->distance < INT_MAX - 1) {
            forest->distance++;
        }
        if (!forest_generate(forest, player)) {
            return -1;
        }
        puts("Портал перенёс вас на новый участок леса.");
        return 1;
    }
    if (forest->crossings >= forest_portal_crossings && !forest->has_portal) {
        if (!forest_place_portal(forest, player)) {
            return -1;
        }
    }
    return 1;
}

int forest_act(Map *forest, Player *player, int dx, int dy, Trip *trip,
               char names[max_items][max_name_len], EntityType *action_type)
{
    int x = (player->x + dx + forest->width) % forest->width;
    int y = (player->y + dy + forest->height) % forest->height;
    Entity *target = &forest->entities[y * forest->width + x];
    EntityType type = target->type;
    *action_type = type;
    int moved = 1;
    if (type != ENT_NONE) {
        entity_interact(target, player, trip, names);
        if (target->type == ENT_NONE) forest->cells[y][x] = forest_empty;
        if (type == ENT_BOSS && target->type == ENT_NONE) {
            forest->cells[forest->gate_y][forest->gate_x] = forest_portal;
        }
        if (type == ENT_HEAL) moved = forest_move(forest, player, dx, dy);

    } else {
        moved = forest_move(forest, player, dx, dy);
    }
    return moved;
}

static int adventure_command(void)
{
    char line[line_size];
    char command;
    char extra;
    for (;;) {
        printf("W/A/S/D — движение, Q — домой из лагеря: ");
        if (!read_line(line, sizeof(line))) {
            return EOF;
        }
        if (sscanf(line, " %c %c", &command, &extra) == 1) {
            command = (char)toupper((unsigned char)command);
            if (strchr("WASDQ", command) != NULL && command != '\0') {
                return command;
            }
        }
        puts("Ошибка: введите одну команду W, A, S, D или Q.");
    }
}

static void destroy_map(Map *forest)
{
    forest_free(forest);
    printf("Память структуры по адресу %p освобождена\n", (void *)forest);
    free(forest);
}

static void pay_for_move(Player *player, GameTime *clock, int floor, int changed_floor)
{
    int cost = changed_floor ? PORTAL_STAMINA : STEP_STAMINA;
    player->stamina = player->stamina > cost ? player->stamina - cost : 0;
    if (changed_floor) {
        long long gold = player->gold + (long long)GOLD_PER_FLOOR * floor;
        player->gold = gold > INT_MAX ? INT_MAX : (int)gold;
        advance_time(clock, PORTAL_HOURS);
    }
}

static void record_trip(const Trip *trip, int day, int floor, const char *ending)
{
    FILE *diary = fopen("diary.txt", "a");
    if (diary == NULL) {
        puts("Не удалось открыть diary.txt для отчёта.");
        return;
    }
    fprintf(diary, "Поход: %s. День %d, этаж %d. Добыто ресурсов: %d. Побеждено монстров: %d.\n",
            ending, day, floor, trip->resources, trip->victories);
    if (fclose(diary) != 0) puts("Не удалось сохранить отчёт о походе.");
}

void adventure(Player *player, GameTime *clock, char names[max_items][max_name_len])
{
    if (player->hp == 0 || player->stamina == 0 || clock->hour == NIGHT_HOUR) {
        puts("Для похода нужны силы и время до 02:00. Сначала отдохните.");
        return;
    }
    Trip trip = {.event = "Начало похода."};
    Map *forest = calloc(1, sizeof(*forest));
    if (forest == NULL) {
        puts("Не удалось выделить память для леса.");
        return;
    }
    if (!forest_generate(forest, player)) {
        puts("Не удалось выделить память для леса.");
        destroy_map(forest);
        return;
    }
    time_t floor_started = time(NULL); /* начинает отсчёт времени первого этажа */
    Stats *stats = &player->stats; /* получает статистику героя для обновления в походе */
    if (stats->deepest_floor == 0) stats->deepest_floor = forest->distance + 1; /* учитывает первый посещённый этаж */
    for (;;) {
        printf("\nHP: %d/%d | Выносливость: %d/%d | Золото: %d | Этаж: %d | Время: %02d:00\n",
               player->hp, player->max_hp, player->stamina, player->max_stamina,
               player->gold, forest->distance + 1, clock->hour);
        forest_draw(forest, player);
        printf("Последнее событие: %s\n", trip.event);
        int command = adventure_command();
        if (command == EOF) {
            puts("\nВвод закрыт. Приключение завершено.");
            break;
        }
        if (command == 'Q') {
            if (forest->cells[player->y][player->x] == forest_camp) {
                record_trip(&trip, clock->day, forest->distance + 1, "возвращение");
                puts("Вы вернулись домой из лагеря.");
                break;
            }
            puts("Вернуться домой можно только из лагеря ^.");
            continue;
        }

        int dx = (command == 'D') - (command == 'A');
        int dy = (command == 'S') - (command == 'W');
        EntityType type;
        int previous_distance = forest->distance;
        int moved = forest_act(forest, player, dx, dy, &trip, names, &type);
        if (moved < 0) {
            puts("Не удалось выделить память. Приключение завершено.");
            break;
        }
        if (moved == 0) {
            snprintf(trip.event, EVENT_SIZE, "Проход закрыт.");
            continue;
        }
        if ((type == ENT_NONE || type == ENT_HEAL) && stats->steps < INT_MAX) { /* считает только действия с перемещением героя */
            ++stats->steps; /* учитывает шаг, сбор ягоды или вход в портал */
        } /* завершает учёт шагов */
        int changed_floor = forest->distance != previous_distance; /* определяет, перешёл ли герой на следующий этаж */
        if (changed_floor) { /* обновляет рекорды только после успешного перехода */
            time_t now = time(NULL); /* фиксирует конец старого и начало нового этажа */
            double elapsed = now == (time_t)-1 || floor_started == (time_t)-1 ? 0 : difftime(now, floor_started); /* считает секунды прохождения при доступных часах */
            long long seconds = elapsed >= (double)LLONG_MAX ? LLONG_MAX : (long long)(elapsed > 0 ? elapsed : 0); /* ограничивает время допустимым диапазоном */
            if (stats->deepest_floor <= 1 || seconds < stats->best_floor_seconds) { /* сравнивает время с предыдущим рекордом, если он есть */
                stats->best_floor_seconds = seconds; /* сохраняет первое или более быстрое прохождение */
            } /* завершает проверку рекорда скорости */
            if (forest->distance + 1 > stats->deepest_floor) stats->deepest_floor = forest->distance + 1; /* обновляет рекорд глубины */
            floor_started = now; /* запускает отсчёт времени нового этажа */
        } /* завершает учёт перехода */
        if (type == ENT_NONE) {
            snprintf(trip.event, EVENT_SIZE, "%s", changed_floor /* выбирает сообщение по результату перемещения */
                     ? "Переход на новый этаж." : "Шаг по лесу.");
            pay_for_move(player, clock, forest->distance + 1, changed_floor); /* применяет расход сил и награду за переход */
        }
        if (player->hp == 0 || player->stamina == 0 || clock->hour == NIGHT_HOUR) {
            record_trip(&trip, clock->day, forest->distance + 1, "эвакуация");
            puts(trip.event);
            sleep_until_morning(clock);
            player_rest(player);
            int fee = player->gold / 2;
            player->gold -= fee;
            printf("Герой упал без сил. Спасатели доставили его домой за %d золота.\n", fee);
            break;
        }
    }
    destroy_map(forest);
}
