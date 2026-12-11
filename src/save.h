#ifndef SAVE_H /* защищаем заголовок от повторного подключения */
#define SAVE_H /* отмечаем, что заголовок уже подключён */

#include "player.h" /* подключаем описание героя */
#include "utils.h" /* подключаем описание игровых часов */

#define PLAYER_SAVE_FILE "save.txt" /* задаём имя основного сохранения */

int player_save(const Player *player, const GameTime *clock); /* записываем героя и часы в основной файл */
int player_load(const char *filename, Player **player, GameTime *clock); /* читаем профиль и заменяем героя после проверки */

#endif /* заканчиваем защиту заголовка */
