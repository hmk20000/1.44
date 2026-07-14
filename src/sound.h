#ifndef SOUND_H
#define SOUND_H

#include <windows.h>

/* one-shot sound effects, triggered by gameplay events */
typedef enum {
    SFX_START = 0,  /* game start / retry        */
    SFX_ITEM,       /* window-enlarge item pickup */
    SFX_SHRINK,     /* periodic window shrink     */
    SFX_HIT,        /* player hit / game over     */
    SFX_COUNT
} SfxId;

/* opens the wave device and starts the looping BGM. returns FALSE if no
   audio device is available (game must keep running without sound). */
BOOL SoundInit(void);

/* stops playback and releases the wave device */
void SoundShutdown(void);

/* refills any finished audio buffers; call once per frame */
void SoundUpdate(void);

/* triggers a one-shot sound effect, mixed on top of the BGM */
void SoundPlay(SfxId id);

/* sets the BGM step duration in seconds; smaller = faster tempo */
void SoundSetTempo(float stepTime);

#endif /* SOUND_H */
