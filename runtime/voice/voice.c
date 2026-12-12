// Azora's asynchronous adapter for the unmodified Flite 2.2 library.
// No file, device or platform speech calls. The engine owns output and timing.
#include <pthread.h>
#include <stdatomic.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include "flite.h"

extern cst_voice *register_cmu_us_slt(const char *);
extern cst_voice *register_cmu_us_rms(const char *);
extern cst_voice *register_cmu_us_awb(const char *);

typedef struct { char name[12]; float end; } Phone;
typedef struct SpeechJob {
    struct SpeechJob *next;
    atomic_int refs, status;
    int voice, speed;
    double pitch;
    char *text;
    int rate, frames, count;
    int16_t *pcm;
    Phone *phones;
} SpeechJob;

// The Flite registry is process-global. One worker serializes its use. A
// replacement line drops its predecessor's consumer reference without waiting.
static pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;
static SpeechJob *first, *last;
static int started;
static cst_voice *voices[3];

void az_speech_release(SpeechJob *job) {
    if (job && atomic_fetch_sub(&job->refs, 1) == 1) {
        free(job->text);
        free(job->pcm);
        free(job->phones);
        free(job);
    }
}

static int render(SpeechJob *job) {
    static int ready;
    if (!ready) {
        flite_init();
        ready = 1;
    }
    const int i = job->voice;
    if (!voices[i]) {
        voices[i] = i == 0 ? register_cmu_us_slt(NULL) :
                    i == 1 ? register_cmu_us_rms(NULL) : register_cmu_us_awb(NULL);
    }
    cst_voice *voice = voices[i];
    if (!voice) return -1;
    feat_set_float(voice->features, "duration_stretch", 166.0f / job->speed);
    feat_set_float(voice->features, "f0_shift", (float)job->pitch);
    cst_utterance *u = flite_synth_text(job->text, voice);
    if (!u) return -1;
    cst_wave *w = utt_wave(u);
    int status = -1;
    if (w && w->samples && w->sample_rate >= 8000 && w->sample_rate <= 48000 &&
        w->num_channels == 1 && w->num_samples > 0 && w->num_samples <= w->sample_rate * 300 &&
        utt_relation_present(u, "Segment")) {
        cst_item *head = utt_rel_head(u, "Segment");
        for (cst_item *s = head; s; s = item_next(s)) job->count++;
        job->rate = w->sample_rate;
        job->frames = w->num_samples;
        size_t bytes = sizeof(int16_t) * (size_t)job->frames;
        job->pcm = malloc(bytes);
        job->phones = calloc((size_t)job->count, sizeof(Phone));
        if (job->pcm && job->phones && job->count) {
            memcpy(job->pcm, w->samples, bytes);
            int k = 0;
            for (cst_item *s = head; s; s = item_next(s), ++k) {
                Phone *p = &job->phones[k];
                strncpy(p->name, item_name(s), sizeof(p->name) - 1);
                p->end = item_feat_float(s, "end");
            }
            status = 1;
        }
    }
    delete_utterance(u);
    return status;
}

static void *run(void *unused) {
    (void)unused;
    for (;;) {
        pthread_mutex_lock(&lock);
        SpeechJob *job = first;
        if (!job) {
            started = 0;
            pthread_mutex_unlock(&lock);
            return NULL;
        }
        first = job->next;
        if (!first) last = NULL;
        pthread_mutex_unlock(&lock);
        if (atomic_load(&job->refs) == 2) atomic_store(&job->status, render(job));
        az_speech_release(job);
    }
}

SpeechJob *az_speech_start(const char *text, int voice, int speed, double pitch) {
    if (!text || !text[0] || strlen(text) > 6400 || voice < 0 || voice > 2 ||
        speed < 80 || speed > 320 || !(pitch >= 0.6 && pitch <= 1.6)) return NULL;
    SpeechJob *job = calloc(1, sizeof(*job));
    if (!job) return NULL;
    job->text = strdup(text);
    if (!job->text) { free(job); return NULL; }
    job->voice = voice;
    job->speed = speed;
    job->pitch = pitch;
    atomic_init(&job->refs, 2);
    atomic_init(&job->status, 0);
    pthread_mutex_lock(&lock);
    if (!started) {
        pthread_t thread;
        if (pthread_create(&thread, NULL, run, NULL) != 0) {
            pthread_mutex_unlock(&lock);
            free(job->text);
            free(job);
            return NULL;
        }
        started = 1;
        pthread_detach(thread);
    }
    if (last) last->next = job;
    else first = job;
    last = job;
    pthread_mutex_unlock(&lock);
    return job;
}

int az_speech_status(SpeechJob *job) { return atomic_load(&job->status); }
int az_speech_rate(const SpeechJob *job) { return job->rate; }
int az_speech_frames(const SpeechJob *job) { return job->frames; }
const int16_t *az_speech_pcm(const SpeechJob *job) { return job->pcm; }
int az_speech_count(const SpeechJob *job) { return job->count; }
const char *az_speech_phone(const SpeechJob *job, int i) {
    return i >= 0 && i < job->count ? job->phones[i].name : "";
}
double az_speech_end(const SpeechJob *job, int i) {
    return i >= 0 && i < job->count ? job->phones[i].end : 0.0;
}
