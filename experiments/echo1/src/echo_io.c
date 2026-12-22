/* Echo I: shared log writers. Original code. */
#include "echo_io.h"
#include <errno.h>
#include <string.h>
#include <sys/stat.h>

int echo_mkdir_p(const char *dir)
{
    char tmp[1024];
    snprintf(tmp, sizeof(tmp), "%s", dir);
    for (char *p = tmp + 1; *p; p++) {
        if (*p == '/') { *p = 0; mkdir(tmp, 0755); *p = '/'; }
    }
    if (mkdir(tmp, 0755) != 0 && errno != EEXIST) return -1;
    return 0;
}

static FILE *open_in(const char *dir, const char *name)
{
    char path[1200];
    snprintf(path, sizeof(path), "%s/%s", dir, name);
    return fopen(path, "w");
}

void echo_write_logs(const char *dir, const EchoGame *g, const EchoMixer *m,
                     const EchoWallMark *marks, int nmarks, const char *meta_json)
{
    FILE *f = open_in(dir, "events.csv");
    fprintf(f, "id,tick,sound,pitch,probe,segment,catchup,ideal_wall_ns,post_wall_ns\n");
    for (int i = 0; i < g->nev; i++) {
        const EchoEventLog *e = &g->ev[i];
        fprintf(f, "%d,%d,%d,%.6f,%d,%d,%d,%lld,%lld\n", e->id, e->tick, e->sound, e->pitch,
                e->probe, e->segment, e->catchup, (long long)(e->ideal_wall_ns - g->t0),
                (long long)(e->post_wall_ns - g->t0));
    }
    fclose(f);

    f = open_in(dir, "plays.csv");
    fprintf(f, "id,tick,arrival,target,start\n");
    for (int i = 0; i < m->nplays; i++) {
        const EchoPlayLog *p = &m->plays[i];
        fprintf(f, "%d,%d,%lld,%lld,%lld\n", p->id, p->tick, (long long)p->arrival,
                (long long)p->target, (long long)p->start);
    }
    fclose(f);

    f = open_in(dir, "wallmap.csv");
    fprintf(f, "frame,wall_ns\n");
    for (int i = 0; i < nmarks; i++)
        fprintf(f, "%lld,%lld\n", (long long)marks[i].frame, (long long)(marks[i].wall_ns - g->t0));
    fclose(f);

    f = open_in(dir, "meta.json");
    fprintf(f, "{\n  \"strategy\": \"%s\", \"fps\": %d, \"frames_rendered\": %d,\n"
               "  \"late_count\": %d, \"late_frames_max\": %lld, \"voice_steals\": %d, \"anchors\": %d,\n"
               "  \"clock_rate_fps\": %.3f, \"dropped_sim_ns\": %lld, \"ring_full\": %d,\n"
               "  \"latency_frames\": %lld,\n  %s\n}\n",
            echo_strategy_name(g->strat), g->fps, g->frames, m->late_count,
            (long long)m->late_frames_max, m->voice_steals, m->anchors, echo_mixer_clock_rate(m), (long long)g->dropped_ns, g->ring_full,
            (long long)m->latency, meta_json);
    fclose(f);
}
