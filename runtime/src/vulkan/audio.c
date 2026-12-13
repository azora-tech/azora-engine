// Native stereo sink for engine.audio.output. Only the platform callback
// drains the SPSC queue. Azora always mixes on the main thread.
#include "host.h"
#include <stdlib.h>
#include <string.h>
#include <stdatomic.h>
#ifdef __ANDROID__
#include <aaudio/AAudio.h>
static AAudioStream *device;
#else
#include <SDL.h>
static SDL_AudioDeviceID device;
#endif
typedef int64_t H;
typedef struct Clip {
    struct Clip *next;
    double gain, rate, cursor;
    int loops, playing, channels, hz, frames;
    int16_t pcm[];
} Clip;
static Clip *clips;
static atomic_flag guard = ATOMIC_FLAG_INIT;
static void lock(void) {
    while (atomic_flag_test_and_set(&guard)) {
    }
}
static void unlock(void) { atomic_flag_clear(&guard); }
enum { CAPACITY = 32768 };
static float ring[CAPACITY][2];
static atomic_uint_fast64_t written, played;
static int frequency;
static void render(float *out, int frames) {
    uint64_t start = atomic_load(&played), end = atomic_load(&written);
    memset(out, 0, (size_t)frames * 8);
    int n = 0;
    for (; n < frames && start < end; n++, start++)
        memcpy(out + 2 * n, ring[start % CAPACITY], 8);
    atomic_store(&played, start);
    if (atomic_flag_test_and_set(&guard))
        return;
    for (Clip *p = clips; p; p = p->next) {
        for (int i = 0; p->playing && i < frames; i++) {
            if (p->cursor >= p->frames) {
                if (!p->loops) {
                    p->playing = 0;
                    break;
                }
                if (p->loops > 0)
                    p->loops--;
                p->cursor = 0;
            }
            int sample = (int)p->cursor * p->channels;
            out[2 * i] += p->pcm[sample] * (p->gain / 32768.0);
            out[2 * i + 1] += p->pcm[sample + p->channels - 1] * (p->gain / 32768.0);
            p->cursor += p->rate * p->hz / frequency;
        }
    }
    unlock();
}
#ifndef __ANDROID__
static void SDLCALL audio(void *ctx, uint8_t *out, int bytes) { render((float *)out, bytes / 8); }
#else
static aaudio_data_callback_result_t audio(AAudioStream *stream_unused, void *ctx, void *out,
                                           int32_t frames) {
    render(out, frames);
    return AAUDIO_CALLBACK_RESULT_CONTINUE;
}
#endif
static bool start(int hz) {
    if (device)
        return hz == frequency;
    frequency = hz;
    written = played = 0;
#ifdef __ANDROID__
    AAudioStreamBuilder *builder;
    if (AAudio_createStreamBuilder(&builder) != AAUDIO_OK)
        return false;
    AAudioStreamBuilder_setFormat(builder, AAUDIO_FORMAT_PCM_FLOAT);
    AAudioStreamBuilder_setChannelCount(builder, 2);
    AAudioStreamBuilder_setSampleRate(builder, hz);
    AAudioStreamBuilder_setDataCallback(builder, audio, NULL);
    aaudio_result_t result = AAudioStreamBuilder_openStream(builder, &device);
    AAudioStreamBuilder_delete(builder);
    if (result != AAUDIO_OK)
        return false;
    if (AAudioStream_requestStart(device) != AAUDIO_OK) {
        AAudioStream_close(device);
        device = NULL;
        return false;
    }
#else
    if (SDL_InitSubSystem(SDL_INIT_AUDIO) != 0)
        return false;
    SDL_AudioSpec spec = {0};
    spec.freq = hz;
    spec.channels = 2;
    spec.format = AUDIO_F32SYS;
    spec.callback = audio;
    spec.samples = 512;
    device = SDL_OpenAudioDevice(NULL, 0, &spec, NULL, 0);
    if (!device)
        return false;
    SDL_PauseAudioDevice(device, 0);
#endif
    return true;
}
void closeAudio(void) {
    if (!device)
        return;
#ifdef __ANDROID__
    AAudioStream_close(device);
#else
    SDL_CloseAudioDevice(device);
#endif
    device = 0;
    while (clips) {
        Clip *p = clips;
        clips = p->next;
        free(p);
    }
}
H openStream(int rate, H handles) {
    if (!start(rate))
        return 0;
    ((H *)handles)[0] = 1;
    ((H *)handles)[1] = rate;
    return 1;
}
H streamPosition(H player, H scheduled) { return atomic_load(&played); }
int streamReady(H engine, H player) { return device != 0; }
void queueStream(H player, H format, H mix, int frames) {
    uint64_t pos = atomic_load(&written), limit = atomic_load(&played) + CAPACITY;
    for (int i = 0; i < frames && pos < limit; i++, pos++) {
        ring[pos % CAPACITY][0] = ((double *)mix)[2 * i];
        ring[pos % CAPACITY][1] = ((double *)mix)[2 * i + 1];
    }
    atomic_store(&written, pos);
}
void closeStream(H engine, H player, H format) {
    if (!clips)
        closeAudio();
}
static uint32_t word(const uint8_t *bytes) {
    uint32_t x;
    memcpy(&x, bytes, 4);
    return x;
}
H clipLoad(H address, int length) {
    const uint8_t *bytes = (const uint8_t *)address;
    if (length < 44 || memcmp(bytes, "RIFF", 4) || memcmp(bytes + 8, "WAVE", 4))
        return 0;
    int channels = 0, hz = 0;
    for (size_t offset = 12; offset + 8 <= (size_t)length;) {
        const uint8_t *chunk = bytes + offset;
        size_t size = word(chunk + 4);
        if (offset + 8 + size > (size_t)length)
            return 0;
        if (!memcmp(chunk, "fmt ", 4) && size >= 16) {
            if ((word(chunk + 8) & 65535) != 1 || (word(chunk + 20) >> 16) != 16)
                return 0;
            channels = word(chunk + 8) >> 16;
            hz = word(chunk + 12);
        }
        if (!memcmp(chunk, "data", 4) && hz > 0 && (channels == 1 || channels == 2) && size >= 2 * channels) {
            if (!start(48000))
                return 0;
            Clip *p = calloc(1, sizeof(*p) + size);
            if (!p)
                return 0;
            p->gain = p->rate = 1;
            p->channels = channels;
            p->hz = hz;
            p->frames = size / (channels * 2);
            memcpy(p->pcm, chunk + 8, size);
            lock();
            p->next = clips;
            clips = p;
            unlock();
            return (H)p;
        }
        offset += 8 + size + (size & 1);
    }
    return 0;
}
void clipLoop(H p, H count) {
    lock();
    ((Clip *)p)->loops = count;
    unlock();
}
void clipPlay(H p) {
    lock();
    ((Clip *)p)->playing = 1;
    unlock();
}
void clipStop(H p) {
    // Sound.release can run after App.shutdown has already freed the clips.
    if (!device)
        return;
    lock();
    ((Clip *)p)->playing = 0;
    unlock();
}
void clipVolume(H p, double volume) {
    lock();
    ((Clip *)p)->gain = volume;
    unlock();
}
void clipRate(H p, double rate) {
    lock();
    ((Clip *)p)->rate = rate > 0 ? rate : 1;
    unlock();
}
void clipRewind(H p) {
    lock();
    ((Clip *)p)->cursor = 0;
    unlock();
}
H clipPlaying(H p) {
    lock();
    int on = ((Clip *)p)->playing;
    unlock();
    return on;
}
void clipRelease(H p) {
    lock();
    for (Clip **link = &clips; *link; link = &(*link)->next)
        if (*link == (Clip *)p) {
            *link = (*link)->next;
            free((void *)p);
            break;
        }
    unlock();
}
