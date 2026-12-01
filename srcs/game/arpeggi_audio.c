/* SDL2 is loaded at runtime, so the visual game can run on a silent system. */
#include "includes/arpeggi.h"
#include <dlfcn.h>
#include <stdatomic.h>
#include <pthread.h>
#include <string.h>

#define SAMPLE_RATE 48000
#define TAU 6.283185307179586
#define WAVE_SIZE 4096
#define AUDIO_F32LE 0x8120
#define AUDIO_F32BE 0x9120

enum { AMBIENCE_ACTIVE = 1, MUSIC_CUED = 2, MUSIC_ACTIVE = 4 };
enum { TRACK_UNAVAILABLE, TRACK_LOADING, TRACK_READY };

typedef struct {
    int freq;
    uint16_t format;
    uint8_t channels, silence;
    uint16_t samples, padding;
    uint32_t size;
    void (*callback)(void *, uint8_t *, int);
    void *userdata;
} AudioSpec;

struct Audio {
    void *lib;
    int (*init)(uint32_t);
    void (*quit)(uint32_t);
    uint32_t (*open)(const char *, int, const AudioSpec *, AudioSpec *, int);
    void (*pause)(uint32_t, int);
    void (*close)(uint32_t);
    void *(*rw_file)(const char *, const char *);
    AudioSpec *(*load_wav)(void *, int, AudioSpec *, uint8_t **, uint32_t *);
    void (*free_wav)(uint8_t *);
    void *(*new_stream)(uint16_t, uint8_t, int, uint16_t, uint8_t, int);
    int (*stream_put)(void *, const void *, int);
    int (*stream_flush)(void *);
    int (*stream_avail)(void *);
    int (*stream_get)(void *, void *, int);
    void (*stream_free)(void *);
    uint32_t device;
    bool initialized, loader_started;
    const char *(*error)(void);
    pthread_t loader;
    char *music_path;
    uint16_t mix_format;
    atomic_int track_status;
    atomic_int volume, area, state, event;
    float sine[WAVE_SIZE], *music;
    int music_frames, music_pos;
    uint32_t rng;
    double low, current, clock, chime, gain, music_gain, water;
};

static float wave(const Audio *a, double cycles)
{
    return a->sine[(int)((cycles-floor(cycles))*WAVE_SIZE)];
}

static void mix(void *context, uint8_t *bytes, int length)
{
    static const double power[] = {.83, 1.12, .69, .52};
    Audio *a = context;
    int area = atomic_load(&a->area);
    unsigned state = atomic_load(&a->state);
    bool music_ready = atomic_load(&a->track_status) == TRACK_READY;
    double volume = atomic_load(&a->volume)*.01;
    bool song_playing = music_ready && (state & MUSIC_ACTIVE) && a->music_pos < a->music_frames;
    double target = (state & AMBIENCE_ACTIVE) ? volume*(song_playing ? .22 : 1) : 0;
    double song_target = song_playing ? volume : 0;
    if (!(state & MUSIC_CUED)) {
        a->music_pos = 0;
        a->music_gain = 0;
    }
    if (atomic_exchange(&a->event, 0))
        a->chime = 1;
    float *out = (float *)bytes;
    int frames = length / (2*(int)sizeof(float));
    for (int i = 0; i < frames; ++i) {
        a->gain += (target-a->gain)*.0007;
        a->water += (power[area]-a->water)*.00011;
        a->music_gain += (song_target-a->music_gain)*.0007;
        if (a->gain < .00005 && target == 0 && a->music_gain < .00005 && song_target == 0
            && !song_playing) {
            *out++ = 0;
            *out++ = 0;
            continue;
        }
        double t = a->clock;
        a->clock += 1.0/SAMPLE_RATE;
        a->rng ^= a->rng << 13;
        a->rng ^= a->rng >> 17;
        a->rng ^= a->rng << 5;
        double noise = a->rng/2147483648.0-1;
        a->low += (noise-a->low)*.008;
        a->current += (noise-a->current)*.0019;
        double swell = .65+.27*wave(a,t*.117)+.08*wave(a,t*.193);
        double wash = (a->low-a->current)*a->water*swell;
        double bed = (a->current*.57 + .031*wave(a, t*39.997)
            + .024*wave(a, t*60.03)*(.55+.4*wave(a, t*.11))) * a->water;
        double detail = .015*wave(a, t*98.01)*(.5+.5*wave(a, t*.073));
        double period = fmod(t, 7.9);
        if (period < .68)
            detail += .033*(1-period/.68)*wave(a, 230*period+270*period*period)
                *wave(a, period*2.5)*wave(a, period*2.5);
        if (a->chime > .0001) {
            detail += .12*a->chime*(wave(a, t*436)+.45*wave(a, t*654));
            a->chime *= .99988;
        }
        double pan = .25*wave(a,t*.143);
        double left = (bed+detail+wash*(.57-pan))*a->gain;
        double right = (bed-detail*.59+wash*(.57+pan))*a->gain;
        if (music_ready && a->music_pos < a->music_frames && (state & MUSIC_CUED)) {
            left += .98*a->music_gain*a->music[a->music_pos*2];
            right += .98*a->music_gain*a->music[a->music_pos*2+1];
            if (state & MUSIC_ACTIVE)
                ++a->music_pos;
        }
        *out++ = (float)clamp(left, -1, 1);
        *out++ = (float)clamp(right, -1, 1);
    }
}

static bool link_sdl(Audio *a)
{
    const char *names[] = {"libSDL2-2.0.so.0", "libSDL2.so", "libSDL2-2.0.0.dylib"};
    for (size_t i = 0; i < sizeof(names)/sizeof(*names) && !a->lib; ++i)
        a->lib = dlopen(names[i], RTLD_NOW | RTLD_LOCAL);
    if (!a->lib)
        return false;
#define LINK(member, symbol) if (!(a->member = dlsym(a->lib, symbol))) return false
    LINK(init, "SDL_InitSubSystem");
    LINK(error, "SDL_GetError");
    LINK(quit, "SDL_QuitSubSystem");
    LINK(open, "SDL_OpenAudioDevice");
    LINK(pause, "SDL_PauseAudioDevice");
    LINK(close, "SDL_CloseAudioDevice");
    LINK(rw_file, "SDL_RWFromFile");
    LINK(load_wav, "SDL_LoadWAV_RW");
    LINK(free_wav, "SDL_FreeWAV");
    LINK(new_stream, "SDL_NewAudioStream");
    LINK(stream_put, "SDL_AudioStreamPut");
    LINK(stream_flush, "SDL_AudioStreamFlush");
    LINK(stream_avail, "SDL_AudioStreamAvailable");
    LINK(stream_get, "SDL_AudioStreamGet");
    LINK(stream_free, "SDL_FreeAudioStream");
#undef LINK
    return true;
}

static void load_music(Audio *a, const char *path, uint16_t format)
{
    FILE *file = fopen(path, "rb");
    if (!file) {
        perror(path);
        return;
    }
    bool fits = fseek(file, 0, SEEK_END) == 0 && ftell(file) <= 128L*1024*1024;
    fclose(file);
    if (!fits) {
        fprintf(stderr, "Music file is too large: %s\n", path);
        return;
    }
    AudioSpec wave_spec = {0};
    uint8_t *data = NULL;
    uint32_t count = 0;
    void *rw = a->rw_file(path, "rb");
    if (!rw || !a->load_wav(rw, 1, &wave_spec, &data, &count)) {
        fprintf(stderr, "Could not open WAV: %s\n", path);
        return;
    }
    void *stream = a->new_stream(wave_spec.format, wave_spec.channels, wave_spec.freq,
        format, 2, SAMPLE_RATE);
    if (stream && count <= 128U*1024*1024 && a->stream_put(stream, data, (int)count) == 0
        && a->stream_flush(stream) == 0) {
        int bytes = a->stream_avail(stream);
        if (bytes > 0 && bytes <= 192*1024*1024) {
            a->music = malloc((size_t)bytes);
            if (a->music)
                a->music_frames = a->stream_get(stream, a->music, bytes)/(2*(int)sizeof(float));
        }
    }
    if (stream)
        a->stream_free(stream);
    a->free_wav(data);
    if (a->music_frames <= 0) {
        a->music_frames = 0;
        fprintf(stderr, "Could not convert WAV: %s\n", path);
    }
}

static void *preload_music(void *context)
{
    Audio *a = context;
    load_music(a, a->music_path, a->mix_format);
    atomic_store(&a->track_status, a->music_frames > 0 ? TRACK_READY : TRACK_UNAVAILABLE);
    return NULL;
}

Audio *audio_open(const char *music_path)
{
    Audio *a = calloc(1, sizeof(*a));
    if (!a)
        return NULL;
    if (!link_sdl(a)) {
        fprintf(stderr, "ARPEGGI audio: SDL2 audio support is unavailable.\n");
        audio_close(a);
        return NULL;
    }
    if (a->init(0x10) < 0) {
        fprintf(stderr, "ARPEGGI audio: %s\n", a->error());
        audio_close(a);
        return NULL;
    }
    a->initialized = true;
    atomic_init(&a->volume, 0);
    atomic_init(&a->state, 0);
    atomic_init(&a->track_status, TRACK_UNAVAILABLE);
    atomic_init(&a->event, 0);
    atomic_init(&a->area, 0);
    a->rng = 45197;
    for (int i = 0; i < WAVE_SIZE; ++i)
        a->sine[i] = (float)sin(i*TAU/WAVE_SIZE);
    unsigned short endian = 1;
    uint16_t format = *(unsigned char *)&endian ? AUDIO_F32LE : AUDIO_F32BE;
    AudioSpec want = {.freq = SAMPLE_RATE, .format = format, .channels = 2,
        .samples = 1024, .callback = mix, .userdata = a};
    a->device = a->open(NULL, 0, &want, NULL, 0);
    if (!a->device) {
        fprintf(stderr, "ARPEGGI audio: %s\n", a->error());
        audio_close(a);
        return NULL;
    }
    if (music_path && (a->music_path = strdup(music_path))) {
        a->mix_format = format;
        atomic_store(&a->track_status, TRACK_LOADING);
        a->loader_started = pthread_create(&a->loader, NULL, preload_music, a) == 0;
        if (!a->loader_started)
            preload_music(a);
    }
    a->pause(a->device, 0);
    return a;
}

bool audio_music_loading(const Audio *a)
{
    return a && atomic_load(&a->track_status) == TRACK_LOADING;
}

void audio_play(Audio *a, int volume, bool playing, int area, bool cued, bool music_playing)
{
    if (a) {
        atomic_store(&a->volume, volume);
        atomic_store(&a->area, area);
        int state = playing ? AMBIENCE_ACTIVE : 0;
        if (cued)
            state |= MUSIC_CUED | (music_playing ? MUSIC_ACTIVE : 0);
        atomic_store(&a->state, state);
    }
}

void audio_event(Audio *a)
{
    if (a)
        atomic_store(&a->event, 1);
}

void audio_close(Audio *a)
{
    if (a) {
        if (a->device)
            a->close(a->device);
        if (a->loader_started)
            pthread_join(a->loader, NULL);
        if (a->initialized)
            a->quit(0x10);
        if (a->lib)
            dlclose(a->lib);
        free(a->music);
        free(a->music_path);
        free(a);
    }
}
