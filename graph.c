#include "graph.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int check_references(const Config *cfg) {
    for (int i = 0; i < cfg->job_count; i++) {
        const Job *job = &cfg->jobs[i];

        for (int k = 0; k < job->dep_count; k++) {
            int parent_id = job->depends_on[k];
            if (config_find_job(cfg, parent_id) < 0) {
                fprintf(stderr, "ERROR: job %d depends on unknown job %d\n",
                        job->id, parent_id);
                return 0;
            }
        }

        if (job->semaphore[0] != '\0') {
            if (config_find_sem(cfg, job->semaphore) < 0) {
                fprintf(stderr, "ERROR: job %d uses unknown semaphore '%s'\n",
                        job->id, job->semaphore);
                return 0;
            }
        }
    }
    return 1;
}

static int check_acyclic(const Config *cfg) {
    int n = cfg->job_count;
    if (n == 0) return 1;

    int *in_deg = calloc(n, sizeof(int));
    if (!in_deg) return 0;

    for (int i = 0; i < n; i++)
        in_deg[i] = cfg->jobs[i].dep_count;

    int *queue = malloc(sizeof(int) * n);
    if (!queue) { free(in_deg); return 0; }

    int qh = 0, qt = 0;
    for (int i = 0; i < n; i++)
        if (in_deg[i] == 0) queue[qt++] = i;

    int visited = 0;
    while (qh < qt) {
        int u = queue[qh++];
        visited++;
        int u_id = cfg->jobs[u].id;

        for (int v = 0; v < n; v++) {
            for (int k = 0; k < cfg->jobs[v].dep_count; k++) {
                if (cfg->jobs[v].depends_on[k] == u_id) {
                    if (--in_deg[v] == 0) queue[qt++] = v;
                }
            }
        }
    }

    free(in_deg);
    free(queue);
    return visited == n;
}

static int check_connected(const Config *cfg) {
    int n = cfg->job_count;
    if (n == 0) return 1;

    int *visited = calloc(n, sizeof(int));
    int *queue = malloc(sizeof(int) * n);
    if (!visited || !queue) { free(visited); free(queue); return 0; }

    int qh = 0, qt = 0;
    queue[qt++] = 0;
    visited[0] = 1;
    int count = 1;

    while (qh < qt) {
        int u = queue[qh++];
        int u_id = cfg->jobs[u].id;

        for (int k = 0; k < cfg->jobs[u].dep_count; k++) {
            int p = config_find_job(cfg, cfg->jobs[u].depends_on[k]);
            if (p >= 0 && !visited[p]) {
                visited[p] = 1;
                queue[qt++] = p;
                count++;
            }
        }

        for (int v = 0; v < n; v++) {
            if (visited[v]) continue;
            for (int k = 0; k < cfg->jobs[v].dep_count; k++) {
                if (cfg->jobs[v].depends_on[k] == u_id) {
                    visited[v] = 1;
                    queue[qt++] = v;
                    count++;
                    break;
                }
            }
        }
    }

    free(visited);
    free(queue);
    return count == n;
}

static int check_start_end(const Config *cfg) {
    int starts = 0, ends = 0;

    for (int i = 0; i < cfg->job_count; i++) {
        if (cfg->jobs[i].dep_count == 0) starts++;

        int is_parent = 0;
        for (int v = 0; v < cfg->job_count && !is_parent; v++) {
            for (int k = 0; k < cfg->jobs[v].dep_count; k++) {
                if (cfg->jobs[v].depends_on[k] == cfg->jobs[i].id) {
                    is_parent = 1;
                    break;
                }
            }
        }
        if (!is_parent) ends++;
    }

    if (starts == 0) { fprintf(stderr, "ERROR: no start jobs\n"); return 0; }
    if (ends == 0)   { fprintf(stderr, "ERROR: no end jobs\n");   return 0; }
    return 1;
}

int validate(const Config *cfg) {
    if (cfg->job_count == 0) {
        fprintf(stderr, "ERROR: no jobs in config\n");
        return 0;
    }
    if (cfg->max_parallel < 1) {
        fprintf(stderr, "ERROR: max_parallel must be >= 1\n");
        return 0;
    }

    if (!check_references(cfg)) return 0;

    if (!check_acyclic(cfg)) {
        fprintf(stderr, "ERROR: cycle detected in DAG\n");
        return 0;
    }
    if (!check_connected(cfg)) {
        fprintf(stderr, "ERROR: graph is not connected\n");
        return 0;
    }
    if (!check_start_end(cfg)) return 0;

    return 1;
}