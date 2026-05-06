#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <semaphore.h>
#include <unistd.h>
#include <time.h>
#include <string.h>

#define START_HOUR 6
#define END_HOUR 22
#define TOTAL_MINUTES ((END_HOUR - START_HOUR) * 60)

#define WATER_DURATION 30
#define MIN_GAP 60
#define SIM_SPEED 50

#define MOISTURE_THRESHOLD 70
#define NUM_SECTIONS 5

sem_t water;
pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;
int current_time = 0;

typedef struct {
    char name[20];
    int sessions;
    int moisture;
    int humidity;
} Section;

void sleep_sim(int min) {
    usleep(min * SIM_SPEED * 1000);

    pthread_mutex_lock(&lock);
    current_time += min;
    pthread_mutex_unlock(&lock);
}

int get_time() {
    pthread_mutex_lock(&lock);
    int t = current_time;
    pthread_mutex_unlock(&lock);
    return t;
}

void print_time(int min) {
    int total = START_HOUR * 60 + min;
    printf("%02d:%02d", total / 60, total % 60);
}

// Rain simulation
int is_raining() {
    return rand() % 10 == 0; // 10% chance
}

// Moisture update
int update_moisture(Section *s) {
    int change = (rand() % 21) - 10;
    s->moisture += change;

    if (s->moisture < 0) s->moisture = 0;
    if (s->moisture > 100) s->moisture = 100;

    return s->moisture;
}

int greenhouse_sessions(int humidity) {
    return (humidity > 60) ? 1 : 2;
}

void *watering(void *arg) {
    Section *s = (Section *)arg;

    int required = strcmp(s->name, "Greenhouse") == 0 ?
                   greenhouse_sessions(s->humidity) : s->sessions;

    int done = 0;
    int last = -MIN_GAP;

    printf("[INFO] [%s] Needs %d sessions\n", s->name, required);

    while (done < required) {

        int now = get_time();

        if (now + WATER_DURATION > TOTAL_MINUTES) break;

        if (now - last < MIN_GAP) {
            sleep_sim(10);
            continue;
        }

        int moisture = update_moisture(s);

        if (is_raining()) {
            printf("[RAIN] ");
            print_time(now);
            printf(" [%s] Rain! Skipping watering\n", s->name);
            sleep_sim(30);
            continue;
        }

        if (moisture > MOISTURE_THRESHOLD) {
            printf("[SKIP] ");
            print_time(now);
            printf(" [%s] Moisture=%d%% (Enough)\n", s->name, moisture);
            sleep_sim(30);
            continue;
        }

        sem_wait(&water);

        printf("[START] ");
        print_time(now);
        printf(" [%s] START watering (Moisture=%d%%)\n", s->name, moisture);

        sleep_sim(WATER_DURATION);

        printf("[DONE] ");
        print_time(get_time());
        printf(" [%s] DONE watering (%d/%d)\n", s->name, done + 1, required);

        last = get_time();
        done++;

        sem_post(&water);

        sleep_sim(5);
    }

    printf("[COMPLETE] [%s] Completed %d/%d sessions\n", s->name, done, required);
    return NULL;
}

int main() {
    srand(1); // fixed seed for same output every run

    sem_init(&water, 0, 1);

    Section sec[NUM_SECTIONS] = {
        {"Flowers", 3, 40, 0},
        {"Vegetables", 2, 35, 0},
        {"Fruits", 2, 50, 0},
        {"Herbs", 1, 55, 0},
        {"Greenhouse", 0, 45, 50}
    };

    pthread_t t[NUM_SECTIONS];

    printf("\n=== Smart Irrigation System Started ===\n\n");

    for (int i = 0; i < NUM_SECTIONS; i++)
        pthread_create(&t[i], NULL, watering, &sec[i]);

    for (int i = 0; i < NUM_SECTIONS; i++)
        pthread_join(t[i], NULL);

    sem_destroy(&water);

    printf("\n=== System Finished ===\n");
    return 0;
}
