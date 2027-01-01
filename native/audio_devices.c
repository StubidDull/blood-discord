// Lists the microphones and speakers PipeWire knows.
#include <pipewire/pipewire.h>
#include <stdint.h>
#include <string.h>

typedef struct {
    struct pw_main_loop* loop;
    uint8_t* out;
    size_t cap, len;
    int last_question;
} Finder;

// Tabs and line breaks separate the entries, so they may not be part of a name.
static void put_text(Finder* f, const char* text) {
    for (; *text; text++) f->out[f->len++] = (*text == '\t' || *text == '\n') ? ' ' : (uint8_t)*text;
}

// Adds a line such as "M<tab>name<tab>description". M is a microphone, S are speakers.
static void put_line(Finder* f, char kind, const char* name, const char* label) {
    if (f->len + strlen(name) + strlen(label) + 4 > f->cap) return;
    f->out[f->len++] = (uint8_t)kind;
    f->out[f->len++] = '\t';
    put_text(f, name);
    f->out[f->len++] = '\t';
    put_text(f, label);
    f->out[f->len++] = '\n';
}

static void on_global(void* user, uint32_t id, uint32_t permissions, const char* type, uint32_t version,
                      const struct spa_dict* props) {
    (void)id, (void)permissions, (void)version;
    if (!props || strcmp(type, PW_TYPE_INTERFACE_Node) != 0) return;
    const char* class = spa_dict_lookup(props, PW_KEY_MEDIA_CLASS);
    const char* name = spa_dict_lookup(props, PW_KEY_NODE_NAME);
    if (!class || !name) return;
    const char* label = spa_dict_lookup(props, PW_KEY_NODE_DESCRIPTION);
    if (!label) label = name;
    int both = strncmp(class, "Audio/Duplex", 12) == 0;
    if (both || strncmp(class, "Audio/Source", 12) == 0) put_line(user, 'M', name, label);
    if (both || strncmp(class, "Audio/Sink", 10) == 0) put_line(user, 'S', name, label);
}

static void on_done(void* user, uint32_t id, int seq) {
    Finder* f = user;
    if (id == PW_ID_CORE && seq == f->last_question) pw_main_loop_quit(f->loop);
}

static void on_error(void* user, uint32_t id, int seq, int res, const char* message) {
    (void)id, (void)seq, (void)res, (void)message;
    pw_main_loop_quit(((Finder*)user)->loop);
}

static void on_timeout(void* user, uint64_t expirations) {
    (void)expirations;
    pw_main_loop_quit(((Finder*)user)->loop);
}

static const struct pw_registry_events registry_events = {PW_VERSION_REGISTRY_EVENTS, .global = on_global};
static const struct pw_core_events core_events = {PW_VERSION_CORE_EVENTS, .done = on_done, .error = on_error};

// Writes the list into `out` and returns its length, or -1 if PipeWire can't be reached.
// Gives up after one second.
int64_t bd_audio_devices(uint8_t* out, size_t cap) {
    pw_init(NULL, NULL);
    Finder f = {.out = out, .cap = cap};
    int64_t result = -1;
    f.loop = pw_main_loop_new(NULL);
    if (!f.loop) return -1;
    struct pw_loop* loop = pw_main_loop_get_loop(f.loop);
    struct pw_context* context = pw_context_new(loop, NULL, 0);
    struct pw_core* core = context ? pw_context_connect(context, NULL, 0) : NULL;
    if (core) {
        struct spa_hook core_hook, registry_hook;
        struct pw_registry* registry = pw_core_get_registry(core, PW_VERSION_REGISTRY, 0);
        pw_core_add_listener(core, &core_hook, &core_events, &f);
        pw_registry_add_listener(registry, &registry_hook, &registry_events, &f);
        // PipeWire answers in order: once this is answered, we have seen every device.
        f.last_question = pw_core_sync(core, PW_ID_CORE, 0);
        struct timespec second = {.tv_sec = 1};
        struct spa_source* timer = pw_loop_add_timer(loop, on_timeout, &f);
        pw_loop_update_timer(loop, timer, &second, NULL, false);
        pw_main_loop_run(f.loop);
        pw_loop_destroy_source(loop, timer);
        pw_proxy_destroy((struct pw_proxy*)registry);
        pw_core_disconnect(core);
        result = (int64_t)f.len;
    }
    if (context) pw_context_destroy(context);
    pw_main_loop_destroy(f.loop);
    return result;
}
