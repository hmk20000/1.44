#include "sound.h"
#include <mmsystem.h>
#include <math.h>

#pragma comment(lib, "winmm.lib")

/* ------------------------------------------------------------------ constants */
#define SAMPLE_RATE   22050
#define BUF_SAMPLES   1024
#define BUF_COUNT     3

#define BGM_STEPS     16
#define BGM_VOLUME    0.7f

#define MAX_SFX       4

static float s_stepTime = 0.18f; /* seconds per BGM step; shrinks as the game speeds up */

/* ------------------------------------------------------------------ 12-tone scale
   semitone offset from A4 (440Hz), 12-tone equal temperament:
   freq = 440 * 2 ^ (semitone / 12) */
static float noteFreq(int semitone)
{
    return 440.0f * powf(2.0f, (float)semitone / 12.0f);
}

#define REST 127

/* lead: A C E A G E C A (arpeggiated A-minor, staccato 8th notes) */
static const signed char s_leadPattern[BGM_STEPS] = {
     0, REST,  3, REST,  7, REST, 12, REST,
    10, REST,  7, REST,  3, REST,  0, REST
};
/* bass: A2 held, then C3 held (i -> III root motion) */
static const signed char s_bassPattern[BGM_STEPS] = {
   -24, REST, REST, REST, REST, REST, REST, REST,
   -21, REST, REST, REST, REST, REST, REST, REST
};
/* harmony: E3 held, then G3 held (completes Am -> C chords) */
static const signed char s_harmPattern[BGM_STEPS] = {
    -5, REST, REST, REST, REST, REST, REST, REST,
    -2, REST, REST, REST, REST, REST, REST, REST
};

/* ------------------------------------------------------------------ voice state */
typedef struct { float freq; BOOL on; float phase; float amp; } Voice;

static Voice s_lead = { 0.0f, FALSE, 0.0f, 0.20f };
static Voice s_bass = { 0.0f, FALSE, 0.0f, 0.16f };
static Voice s_harm = { 0.0f, FALSE, 0.0f, 0.10f };

static int    s_step      = 0;
static double s_stepTimer = 0.0;

static void advanceStep(void)
{
    signed char l = s_leadPattern[s_step];
    signed char b = s_bassPattern[s_step];
    signed char h = s_harmPattern[s_step];

    if (l != REST) { s_lead.freq = noteFreq(l); s_lead.on = TRUE; s_lead.phase = 0.0f; }
    else            s_lead.on = FALSE;

    if (b != REST) { s_bass.freq = noteFreq(b); s_bass.on = TRUE; }
    if (h != REST) { s_harm.freq = noteFreq(h); s_harm.on = TRUE; }

    s_step = (s_step + 1) % BGM_STEPS;
}

/* ------------------------------------------------------------------ sfx voices */
typedef struct { BOOL active; SfxId id; float t; float phase; } SfxVoice;

static SfxVoice s_sfx[MAX_SFX];

static float sfxSample(SfxVoice *v, float dt)
{
    float out = 0.0f;

    switch (v->id)
    {
    case SFX_START:
    {
        const float dur = 0.15f;
        float f, amp;
        f   = 220.0f + (880.0f - 220.0f) * (v->t / dur);
        amp = 0.22f * (1.0f - v->t / dur);
        v->phase += f / (float)SAMPLE_RATE;
        if (v->phase >= 1.0f) v->phase -= 1.0f;
        out = (v->phase < 0.5f) ? amp : -amp;
        v->t += dt;
        if (v->t >= dur) v->active = FALSE;
        break;
    }
    case SFX_ITEM:
    {
        static const int   semis[3]  = { 3, 7, 12 };
        const float        noteDur   = 0.08f;
        int   idx;
        float local, f, amp;

        idx = (int)(v->t / noteDur);
        if (idx > 2) { v->active = FALSE; break; }

        local = v->t - (float)idx * noteDur;
        f     = noteFreq(semis[idx]);
        amp   = 0.22f * (1.0f - local / noteDur);
        v->phase += f / (float)SAMPLE_RATE;
        if (v->phase >= 1.0f) v->phase -= 1.0f;
        out = (v->phase < 0.5f) ? amp : -amp;
        v->t += dt;
        break;
    }
    case SFX_SHRINK:
    {
        const float dur = 0.10f;
        float amp;
        amp = 0.18f * (1.0f - v->t / dur);
        v->phase += 180.0f / (float)SAMPLE_RATE;
        if (v->phase >= 1.0f) v->phase -= 1.0f;
        out = (v->phase < 0.5f) ? amp : -amp;
        v->t += dt;
        if (v->t >= dur) v->active = FALSE;
        break;
    }
    case SFX_HIT:
    {
        const float dur = 0.40f;
        float f, amp;
        f   = 300.0f - (300.0f - 60.0f) * (v->t / dur);
        amp = 0.30f * (1.0f - v->t / dur);
        v->phase += f / (float)SAMPLE_RATE;
        if (v->phase >= 1.0f) v->phase -= 1.0f;
        out = (v->phase < 0.5f) ? amp : -amp;
        v->t += dt;
        if (v->t >= dur) v->active = FALSE;
        break;
    }
    default:
        v->active = FALSE;
        break;
    }
    return out;
}

/* ------------------------------------------------------------------ mixing */
static void fillBuffer(unsigned char *buf)
{
    const float dt = 1.0f / (float)SAMPLE_RATE;
    int i;

    for (i = 0; i < BUF_SAMPLES; i++)
    {
        float bgmMix = 0.0f;
        float mix;
        int   j;

        s_stepTimer += dt;
        if (s_stepTimer >= s_stepTime)
        {
            s_stepTimer -= s_stepTime;
            advanceStep();
        }

        if (s_lead.on)
        {
            s_lead.phase += s_lead.freq * dt;
            if (s_lead.phase >= 1.0f) s_lead.phase -= 1.0f;
            bgmMix += (s_lead.phase < 0.5f) ? s_lead.amp : -s_lead.amp;
        }
        if (s_bass.on)
        {
            s_bass.phase += s_bass.freq * dt;
            if (s_bass.phase >= 1.0f) s_bass.phase -= 1.0f;
            bgmMix += (s_bass.phase < 0.5f) ? s_bass.amp : -s_bass.amp;
        }
        if (s_harm.on)
        {
            s_harm.phase += s_harm.freq * dt;
            if (s_harm.phase >= 1.0f) s_harm.phase -= 1.0f;
            bgmMix += (s_harm.phase < 0.5f) ? s_harm.amp : -s_harm.amp;
        }

        mix = bgmMix * BGM_VOLUME;

        for (j = 0; j < MAX_SFX; j++)
            if (s_sfx[j].active) mix += sfxSample(&s_sfx[j], dt);

        if (mix >  1.0f) mix =  1.0f;
        if (mix < -1.0f) mix = -1.0f;

        buf[i] = (unsigned char)(128 + (int)(mix * 110.0f));
    }
}

/* ------------------------------------------------------------------ device */
static HWAVEOUT     s_wave = NULL;
static WAVEHDR      s_hdr[BUF_COUNT];
static unsigned char s_buf[BUF_COUNT][BUF_SAMPLES];

BOOL SoundInit(void)
{
    WAVEFORMATEX wf;
    int i;

    ZeroMemory(&wf, sizeof(wf));
    wf.wFormatTag      = WAVE_FORMAT_PCM;
    wf.nChannels       = 1;
    wf.nSamplesPerSec  = SAMPLE_RATE;
    wf.wBitsPerSample  = 8;
    wf.nBlockAlign     = (WORD)((wf.nChannels * wf.wBitsPerSample) / 8);
    wf.nAvgBytesPerSec = wf.nSamplesPerSec * wf.nBlockAlign;

    if (waveOutOpen(&s_wave, WAVE_MAPPER, &wf, 0, 0, CALLBACK_NULL) != MMSYSERR_NOERROR)
    {
        s_wave = NULL;
        return FALSE;
    }

    advanceStep(); /* prime the BGM so playback starts immediately */

    for (i = 0; i < BUF_COUNT; i++)
    {
        ZeroMemory(&s_hdr[i], sizeof(WAVEHDR));
        s_hdr[i].lpData         = (LPSTR)s_buf[i];
        s_hdr[i].dwBufferLength = BUF_SAMPLES;
        fillBuffer(s_buf[i]);
        waveOutPrepareHeader(s_wave, &s_hdr[i], sizeof(WAVEHDR));
        waveOutWrite(s_wave, &s_hdr[i], sizeof(WAVEHDR));
    }
    return TRUE;
}

void SoundUpdate(void)
{
    int i;
    if (!s_wave) return;

    for (i = 0; i < BUF_COUNT; i++)
    {
        if (s_hdr[i].dwFlags & WHDR_DONE)
        {
            fillBuffer(s_buf[i]);
            waveOutWrite(s_wave, &s_hdr[i], sizeof(WAVEHDR));
        }
    }
}

void SoundSetTempo(float stepTime)
{
    s_stepTime = stepTime;
}

void SoundPlay(SfxId id)
{
    int i;
    for (i = 0; i < MAX_SFX; i++)
    {
        if (!s_sfx[i].active)
        {
            s_sfx[i].active = TRUE;
            s_sfx[i].id     = id;
            s_sfx[i].t      = 0.0f;
            s_sfx[i].phase  = 0.0f;
            return;
        }
    }
}

void SoundShutdown(void)
{
    int i;
    if (!s_wave) return;

    waveOutReset(s_wave);
    for (i = 0; i < BUF_COUNT; i++)
        waveOutUnprepareHeader(s_wave, &s_hdr[i], sizeof(WAVEHDR));
    waveOutClose(s_wave);
    s_wave = NULL;
}
