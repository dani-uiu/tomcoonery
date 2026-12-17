// Plays the synthesised noises. Each one is a short WAV made in memory.
#import "mac.h"
#include "../sound.h"
#include "../pet.h"
#include <stdlib.h>
#include <string.h>

static NSMutableArray<NSSound *> *voices;

static NSData *wav(const int16_t *pcm, int n) {
    NSMutableData *d = [NSMutableData dataWithLength:44 + (NSUInteger)n * 2];
    uint8_t *b = d.mutableBytes;
    uint32_t rate = RATE, bytes = (uint32_t)n * 2;
    #define U32(o, v) do { uint32_t t_ = (v); memcpy(b + (o), &t_, 4); } while (0)
    #define U16(o, v) do { uint16_t t_ = (v); memcpy(b + (o), &t_, 2); } while (0)
    memcpy(b, "RIFF", 4); U32(4, 36 + bytes); memcpy(b + 8, "WAVEfmt ", 8);
    U32(16, 16); U16(20, 1); U16(22, 1); U32(24, rate); U32(28, rate * 2); U16(32, 2); U16(34, 16);
    memcpy(b + 36, "data", 4); U32(40, bytes);
    memcpy(b + 44, pcm, bytes);                          // little-endian, like WAV
    return d;
}

void sound_tick(void) {
    for (NSInteger i = (NSInteger)voices.count - 1; i >= 0; i--) if (!voices[i].isPlaying) [voices removeObjectAtIndex:i];
}
void sound_stop(void) { for (NSSound *s in voices) [s stop]; [voices removeAllObjects]; }

void sound_play(int id, int volume) {
    if (id == SFX_HUSH) { sound_stop(); return; }
    if (id < 0 || id >= SFXS || !volume) return;
    if (!voices) voices = [NSMutableArray array];
    sound_tick();
    if (voices.count >= 4) return;
    int n = 0; int16_t *pcm = sound_render(id, &n);
    if (!pcm) return;
    if (volume == 1) for (int k = 0; k < n; k++) pcm[k] = (int16_t)(pcm[k] * 3 / 10);
    NSSound *s = [[NSSound alloc] initWithData:wav(pcm, n)];
    free(pcm);
    if (!s) return;
    [voices addObject:s];
    [s play];
}
