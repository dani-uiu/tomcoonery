#include "../sound.h"
#include "../pet.h"
#include <windows.h>
#include <mmsystem.h>
#include <stdlib.h>

// Windows mixes open devices for us, so a voice is simply a device that closes
// itself when it is done. Nothing stays open while he is quiet.
static struct { HWAVEOUT dev; WAVEHDR hdr; int16_t *pcm; } voice[4];

static void hush(int i) {
    waveOutReset(voice[i].dev);
    waveOutUnprepareHeader(voice[i].dev, &voice[i].hdr, sizeof(WAVEHDR));
    waveOutClose(voice[i].dev);
    free(voice[i].pcm);
    voice[i].dev = 0;
}
void sound_tick(void) { for (int i = 0; i < 4; i++) if (voice[i].dev && voice[i].hdr.dwFlags & WHDR_DONE) hush(i); }
void sound_stop(void) { for (int i = 0; i < 4; i++) if (voice[i].dev) hush(i); }

void sound_play(int id, int volume) {
    if (id == SFX_HUSH) { sound_stop(); return; }
    if (id < 0 || id >= SFXS) return;
    if (!volume) return;
    sound_tick();
    for (int i = 0; i < 4; i++) if (!voice[i].dev) {
        int n = 0;
        int16_t *pcm = sound_render(id, &n);
        if (!pcm) return;
        if (volume == 1) for (int k = 0; k < n; k++) pcm[k] = (int16_t)(pcm[k] * 3 / 10);
        WAVEFORMATEX f = { WAVE_FORMAT_PCM, 1, RATE, RATE * 2, 2, 16, 0 };
        if (waveOutOpen(&voice[i].dev, WAVE_MAPPER, &f, 0, 0, CALLBACK_NULL) != MMSYSERR_NOERROR) { voice[i].dev = 0; free(pcm); return; }
        voice[i].pcm = pcm;
        voice[i].hdr = (WAVEHDR){ .lpData = (LPSTR)pcm, .dwBufferLength = (DWORD)n * 2 };
        waveOutPrepareHeader(voice[i].dev, &voice[i].hdr, sizeof(WAVEHDR));
        waveOutWrite(voice[i].dev, &voice[i].hdr, sizeof(WAVEHDR));
        return;
    }
}
