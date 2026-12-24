# Лабораторная работа №4. Вариант 25 (функции №4 и №8)

Linux, язык C.

## Сборка

В каталоге lab4:

    make

Или без Makefile (четыре команды):

    gcc -std=c11 -Wall -Wextra -fPIC -shared lib1.c -o libfirst.so
    gcc -std=c11 -Wall -Wextra -fPIC -shared lib2.c -o libsecond.so
    gcc -std=c11 -Wall -Wextra program1.c input.c -L. -lfirst -Wl,-rpath,'$ORIGIN' -o program1
    gcc -std=c11 -Wall -Wextra program2.c input.c -ldl -o program2

program1 связан с libfirst.so при сборке, сама .so загружается динамическим
загрузчиком при запуске. program2 имеет явную загрузку через dlopen/dlsym/dlclose.

## Запуск

    ./program1
    ./program2

Для program2 запускать из каталога, где находятся обе библиотеки, поскольку
dlopen использует относительные пути ./libfirst.so и ./libsecond.so.

Команды (одна строка — одна команда):
- 1 a b — НОД положительных целых a и b.
- 2 x — преобразование целого x; в библиотеке 1 двоичная система,
  в библиотеке 2 троичная.
- 0 — смена библиотеки (только program2).
- Ctrl+D (EOF) — выход. Также можно подать команды через файл или канал.

Например:

    printf '1 48 18\n2 10\n0\n1 48 18\n2 10\n0\n2 10\n' | ./program2

Результат:

    0 - switch; 1 a b - gcd; 2 x - convert; Ctrl+D - exit
    Library 1: ./libfirst.so
    gcd = 6
    convert = 1010
    Library 2: ./libsecond.so
    gcd = 6
    convert = 101
    Library 1: ./libfirst.so
    convert = 1010

## Проверка загрузки

    readelf -d program1 | grep -E 'NEEDED|RUNPATH'
    readelf -d program2 | grep -E 'NEEDED|RUNPATH'
    printf '2 10\n0\n2 10\n0\n2 10\n' | LD_DEBUG=files ./program2

На Linux с разрешённым ptrace можно дополнительно посмотреть вызовы ядра:

    printf '2 10\n0\n2 10\n' | strace -e trace=openat,mmap,munmap ./program2

Ввод и вывод — read/write (snprintf и strtol работают со строками в памяти).
convert выделяет строку через malloc; обе программы освобождают её через free.

Чтобы получить program1 с другой реализацией без правок в исходнике, можно
вручную скомпоновать его со второй библиотекой:

    gcc -std=c11 -Wall -Wextra program1.c input.c -L. -lsecond -Wl,-rpath,'$ORIGIN' -o program1_second

Тогда ./program1_second будет использовать троичную систему с самого запуска,
но переключение командой 0 по-прежнему недоступно.
