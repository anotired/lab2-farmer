#ifndef UTILS_H
#define UTILS_H

#define line_size 256
#define HOURS_IN_DAY 24
#define MORNING_HOUR 8
#define NIGHT_HOUR 2

typedef struct GameTime {
    int day;
    int hour;
} GameTime;

void remove_newline(char *text);
int read_line(char *buffer, int size);
int read_int(const char *prompt, int min, int max, int *result);
int read_text(const char *prompt, char *buffer, int max_len);
int hours_until_night(const GameTime *clock);
void advance_time(GameTime *clock, int hours);
void sleep_until_morning(GameTime *clock);
void print_time(int day, int hour);
int unpack_line(const char *packed, char *result, int result_size);
int unpack_map_file(const char *in_name, const char *out_name);
void print_file(const char *filename);
void menu_unpack_map(void);

#endif
