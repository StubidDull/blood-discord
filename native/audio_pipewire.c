// Microphone and speakers through PipeWire, Linux' sound system.
//
// PipeWire calls us from its own thread and must never wait. So this file keeps two ring buffers:
// one from the microphone to Blood, one from Blood to the speakers. Each has exactly one writer
// and one reader, which makes them safe without locks.
// All sound is 48 kHz, stereo, 16 bit: the format Discord uses.
#include <pipewire/pipewire.h>
#include <spa/param/audio/format-utils.h>
#include <stdatomic.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#define RATE 48000
#define CHANNELS 2
#define RING 32768u  // samples, a power of two: about 340 ms

typedef struct {
    int16_t data[RING];
    atomic_uint_fast64_t written, read;
} Ring;

typedef struct {
    struct pw_thread_loop* loop;
    struct pw_stream *mic, *speaker;
    Ring from_mic, to_speaker;
    atomic_int failed;
} Audio;

static size_t ring_len(Ring* r) {
    return (size_t)(atomic_load_explicit(&r->written, memory_order_acquire) -
                    atomic_load_explicit(&r->read, memory_order_acquire));
}

static size_t ring_put(Ring* r, const int16_t* in, size_t n) {
    uint64_t w = atomic_load_explicit(&r->written, memory_order_relaxed);
    size_t room = RING - ring_len(r);
    if (n > room) n = room;
    for (size_t i = 0; i < n; i++) r->data[(w + i) % RING] = in[i];
    atomic_store_explicit(&r->written, w + n, memory_order_release);
    return n;
}

static size_t ring_take(Ring* r, int16_t* out, size_t n) {
    uint64_t at = atomic_load_explicit(&r->read, memory_order_relaxed);
    size_t have = ring_len(r);
    if (n > have) n = have;
    for (size_t i = 0; i < n; i++) out[i] = r->data[(at + i) % RING];
    atomic_store_explicit(&r->read, at + n, memory_order_release);
    return n;
}

static void on_mic(void* user) {
    Audio* a = user;
    struct pw_buffer* b = pw_stream_dequeue_buffer(a->mic);
    if (!b) return;
    struct spa_data* d = &b->buffer->datas[0];
    if (d->data && d->chunk->offset <= d->maxsize) {
        size_t bytes = SPA_MIN(d->chunk->size, d->maxsize - d->chunk->offset);
        ring_put(&a->from_mic, SPA_PTROFF(d->data, d->chunk->offset, int16_t), bytes / sizeof(int16_t));
    }
    pw_stream_queue_buffer(a->mic, b);
}

static void on_speaker(void* user) {
    Audio* a = user;
    struct pw_buffer* b = pw_stream_dequeue_buffer(a->speaker);
    if (!b) return;
    struct spa_data* d = &b->buffer->datas[0];
    if (d->data) {
        const uint32_t stride = sizeof(int16_t) * CHANNELS;
        uint32_t frames = d->maxsize / stride;
        if (b->requested) frames = SPA_MIN(frames, (uint32_t)b->requested);
        size_t want = (size_t)frames * CHANNELS;
        size_t got = ring_take(&a->to_speaker, d->data, want);
        memset((int16_t*)d->data + got, 0, (want - got) * sizeof(int16_t));
        d->chunk->offset = 0;
        d->chunk->stride = (int32_t)stride;
        d->chunk->size = frames * stride;
    }
    pw_stream_queue_buffer(a->speaker, b);
}

static void on_state(void* user, enum pw_stream_state old, enum pw_stream_state state, const char* error) {
    (void)error;
    // "Unconnected" later on means that PipeWire itself is gone, for example restarted.
    if (state == PW_STREAM_STATE_ERROR || (state == PW_STREAM_STATE_UNCONNECTED && old != state)) atomic_store(&((Audio*)user)->failed, 1);
}

static const struct pw_stream_events mic_events = {
  PW_VERSION_STREAM_EVENTS, .state_changed = on_state, .process = on_mic};
static const struct pw_stream_events speaker_events = {
  PW_VERSION_STREAM_EVENTS, .state_changed = on_state, .process = on_speaker};

// `target` is the name of a device, or "" for the one chosen in the system settings.
static struct pw_stream* open_stream(Audio* a, const char* name, const char* category, enum pw_direction direction,
                                     const struct pw_stream_events* events, const char* target) {
    struct pw_properties* props =
      pw_properties_new(PW_KEY_MEDIA_TYPE, "Audio", PW_KEY_MEDIA_CATEGORY, category, PW_KEY_MEDIA_ROLE,
                        "Communication", PW_KEY_APP_NAME, "Blood Discord", PW_KEY_NODE_LATENCY, "480/48000", NULL);
    if (props && target[0]) pw_properties_set(props, PW_KEY_TARGET_OBJECT, target);
    struct pw_stream* s = pw_stream_new_simple(pw_thread_loop_get_loop(a->loop), name, props, events, a);
    if (!s) return NULL;
    uint8_t space[1024];
    struct spa_pod_builder builder = SPA_POD_BUILDER_INIT(space, sizeof space);
    const struct spa_pod* format = spa_format_audio_raw_build(
      &builder, SPA_PARAM_EnumFormat,
      &SPA_AUDIO_INFO_RAW_INIT(.format = SPA_AUDIO_FORMAT_S16, .rate = RATE, .channels = CHANNELS,
                               .position = {SPA_AUDIO_CHANNEL_FL, SPA_AUDIO_CHANNEL_FR}));
    enum pw_stream_flags flags =
      PW_STREAM_FLAG_AUTOCONNECT | PW_STREAM_FLAG_MAP_BUFFERS | PW_STREAM_FLAG_RT_PROCESS;
    if (pw_stream_connect(s, direction, PW_ID_ANY, flags, &format, 1) < 0) {
        pw_stream_destroy(s);
        return NULL;
    }
    return s;
}

void bd_audio_close(Audio* a) {
    if (!a) return;
    if (a->loop) pw_thread_loop_stop(a->loop);
    if (a->mic) pw_stream_destroy(a->mic);
    if (a->speaker) pw_stream_destroy(a->speaker);
    if (a->loop) pw_thread_loop_destroy(a->loop);
    free(a);
}

static void copy_name(char out[256], const uint8_t* in, size_t len) {
    if (len > 255) len = 0;  // no real device has such a name: use the default
    memcpy(out, in, len);
    out[len] = '\0';
}

// Empty names mean: the devices chosen in the system settings.
Audio* bd_audio_open(const uint8_t* mic, size_t mic_len, const uint8_t* speaker, size_t speaker_len) {
    char mic_name[256], speaker_name[256];
    copy_name(mic_name, mic, mic_len);
    copy_name(speaker_name, speaker, speaker_len);
    pw_init(NULL, NULL);
    Audio* a = calloc(1, sizeof *a);
    if (!a) return NULL;
    a->loop = pw_thread_loop_new("blood-discord-audio", NULL);
    if (a->loop) {
        a->mic = open_stream(a, "Microphone", "Capture", PW_DIRECTION_INPUT, &mic_events, mic_name);
        a->speaker = open_stream(a, "Voice chat", "Playback", PW_DIRECTION_OUTPUT, &speaker_events, speaker_name);
    }
    if (!a->mic || !a->speaker || pw_thread_loop_start(a->loop) < 0) {
        bd_audio_close(a);
        return NULL;
    }
    return a;
}

// Really stops the microphone (on = 0), so that the desktop no longer shows it as in use.
void bd_audio_mic(Audio* a, int32_t on) {
    pw_thread_loop_lock(a->loop);
    pw_stream_set_active(a->mic, on != 0);
    pw_thread_loop_unlock(a->loop);
}

// 1 = working, 0 = PipeWire reported an error.
int32_t bd_audio_ok(Audio* a) { return !atomic_load(&a->failed); }

// How many microphone samples are waiting.
size_t bd_audio_waiting(Audio* a) { return ring_len(&a->from_mic); }

size_t bd_audio_read(Audio* a, int16_t* out, size_t n) { return ring_take(&a->from_mic, out, n); }

size_t bd_audio_write(Audio* a, const int16_t* in, size_t n) { return ring_put(&a->to_speaker, in, n); }
