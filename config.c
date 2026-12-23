#include "config.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int *parse_int_list(const char *s, int *out_count) {
    *out_count = 0;
    if (!s) return NULL;

    int n = 0;
    const char *p = s;
    while (*p) {
        while (*p && !(*p >= '0' && *p <= '9')) p++;
        if (!*p) break;
        while (*p >= '0' && *p <= '9') p++;
        n++;
    }
    if (n == 0) return NULL;

    int *arr = malloc(sizeof(int) * n);
    if (!arr) return NULL;

    p = s;
    for (int i = 0; i < n; i++) {
        while (*p && !(*p >= '0' && *p <= '9')) p++;
        int v = 0;
        while (*p >= '0' && *p <= '9') {
            v = v * 10 + (*p - '0');
            p++;
        }
        arr[i] = v;
    }
    *out_count = n;
    return arr;
}


int config_find_job(const Config *cfg, int id) {
    for (int i = 0; i < cfg->job_count; i++)
        if (cfg->jobs[i].id == id) return i;
    return -1;
}

int config_find_sem(const Config *cfg, const char *name) {
    if (!name || name[0] == '\0') return -1;
    for (int i = 0; i < cfg->sem_count; i++)
        if (strcmp(cfg->semaphores[i].name, name) == 0) return i;
    return -1;
}

void config_free(Config *cfg) {
    if (!cfg) return;

    for (int i = 0; i < cfg->job_count; i++)
        free(cfg->jobs[i].depends_on);

    
    free(cfg->jobs);
    free(cfg->semaphores);


    memset(cfg, 0, sizeof(*cfg));
}

int config_load(const char *path, Config *cfg) {
    IniTable t;
    if (!ini_load(path, &t)) return 0;

    memset(cfg, 0, sizeof(*cfg));
    cfg->max_parallel = 1; 

    const char *mp = ini_get(&t, "settings", "max_parallel");
    if (mp) cfg->max_parallel = atoi(mp);

    for (int i = 0; i < t.count; i++) {
        IniEntry *e = &t.entries[i];
        if (strcmp(e->section, "semaphores") != 0) continue;

        SemaphoreDef *tmp = realloc(cfg->semaphores,
                                    sizeof(SemaphoreDef) * (cfg->sem_count + 1));
        if (!tmp) { config_free(cfg); return 0; }
        cfg->semaphores = tmp;

        SemaphoreDef *sd = &cfg->semaphores[cfg->sem_count++];
        strncpy(sd->name, e->key, MAX_NAME - 1);
        sd->name[MAX_NAME - 1] = '\0';
        sd->degree = atoi(e->value);
    }

    for (int i = 0; i < t.count; i++) {
        IniEntry *e = &t.entries[i];
        if (strncmp(e->section, "job_", 4) != 0) continue;

        int id = atoi(e->section + 4);

        
        int idx = config_find_job(cfg, id);
        if (idx < 0) {
            Job *tmp = realloc(cfg->jobs, sizeof(Job) * (cfg->job_count + 1));
            if (!tmp) { config_free(cfg); return 0; }
            cfg->jobs = tmp;

            idx = cfg->job_count++;
            memset(&cfg->jobs[idx], 0, sizeof(Job));
            cfg->jobs[idx].id = id;
            cfg->jobs[idx].duration = 1.0;
        }
        Job *job = &cfg->jobs[idx];

        if (strcmp(e->key, "depends_on") == 0) {
            free(job->depends_on);         
            job->depends_on = parse_int_list(e->value, &job->dep_count);
        } else if (strcmp(e->key, "semaphore") == 0) {
            strncpy(job->semaphore, e->value, MAX_NAME - 1);
            job->semaphore[MAX_NAME - 1] = '\0';
        } else if (strcmp(e->key, "duration") == 0) {
            job->duration = atof(e->value);
        } else if (strcmp(e->key, "fail") == 0) {
            job->fail = (strcmp(e->value, "true") == 0);
        }
    }

    return 1;
}