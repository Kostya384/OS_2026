#ifndef INPUT_H
#define INPUT_H

// Чтение одной команды: 0, 1 a b или 2 x.
// 1 — команда корректна, 0 — EOF,
// -1 — неверная команда, -2 — ошибка read.
int read_command(int *command, int *a, int *b);

#endif
