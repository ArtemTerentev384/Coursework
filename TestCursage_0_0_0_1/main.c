#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <locale.h>

#define ARCHIVE_LIMIT 20

typedef struct {
    int h;
    int m;
    char node[32];
    int updates;
    int failures;
} Event;

Event* archive = NULL;
int archive_count = 0;
int archive_capacity = 0;

Event buffer[ARCHIVE_LIMIT];
int buffer_count = 0;

int total_received = 0;
int total_discarded = 0;
int total_archived = 0;

int is_duplicate(Event* arr, int count, Event* target) {
    for (int i = 0; i < count; i++) {
        if (strcmp(arr[i].node, target->node) == 0 && arr[i].updates == target->updates) {
            return 1;
        }
    }
    return 0;
}

void add_to_archive(Event e) {
    if (is_duplicate(archive, archive_count, &e)) {
        total_discarded++;
        printf(" [!] Запись отклонена (дубликат): %s, updates=%d\n", e.node, e.updates);
    }
    else {
        if (archive_count >= archive_capacity) {
            archive_capacity = (archive_capacity == 0) ? 10 : archive_capacity * 2;
            archive = realloc(archive, archive_capacity * sizeof(Event));
        }
        archive[archive_count++] = e;
        total_archived++;
        printf(" [+] Запись добавлена в архив: %s, updates=%d\n", e.node, e.updates);
    }
}

void flush_buffer() {
    printf("\n--- СРАБОТАЛ РЕГЛАМЕНТ АРХИВАЦИИ (%d сообщений) ---\n", ARCHIVE_LIMIT);
    for (int i = 0; i < buffer_count; i++) {
        add_to_archive(buffer[i]);
    }
    buffer_count = 0;
}

void push_event(Event e) {
    buffer[buffer_count++] = e;
    total_received++;
    printf("Получено: %02d:%02d | %-10s | upd:%-4d | fail:%d\n",
        e.h, e.m, e.node, e.updates, e.failures);

    if (buffer_count == ARCHIVE_LIMIT) {
        flush_buffer();
    }
}

void print_event(Event e) {
    printf("  %02d:%02d | Узел: %-12s | Updates: %-5d | Failures: %d\n",
        e.h, e.m, e.node, e.updates, e.failures);
}

void user_search() {
    if (archive_count == 0) {
        printf("\nАрхив пуст. Нечего искать.\n");
        return;
    }

    int choice;
    printf("\n--- ПОИСК ПО ЗАДАНИЮ ---\n");
    printf("1. Найти запись с МАКСИМАЛЬНЫМ основным показателем (updates)\n");
    printf("2. Найти все записи с указанным значением updates\n");
    printf("Выбор: ");
    scanf_s("%d", &choice);

    if (choice == 1) {
        int max_idx = 0;
        for (int i = 1; i < archive_count; i++) {
            if (archive[i].updates > archive[max_idx].updates) {
                max_idx = i;
            }
        }
        printf("\nРезультат поиска (максимум):\n");
        print_event(archive[max_idx]);
    }
    else if (choice == 2) {
        int target;
        printf("Введите значение updates для поиска: ");
        scanf_s("%d", &target);
        int found = 0;
        printf("\nРезультаты поиска:\n");
        for (int i = 0; i < archive_count; i++) {
            if (archive[i].updates == target) {
                print_event(archive[i]);
                found++;
            }
        }
        if (!found) printf("Записей с updates = %d не найдено.\n", target);
    }
}

void user_sort() {
    if (archive_count < 2) {
        printf("\nНедостаточно данных для сортировки.\n");
        return;
    }

    int dir;
    printf("\n--- СОРТИРОВКА (по основному показателю updates) ---\n");
    printf("1. По возрастанию (как в задании)\n");
    printf("2. По убыванию\n");
    printf("Выбор: ");
    scanf_s("%d", &dir);

    for (int i = 0; i < archive_count - 1; i++) {
        for (int j = 0; j < archive_count - i - 1; j++) {
            int need_swap = 0;
            if (dir == 1 && archive[j].updates > archive[j + 1].updates) need_swap = 1;
            if (dir == 2 && archive[j].updates < archive[j + 1].updates) need_swap = 1;

            if (need_swap) {
                Event temp = archive[j];
                archive[j] = archive[j + 1];
                archive[j + 1] = temp;
            }
        }
    }

    printf("\nАрхив после сортировки:\n");
    for (int i = 0; i < archive_count; i++) {
        print_event(archive[i]);
    }
}

void show_stats() {
    printf("\n=== СТАТИСТИКА ===\n");
    printf("Всего получено: %d\n", total_received);
    printf("Отброшено (дубликаты): %d\n", total_discarded);
    printf("Записано в архив: %d\n", total_archived);
    printf("В буфере сейчас: %d / %d\n", buffer_count, ARCHIVE_LIMIT);
    printf("==================\n");
}

void show_archive() {
    if (archive_count == 0) {
        printf("\nАрхив пуст.\n");
        return;
    }
    printf("\n--- СОДЕРЖИМОЕ АРХИВА (%d записей) ---\n", archive_count);
    for (int i = 0; i < archive_count; i++) {
        printf("%2d. ", i + 1);
        print_event(archive[i]);
    }
}

void generate_data() {
    int n;
    printf("Сколько сообщений сгенерировать? (например, 25 для проверки архивации): ");
    scanf_s("%d", &n);

    const char* nodes[] = { "dns1.local", "dns2.local", "dns3.local", "dns4.local" };

    for (int i = 0; i < n; i++) {
        Event e;
        e.h = rand() % 24;
        e.m = rand() % 60;
        strcpy_s(e.node, sizeof(e.node), nodes[rand() % 4]);
        e.updates = rand() % 50 + 1;
        e.failures = rand() % 10;
        push_event(e);
    }
    printf("\nСгенерировано %d сообщений.\n", n);
}

void manual_input() {
    Event e;
    printf("\nВведите данные события:\n");
    printf("Часы (0-23): "); scanf_s("%d", &e.h);
    printf("Минуты (0-59): "); scanf_s("%d", &e.m);
    printf("Имя узла (без пробелов): "); scanf_s("%31s", e.node);
    printf("Updates (основной показатель): "); scanf_s("%d", &e.updates);
    printf("Failures: "); scanf_s("%d", &e.failures);
    push_event(e);
}

int main() {
    setlocale(LC_ALL, "Russian");
    srand(time(NULL));
    int choice;

    while (1) {
        printf("\n================ МЕНЮ (Вариант 70: DNS-репликация) ================\n");
        printf("1. Сгенерировать тестовые данные (автоматически)\n");
        printf("2. Добавить событие вручную\n");
        printf("3. Показать содержимое архива\n");
        printf("4. ПОИСК (требование задания)\n");
        printf("5. СОРТИРОВКА (требование задания)\n");
        printf("6. Статистика (доп. требование)\n");
        printf("7. Принудительно архивировать буфер (сбросить остатки)\n");
        printf("0. Выход\n");
        printf("Выберите действие: ");
        scanf_s("%d", &choice);

        switch (choice) {
        case 1: generate_data(); break;
        case 2: manual_input(); break;
        case 3: show_archive(); break;
        case 4: user_search(); break;
        case 5: user_sort(); break;
        case 6: show_stats(); break;
        case 7:
            if (buffer_count > 0) flush_buffer();
            else printf("Буфер пуст.\n");
            break;
        case 0:
            printf("Выход из программы.\n");
            free(archive);
            return 0;
        default:
            printf("Неверный ввод. Попробуйте снова.\n");
        }
    }
    return 0;
}
