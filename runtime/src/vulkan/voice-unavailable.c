// Cross builds without a target Flite archive use the public "voice
// unavailable" path. A null handle leaves VoicePlayback in .Failed.
#include <stdint.h>
#include <stddef.h>
void *az_speech_start(const char *text, int voice, int rate, double pitch) { return NULL; }
void az_speech_release(void *job) {}
int az_speech_status(void *job) { return -1; }
int az_speech_rate(void *job) { return 0; }
int az_speech_frames(void *job) { return 0; }
const int16_t *az_speech_pcm(void *job) { return NULL; }
int az_speech_count(void *job) { return 0; }
const char *az_speech_phone(void *job, int index) { return ""; }
double az_speech_end(void *job, int index) { return 0; }
