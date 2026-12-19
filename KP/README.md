# Курсовой проект по операционным системам

Кочев А.А., М8О-208БВ-25

## Job DAGs

Базовое задание. Планировщик считывает задания из INI-файла, проверяет граф на отсутствие циклов, связность, наличие начальных и конечных заданий. Задания запускаются последовательно в порядке зависимостей. При ошибке выполнение прекращается.

Язык C, Windows API.

## Сборка и запуск

В Developer Command Prompt для Visual Studio из папки KP:

```bat
cl /TC main.c /Fe:KP.exe
KP.exe
```

По умолчанию программа читает config.ini из рабочего каталога. Можно передать путь к другому конфигурационному файлу аргументом командной строки.

## Тесты

```bat
KP.exe tests\valid.ini
KP.exe tests\cycle.ini
KP.exe tests\disconnected.ini
KP.exe tests\failed.ini
```

| Файл | Проверка | Результат |
| --- | --- | --- |
| valid.ini | Корректный граф | All jobs completed successfully (код 0) |
| cycle.ini | Цикл в графе | Error: graph contains a cycle (код 1) |
| disconnected.ini | Несвязный граф | Error: graph is not connected (код 1) |
| failed.ini | Ошибка второго задания | Job failed. DAG stopped. (код 1) |

Отчёт находится в файле 208_Кочев_КП.pdf.
