#define _POSIX_C_SOURCE 200809L /* открываем объявления функций временного файла на линуксе */
#include "save.h" /* подключаем интерфейс сохранений */
#include <ctype.h> /* проверяем пробельные символы */
#include <errno.h> /* различаем отсутствие файла и ошибки чтения */
#include <limits.h> /* узнаём границы числовых типов */
#include <stdlib.h> /* подключаем выделение памяти и разбор чисел */
#include <string.h> /* сравниваем и проверяем строки */
#include <unistd.h> /* закрываем дескриптор при ошибке создания потока */

#define SAVE_HEADER "FARMER 1" /* обозначаем первую версию формата сохранения */

static int write_profile(FILE *file, const Player *player, const GameTime *clock) /* записываем поля в порядке чтения */
{ /* начинаем запись профиля */
    const Stats *stats = &player->stats; /* получаем адрес статистики героя */
    const int fields[] = { /* собираем числовые поля профиля и времени */
        player->hp, player->max_hp, player->stamina, player->max_stamina, /* записываем здоровье и выносливость */
        player->gold, player->attack, player->defense, player->guardian_seals, /* записываем золото, боевые параметры и печати */
        player->house.level, clock->day, clock->hour /* записываем уровень жилья, игровой день и час */
    }; /* завершаем список основных полей */
    const int counters[] = { /* собираем счётчики и рекорды */
        stats->steps, stats->wood, stats->stone, stats->berries, /* записываем шаги и сбор объектов */
        stats->enemies, stats->deepest_floor, stats->max_dealt, stats->max_received /* записываем победы, глубину и урон */
    }; /* завершаем список полей статистики */

    if (fprintf(file, "%s\n%s\n", SAVE_HEADER, player->name) < 0) return 0; /* пишем версию и имя отдельными строками */
    for (size_t i = 0; i < sizeof(fields) / sizeof(fields[0]); ++i) { /* перебираем основные поля в заданном порядке */
        if (fprintf(file, "%d\n", fields[i]) < 0) return 0; /* пишем число и проверяем результат */
    } /* заканчиваем запись основных полей */
    for (int i = 0; i < inventory_size; ++i) { /* перебираем все слоты рюкзака */
        if (fprintf(file, "%d\n", player->inventory[i]) < 0) return 0; /* сохраняем идентификатор предмета в слоте */
    } /* заканчиваем запись рюкзака */
    for (size_t i = 0; i < sizeof(counters) / sizeof(counters[0]); ++i) { /* перебираем значения статистики */
        if (fprintf(file, "%d\n", counters[i]) < 0) return 0; /* сохраняем значение на отдельной строке */
    } /* заканчиваем запись счётчиков */
    return fprintf(file, "%lld\n%lld\n", stats->best_floor_seconds, player_total_seconds(player)) >= 0; /* сохраняем рекорд этажа и время всех сессий */
} /* заканчиваем формирование профиля */

static int read_save_line(FILE *file, char *line, int capacity) /* читаем полную строку заданного размера */
{ /* начинаем чтение строки */
    if (fgets(line, capacity, file) == NULL || strchr(line, '\n') == NULL) return 0; /* отклоняем отсутствующие и обрезанные строки */
    remove_newline(line); /* убираем символы конца строки */
    return 1; /* сообщаем, что строка прочитана */
} /* заканчиваем чтение строки */

static int read_number(FILE *file, long long *result) /* читаем одно неотрицательное число */
{ /* начинаем проверку числового поля */
    char line[line_size]; /* выделяем буфер для строки */
    char *end; /* храним указатель на конец распознанного числа */
    if (!read_save_line(file, line, sizeof(line))) return 0; /* отклоняем неполную строку */
    errno = 0; /* очищаем признак предыдущей ошибки */
    long long value = strtoll(line, &end, 10); /* разбираем десятичное число с проверкой границ */
    if (errno == ERANGE || end == line || value < 0) return 0; /* отклоняем переполнение, пустой ввод и отрицательное число */
    while (isspace((unsigned char)*end)) ++end; /* пропускаем пробелы после числа */
    if (*end != '\0') return 0; /* отклоняем лишние символы в числовом поле */
    *result = value; /* возвращаем проверенное значение через указатель */
    return 1; /* сообщаем об успешном чтении числа */
} /* заканчиваем проверку числового поля */

static int read_int_field(FILE *file, int *field) /* читаем поле, которое должно помещаться в целый тип */
{ /* начинаем проверку границы поля */
    long long value; /* принимаем число в более широкий тип */
    if (!read_number(file, &value) || value > INT_MAX) return 0; /* отклоняем числа за пределами поля */
    *field = (int)value; /* записываем значение после проверки границы */
    return 1; /* сообщаем об успешном чтении поля */
} /* заканчиваем чтение целого поля */

static int read_profile(FILE *file, Player *player, GameTime *clock) /* читаем все данные во временный профиль */
{ /* начинаем разбор сохранения */
    char header[line_size]; /* выделяем буфер для строки версии */
    char name[max_name_len + 2]; /* оставляем место для перевода строки и нулевого символа */
    int house_level; /* временно храним числовой уровень жилья */
    Stats *stats = &player->stats; /* получаем адрес статистики временного героя */
    int *fields[] = { /* перечисляем адреса полей в порядке записи */
        &player->hp, &player->max_hp, &player->stamina, &player->max_stamina, /* указываем поля здоровья и выносливости */
        &player->gold, &player->attack, &player->defense, &player->guardian_seals, /* указываем поля золота, боя и печатей */
        &house_level, &clock->day, &clock->hour /* указываем поля жилья и игровых часов */
    }; /* заканчиваем список основных полей */
    int *counters[] = { /* перечисляем адреса полей статистики в порядке записи */
        &stats->steps, &stats->wood, &stats->stone, &stats->berries, /* указываем шаги и счётчики сбора */
        &stats->enemies, &stats->deepest_floor, &stats->max_dealt, &stats->max_received /* указываем победы, глубину и урон */
    }; /* заканчиваем список полей статистики */

    if (!read_save_line(file, header, sizeof(header)) || strcmp(header, SAVE_HEADER) != 0) return 0; /* принимаем только известный формат */
    if (!read_save_line(file, name, sizeof(name))) return 0; /* считываем имя вместе с переводом строки */
    if (name[0] == '\0' || strlen(name) >= sizeof(player->name)) return 0; /* проверяем длину имени */
    strcpy(player->name, name); /* переносим проверенное имя в профиль */
    for (size_t i = 0; i < sizeof(fields) / sizeof(fields[0]); ++i) { /* перебираем все основные поля */
        if (!read_int_field(file, fields[i])) return 0; /* проверяем очередное значение */
    } /* заканчиваем чтение основных полей */
    for (int i = 0; i < inventory_size; ++i) { /* читаем значения слотов по порядку */
        if (!read_int_field(file, &player->inventory[i]) || player->inventory[i] > max_item_id) return 0; /* отклоняем неизвестные предметы */
    } /* заканчиваем чтение рюкзака */
    for (size_t i = 0; i < sizeof(counters) / sizeof(counters[0]); ++i) { /* перебираем все счётчики */
        if (!read_int_field(file, counters[i])) return 0; /* проверяем очередной счётчик */
    } /* заканчиваем чтение счётчиков */
    if (!read_number(file, &stats->best_floor_seconds) || !read_number(file, &stats->played_seconds)) return 0; /* читаем оба показателя реального времени */
    if (fgetc(file) != EOF || ferror(file)) return 0; /* проверяем конец файла и ошибки чтения */

    if (house_level >= HOUSE_LEVELS || clock->day < 1 || clock->hour >= HOURS_IN_DAY) return 0; /* проверяем допустимость жилья и часов */
    player->house = farmhouse_for_level((HouseLevel)house_level); /* восстанавливаем настройки жилья по уровню */
    if (player->max_hp == 0 || player->hp > player->max_hp) return 0; /* проверяем границы здоровья */
    if (player->max_stamina == 0 || player->stamina > (long long)player->max_stamina + player->house.morning_bonus) return 0; /* учитываем утреннюю выносливость сверх максимума */
    return 1; /* сообщаем, что профиль можно загрузить */
} /* заканчиваем разбор сохранения */

int player_save(const Player *player, const GameTime *clock) /* сохраняем профиль через временный файл */
{ /* начинаем сохранение */
    char temporary[] = PLAYER_SAVE_FILE ".tmp.XXXXXX"; /* задаём шаблон имени в каталоге основного файла */
    int descriptor = mkstemp(temporary); /* создаём отдельный временный файл для этой записи */
    if (descriptor == -1) { /* проверяем возможность создать файл */
        puts("Не удалось создать файл сохранения."); /* сообщаем об ошибке записи */
        return 0; /* завершаем попытку сохранения */
    } /* заканчиваем проверку создания файла */
    FILE *file = fdopen(descriptor, "w"); /* открываем текстовый поток на созданном файле */
    if (file == NULL) { /* проверяем, удалось ли получить поток */
        close(descriptor); /* закрываем дескриптор при ошибке */
        remove(temporary); /* удаляем незаписанный временный файл */
        puts("Не удалось открыть файл сохранения для записи."); /* сообщаем об ошибке открытия */
        return 0; /* завершаем попытку записи */
    } /* заканчиваем проверку потока */

    int written = write_profile(file, player, clock); /* записываем состояние во временный файл */
    if (fclose(file) != 0) written = 0; /* учитываем ошибки сброса буфера на диск */
    if (!written || rename(temporary, PLAYER_SAVE_FILE) != 0) { /* заменяем старый файл только после успешной записи */
        remove(temporary); /* убираем временный файл после ошибки */
        puts("Не удалось записать сохранение."); /* сообщаем, что сохранить профиль не получилось */
        return 0; /* возвращаем признак ошибки */
    } /* заканчиваем проверку записи */
    printf("Персонаж сохранён в %s.\n", PLAYER_SAVE_FILE); /* подтверждаем успешное сохранение */
    return 1; /* возвращаем признак успеха */
} /* заканчиваем сохранение */

int player_load(const char *filename, Player **player, GameTime *clock) /* заменяем героя только после успешного чтения */
{ /* начинаем загрузку */
    FILE *file = fopen(filename, "r"); /* открываем указанный файл для чтения */
    if (file == NULL) { /* обрабатываем отсутствие файла и другие ошибки открытия */
        const char *reason = errno == ENOENT ? "файл не найден" : "не удалось открыть файл"; /* выбираем понятное объяснение */
        printf("Загрузка из %s: %s.\n", filename, reason); /* показываем путь и причину ошибки */
        return 0; /* оставляем текущие данные героя и часов */
    } /* заканчиваем проверку открытия */
    Player loaded = {0}; /* готовим временного героя с нулевыми полями */
    GameTime loaded_clock = {0}; /* готовим временные игровые часы */
    int valid = read_profile(file, &loaded, &loaded_clock); /* читаем профиль и проверяем его поля */
    if (fclose(file) != 0) valid = 0; /* закрываем файл и учитываем ошибку закрытия */
    if (!valid) { /* оставляем прежнего героя при повреждении файла */
        printf("Файл сохранения %s повреждён или имеет неизвестный формат.\n", filename); /* объясняем отказ в загрузке */
        return 0; /* возвращаем признак ошибки */
    } /* заканчиваем проверку формата */
    Player *replacement = malloc(sizeof(*replacement)); /* выделяем память под проверенный профиль */
    if (replacement == NULL) { /* проверяем выделение памяти */
        puts("Не удалось выделить память для загруженного персонажа."); /* сообщаем о нехватке памяти */
        return 0; /* сохраняем прежний профиль при ошибке */
    } /* заканчиваем проверку выделения */
    loaded.session_started = time(NULL); /* начинаем отсчёт времени новой сессии */
    *replacement = loaded; /* копируем данные в выделенную память */
    player_destroy(*player); /* выводим итоговую статистику и освобождаем прежнего героя */
    *player = replacement; /* передаём новый адрес вызывающей функции */
    *clock = loaded_clock; /* подменяем часы значениями из файла */
    printf("Персонаж %s загружен из %s.\n", replacement->name, filename); /* подтверждаем загрузку */
    return 1; /* возвращаем признак успеха */
} /* заканчиваем загрузку */
