#define _DEFAULT_SOURCE
#include "scheduler.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <pthread.h>
#include <semaphore.h>
#include <stdatomic.h>
#include <unistd.h>

typedef struct {
    const Config *cfg;

    int *remaining_deps;
    int *ready;
    int ready_head, ready_tail;

    pthread_mutex_t mtx;
    pthread_cond_t  cv;

    atomic_int abort_flag;
    atomic_int running;

    sem_t *sems;
} Scheduler;

static void *worker(void *arg) {
    Scheduler *s = (Scheduler *)arg;

    while (1) {
        int job_idx;

        pthread_mutex_lock(&s->mtx);
        while (s->ready_head == s->ready_tail && !atomic_load(&s->abort_flag))
            pthread_cond_wait(&s->cv, &s->mtx);

        if (atomic_load(&s->abort_flag)) {
            pthread_mutex_unlock(&s->mtx);
            break;
        }

        int id = s->ready[s->ready_head++];
        job_idx = config_find_job(s->cfg, id);
        atomic_fetch_add(&s->running, 1);
        pthread_mutex_unlock(&s->mtx);

        const Job *job = &s->cfg->jobs[job_idx];

        int si = config_find_sem(s->cfg, job->semaphore);
        if (si >= 0) sem_wait(&s->sems[si]);

        int ok = 1;
        double left = job->duration;
        while (left > 0 && !atomic_load(&s->abort_flag)) {
            usleep(50000);
            left -= 0.05;
        }
        if (job->fail) ok = 0;

        if (si >= 0) sem_post(&s->sems[si]);

        pthread_mutex_lock(&s->mtx);
        atomic_fetch_sub(&s->running, 1);

        if (!ok) {
            atomic_store(&s->abort_flag, 1);
            pthread_cond_broadcast(&s->cv);
        } else {
            for (int v = 0; v < s->cfg->job_count; v++) {
                for (int k = 0; k < s->cfg->jobs[v].dep_count; k++) {
                    if (s->cfg->jobs[v].depends_on[k] == job->id) {
                        if (--s->remaining_deps[v] == 0)
                            s->ready[s->ready_tail++] = s->cfg->jobs[v].id;
                    }
                }
            }
            pthread_cond_broadcast(&s->cv);
        }
        pthread_mutex_unlock(&s->mtx);
    }
    return NULL;
}

int scheduler_run(const Config *cfg) {
    Scheduler s;
    memset(&s, 0, sizeof(s));
    s.cfg = cfg;

    int n = cfg->job_count;

    s.remaining_deps = calloc(n, sizeof(int));
    s.ready = malloc(sizeof(int) * n);
    s.sems = malloc(sizeof(sem_t) * (cfg->sem_count > 0 ? cfg->sem_count : 1));
    if (!s.remaining_deps || !s.ready || !s.sems) {
        free(s.remaining_deps);
        free(s.ready);
        free(s.sems);
        return 1;
    }

    pthread_mutex_init(&s.mtx, NULL);
    pthread_cond_init(&s.cv, NULL);
    atomic_init(&s.abort_flag, 0);
    atomic_init(&s.running, 0);

    for (int i = 0; i < cfg->sem_count; i++)
        sem_init(&s.sems[i], 0, cfg->semaphores[i].degree);

    for (int i = 0; i < n; i++) {
        s.remaining_deps[i] = cfg->jobs[i].dep_count;
        if (cfg->jobs[i].dep_count == 0)
            s.ready[s.ready_tail++] = cfg->jobs[i].id;
    }

    pthread_t *threads = malloc(sizeof(pthread_t) * cfg->max_parallel);
    if (!threads) {
        for (int i = 0; i < cfg->sem_count; i++) sem_destroy(&s.sems[i]);
        pthread_mutex_destroy(&s.mtx);
        pthread_cond_destroy(&s.cv);
        free(s.remaining_deps);
        free(s.ready);
        free(s.sems);
        return 1;
    }

    for (int i = 0; i < cfg->max_parallel; i++)
        pthread_create(&threads[i], NULL, worker, &s);

    pthread_mutex_lock(&s.mtx);
    while (!atomic_load(&s.abort_flag) &&
           (atomic_load(&s.running) > 0 || s.ready_head != s.ready_tail))
        pthread_cond_wait(&s.cv, &s.mtx);
    pthread_mutex_unlock(&s.mtx);

    int had_error = atomic_load(&s.abort_flag);

    atomic_store(&s.abort_flag, 1);
    pthread_cond_broadcast(&s.cv);

    for (int i = 0; i < cfg->max_parallel; i++)
        pthread_join(threads[i], NULL);

    for (int i = 0; i < cfg->sem_count; i++) sem_destroy(&s.sems[i]);
    pthread_mutex_destroy(&s.mtx);
    pthread_cond_destroy(&s.cv);

    free(threads);
    free(s.remaining_deps);
    free(s.ready);
    free(s.sems);

    return had_error ? 1 : 0;
}