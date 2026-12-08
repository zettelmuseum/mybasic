#include <jni.h>
#include "my_basic.h"

#include <ctype.h>
#include <errno.h>
#include <math.h>
#include <pthread.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <sys/stat.h>
#include <unistd.h>

#define OUTPUT_CAP 65536
#define FRAME_CAP 262144
#define INPUT_CAP 4096
#define KEY_CAP 128

static pthread_mutex_t g_mutex = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t g_cond = PTHREAD_COND_INITIALIZER;
static char g_output[OUTPUT_CAP];
static char g_frame[FRAME_CAP];
static char g_input[INPUT_CAP];
static int g_input_ready = 0;
static int g_running = 0;
static int g_keys[KEY_CAP];
static int g_key_head = 0;
static int g_key_tail = 0;
static float g_touch_x = 0;
static float g_touch_y = 0;
static int g_touch_down = 0;
static float g_touch_start_x = 0;
static float g_touch_start_y = 0;
static int g_screen_w = 360;
static int g_screen_h = 480;
static float g_density = 1.0f;
static char g_storage[1024] = {0};

static JNIEnv *g_env = NULL;
static jclass g_bridge_class = NULL;
static jmethodID g_vibrate_method = NULL;
static jmethodID g_beep_method = NULL;
static jmethodID g_toast_method = NULL;

static void output_append(const char *text) {
    if (!text) return;
    pthread_mutex_lock(&g_mutex);
    size_t used = strlen(g_output);
    if (used < OUTPUT_CAP - 1) {
        size_t remain = OUTPUT_CAP - used - 1;
        strncat(g_output, text, remain);
    }
    pthread_mutex_unlock(&g_mutex);
}

static void frame_append(const char *fmt, ...) {
    char line[2048];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(line, sizeof(line), fmt, ap);
    va_end(ap);

    pthread_mutex_lock(&g_mutex);
    size_t used = strlen(g_frame);
    size_t len = strlen(line);
    if (used + len + 2 < FRAME_CAP) {
        memcpy(g_frame + used, line, len);
        g_frame[used + len] = '\n';
        g_frame[used + len + 1] = '\0';
    }
    pthread_mutex_unlock(&g_mutex);
}

static int basic_print(struct mb_interpreter_t *s, const char *fmt, ...) {
    (void)s;
    char buffer[8192];
    va_list ap;
    va_start(ap, fmt);
    int n = vsnprintf(buffer, sizeof(buffer), fmt, ap);
    va_end(ap);
    if (n > 0) output_append(buffer);
    return n;
}

static int basic_input(struct mb_interpreter_t *s, const char *prompt, char *buffer, int count) {
    (void)s;
    if (prompt && *prompt) output_append(prompt);
    if (!buffer || count <= 0) return 0;

    pthread_mutex_lock(&g_mutex);
    g_input_ready = 0;
    while (g_running && !g_input_ready) pthread_cond_wait(&g_cond, &g_mutex);
    if (!g_running) {
        buffer[0] = '\0';
        pthread_mutex_unlock(&g_mutex);
        return 0;
    }
    size_t n = strlen(g_input);
    if (n >= (size_t)count) n = (size_t)count - 1;
    memcpy(buffer, g_input, n);
    buffer[n] = '\0';
    g_input_ready = 0;
    pthread_mutex_unlock(&g_mutex);
    output_append(buffer);
    output_append("\n");
    return (int)n;
}

static int pop_int(struct mb_interpreter_t *s, void **l, int_t *v) {
    return mb_pop_int(s, l, v);
}

static int fn_gfx_cls(struct mb_interpreter_t *s, void **l) {
    int_t color = -16777216;
    mb_check(mb_attempt_open_bracket(s, l));
    if (mb_has_arg(s, l)) mb_check(pop_int(s, l, &color));
    mb_check(mb_attempt_close_bracket(s, l));
    pthread_mutex_lock(&g_mutex);
    g_frame[0] = '\0';
    pthread_mutex_unlock(&g_mutex);
    frame_append("C|%d", (int)color);
    return MB_FUNC_OK;
}

static int fn_gfx_rect(struct mb_interpreter_t *s, void **l) {
    int_t x, y, w, h, color = -1;
    mb_check(mb_attempt_open_bracket(s, l));
    mb_check(pop_int(s, l, &x)); mb_check(pop_int(s, l, &y));
    mb_check(pop_int(s, l, &w)); mb_check(pop_int(s, l, &h));
    if (mb_has_arg(s, l)) mb_check(pop_int(s, l, &color));
    mb_check(mb_attempt_close_bracket(s, l));
    frame_append("R|%d|%d|%d|%d|%d", (int)x, (int)y, (int)w, (int)h, (int)color);
    return MB_FUNC_OK;
}

static int fn_gfx_line(struct mb_interpreter_t *s, void **l) {
    int_t x1, y1, x2, y2, color = -1, width = 2;
    mb_check(mb_attempt_open_bracket(s, l));
    mb_check(pop_int(s, l, &x1)); mb_check(pop_int(s, l, &y1));
    mb_check(pop_int(s, l, &x2)); mb_check(pop_int(s, l, &y2));
    if (mb_has_arg(s, l)) mb_check(pop_int(s, l, &color));
    if (mb_has_arg(s, l)) mb_check(pop_int(s, l, &width));
    mb_check(mb_attempt_close_bracket(s, l));
    frame_append("L|%d|%d|%d|%d|%d|%d", (int)x1, (int)y1, (int)x2, (int)y2, (int)color, (int)width);
    return MB_FUNC_OK;
}

static int fn_gfx_circle(struct mb_interpreter_t *s, void **l) {
    int_t x, y, radius, color = -1;
    mb_check(mb_attempt_open_bracket(s, l));
    mb_check(pop_int(s, l, &x)); mb_check(pop_int(s, l, &y));
    mb_check(pop_int(s, l, &radius));
    if (mb_has_arg(s, l)) mb_check(pop_int(s, l, &color));
    mb_check(mb_attempt_close_bracket(s, l));
    frame_append("O|%d|%d|%d|%d", (int)x, (int)y, (int)radius, (int)color);
    return MB_FUNC_OK;
}

static int fn_gfx_text(struct mb_interpreter_t *s, void **l) {
    int_t x, y, color = -1, size = 18;
    char *text = NULL;
    mb_check(mb_attempt_open_bracket(s, l));
    mb_check(pop_int(s, l, &x)); mb_check(pop_int(s, l, &y));
    mb_check(mb_pop_string(s, l, &text));
    if (mb_has_arg(s, l)) mb_check(pop_int(s, l, &color));
    if (mb_has_arg(s, l)) mb_check(pop_int(s, l, &size));
    mb_check(mb_attempt_close_bracket(s, l));
    char clean[1200];
    size_t j = 0;
    if (text) {
        for (size_t i = 0; text[i] && j < sizeof(clean) - 1; ++i) {
            char c = text[i];
            clean[j++] = (c == '|' || c == '\n' || c == '\r') ? ' ' : c;
        }
    }
    clean[j] = '\0';
    frame_append("T|%d|%d|%d|%d|%s", (int)x, (int)y, (int)size, (int)color, clean);
    return MB_FUNC_OK;
}

static int fn_virtual_button(struct mb_interpreter_t *s, void **l) {
    int_t id, x, y, w, h, color = -13487566;
    char *label = NULL;
    mb_check(mb_attempt_open_bracket(s, l));
    mb_check(pop_int(s, l, &id));
    mb_check(pop_int(s, l, &x));
    mb_check(pop_int(s, l, &y));
    mb_check(pop_int(s, l, &w));
    mb_check(pop_int(s, l, &h));
    mb_check(mb_pop_string(s, l, &label));
    if (mb_has_arg(s, l)) mb_check(pop_int(s, l, &color));
    mb_check(mb_attempt_close_bracket(s, l));

    if (id < 1 || id > 255 || w <= 0 || h <= 0) return MB_FUNC_OK;
    char clean[512];
    size_t j = 0;
    if (label) {
        for (size_t i = 0; label[i] && j < sizeof(clean) - 1; ++i) {
            char c = label[i];
            clean[j++] = (c == '|' || c == '\n' || c == '\r') ? ' ' : c;
        }
    }
    clean[j] = '\0';
    frame_append("B|%d|%d|%d|%d|%d|%d|%s",
                 (int)id, (int)x, (int)y, (int)w, (int)h, (int)color, clean);
    return MB_FUNC_OK;
}

static int fn_waitkey(struct mb_interpreter_t *s, void **l) {
    int_t timeout = 250;
    int key = 0;
    mb_check(mb_attempt_open_bracket(s, l));
    if (mb_has_arg(s, l)) mb_check(pop_int(s, l, &timeout));
    mb_check(mb_attempt_close_bracket(s, l));

    pthread_mutex_lock(&g_mutex);
    struct timespec until;
    if (timeout > 0) {
        clock_gettime(CLOCK_REALTIME, &until);
        until.tv_sec += timeout / 1000;
        until.tv_nsec += (long)(timeout % 1000) * 1000000L;
        if (until.tv_nsec >= 1000000000L) { until.tv_sec++; until.tv_nsec -= 1000000000L; }
    }
    while (g_running && g_key_head == g_key_tail) {
        int rc = timeout > 0 ? pthread_cond_timedwait(&g_cond, &g_mutex, &until)
                             : pthread_cond_wait(&g_cond, &g_mutex);
        if (rc == ETIMEDOUT) break;
    }
    if (g_key_head != g_key_tail) {
        key = g_keys[g_key_head];
        g_key_head = (g_key_head + 1) % KEY_CAP;
    } else if (!g_running) {
        key = 6;
    }
    pthread_mutex_unlock(&g_mutex);
    mb_check(mb_push_int(s, l, key));
    return MB_FUNC_OK;
}

static int fn_screenwidth(struct mb_interpreter_t *s, void **l) {
    mb_check(mb_attempt_open_bracket(s, l));
    mb_check(mb_attempt_close_bracket(s, l));
    pthread_mutex_lock(&g_mutex); int w = g_screen_w; pthread_mutex_unlock(&g_mutex);
    return mb_push_int(s, l, w);
}
static int fn_screenheight(struct mb_interpreter_t *s, void **l) {
    mb_check(mb_attempt_open_bracket(s, l));
    mb_check(mb_attempt_close_bracket(s, l));
    pthread_mutex_lock(&g_mutex); int h = g_screen_h; pthread_mutex_unlock(&g_mutex);
    return mb_push_int(s, l, h);
}
static int fn_density(struct mb_interpreter_t *s, void **l) {
    mb_check(mb_attempt_open_bracket(s, l));
    mb_check(mb_attempt_close_bracket(s, l));
    pthread_mutex_lock(&g_mutex); float d = g_density; pthread_mutex_unlock(&g_mutex);
    return mb_push_real(s, l, (real_t)d);
}
static int fn_touchx(struct mb_interpreter_t *s, void **l) {
    mb_check(mb_attempt_open_bracket(s, l)); mb_check(mb_attempt_close_bracket(s, l));
    pthread_mutex_lock(&g_mutex); int v = (int)g_touch_x; pthread_mutex_unlock(&g_mutex);
    return mb_push_int(s, l, v);
}
static int fn_touchy(struct mb_interpreter_t *s, void **l) {
    mb_check(mb_attempt_open_bracket(s, l)); mb_check(mb_attempt_close_bracket(s, l));
    pthread_mutex_lock(&g_mutex); int v = (int)g_touch_y; pthread_mutex_unlock(&g_mutex);
    return mb_push_int(s, l, v);
}
static int fn_touchdown(struct mb_interpreter_t *s, void **l) {
    mb_check(mb_attempt_open_bracket(s, l)); mb_check(mb_attempt_close_bracket(s, l));
    pthread_mutex_lock(&g_mutex); int v = g_touch_down; pthread_mutex_unlock(&g_mutex);
    return mb_push_int(s, l, v);
}

static int fn_touchstartx(struct mb_interpreter_t *s, void **l) {
    mb_check(mb_attempt_open_bracket(s, l)); mb_check(mb_attempt_close_bracket(s, l));
    pthread_mutex_lock(&g_mutex); int v = (int)g_touch_start_x; pthread_mutex_unlock(&g_mutex);
    return mb_push_int(s, l, v);
}
static int fn_touchstarty(struct mb_interpreter_t *s, void **l) {
    mb_check(mb_attempt_open_bracket(s, l)); mb_check(mb_attempt_close_bracket(s, l));
    pthread_mutex_lock(&g_mutex); int v = (int)g_touch_start_y; pthread_mutex_unlock(&g_mutex);
    return mb_push_int(s, l, v);
}

static int fn_android_str(struct mb_interpreter_t *s, void **l) {
    mb_value_t value;
    char buffer[96];

    mb_check(mb_attempt_open_bracket(s, l));
    mb_check(mb_pop_value(s, l, &value));
    mb_check(mb_attempt_close_bracket(s, l));

    buffer[0] = '\0';
    if (value.type == MB_DT_INT) {
        snprintf(buffer, sizeof(buffer), "%d", (int)value.value.integer);
    } else if (value.type == MB_DT_REAL) {
        snprintf(buffer, sizeof(buffer), "%.9g", (double)value.value.float_point);
    } else if (value.type == MB_DT_STRING && value.value.string) {
        snprintf(buffer, sizeof(buffer), "%s", value.value.string);
    }
    return mb_push_string(s, l, mb_memdup(buffer, (unsigned)strlen(buffer) + 1));
}

static int fn_random(struct mb_interpreter_t *s, void **l) {
    int_t max = 100;
    mb_check(mb_attempt_open_bracket(s, l));
    if (mb_has_arg(s, l)) mb_check(pop_int(s, l, &max));
    mb_check(mb_attempt_close_bracket(s, l));
    if (max <= 1) return mb_push_int(s, l, 0);
    return mb_push_int(s, l, rand() % max);
}

static int basic_step(struct mb_interpreter_t *s, void **l, const char *file, int pos,
                      unsigned short row, unsigned short col) {
    (void)s; (void)l; (void)file; (void)pos; (void)row; (void)col;
    pthread_mutex_lock(&g_mutex);
    int active = g_running;
    pthread_mutex_unlock(&g_mutex);
    return active ? MB_FUNC_OK : MB_EXTENDED_ABORT;
}

static long long monotonic_ms(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (long long)ts.tv_sec * 1000LL + ts.tv_nsec / 1000000LL;
}
static int fn_millis(struct mb_interpreter_t *s, void **l) {
    mb_check(mb_attempt_open_bracket(s, l)); mb_check(mb_attempt_close_bracket(s, l));
    return mb_push_int(s, l, (int_t)(monotonic_ms() & 0x7fffffff));
}

static int fn_sleep(struct mb_interpreter_t *s, void **l) {
    int_t ms = 0;
    mb_check(mb_attempt_open_bracket(s, l));
    mb_check(pop_int(s, l, &ms));
    mb_check(mb_attempt_close_bracket(s, l));
    if (ms > 0) {
        struct timespec ts = { ms / 1000, (long)(ms % 1000) * 1000000L };
        while (nanosleep(&ts, &ts) == -1 && errno == EINTR) {}
    }
    return MB_FUNC_OK;
}

static void call_bridge(jmethodID method, int value, const char *message) {
    if (!g_env || !g_bridge_class || !method) return;
    if (message) {
        jstring jmsg = (*g_env)->NewStringUTF(g_env, message);
        if (jmsg) {
            (*g_env)->CallStaticVoidMethod(g_env, g_bridge_class, method, jmsg);
            (*g_env)->DeleteLocalRef(g_env, jmsg);
        }
    } else {
        (*g_env)->CallStaticVoidMethod(g_env, g_bridge_class, method, (jint)value);
    }
    if ((*g_env)->ExceptionCheck(g_env)) (*g_env)->ExceptionClear(g_env);
}
static int fn_vibrate(struct mb_interpreter_t *s, void **l) {
    int_t ms = 60;
    mb_check(mb_attempt_open_bracket(s, l));
    if (mb_has_arg(s, l)) mb_check(pop_int(s, l, &ms));
    mb_check(mb_attempt_close_bracket(s, l));
    if (ms < 1) ms = 1; if (ms > 2000) ms = 2000;
    call_bridge(g_vibrate_method, (int)ms, NULL);
    return MB_FUNC_OK;
}
static int fn_beep(struct mb_interpreter_t *s, void **l) {
    mb_check(mb_attempt_open_bracket(s, l)); mb_check(mb_attempt_close_bracket(s, l));
    call_bridge(g_beep_method, 0, NULL);
    return MB_FUNC_OK;
}
static int fn_toast(struct mb_interpreter_t *s, void **l) {
    char *message = NULL;
    mb_check(mb_attempt_open_bracket(s, l));
    mb_check(mb_pop_string(s, l, &message));
    mb_check(mb_attempt_close_bracket(s, l));
    call_bridge(g_toast_method, 0, message ? message : "");
    return MB_FUNC_OK;
}
static int fn_android(struct mb_interpreter_t *s, void **l) {
    mb_check(mb_attempt_open_bracket(s, l)); mb_check(mb_attempt_close_bracket(s, l));
    return mb_push_string(s, l, mb_memdup("Android", 8));
}

static int safe_file_path(const char *name, char *out, size_t cap) {
    if (!name || !*name || strlen(name) > 80 || strstr(name, "..")) return 0;
    for (const char *p = name; *p; ++p) {
        if (!(isalnum((unsigned char)*p) || *p == '_' || *p == '-' || *p == '.')) return 0;
    }
    if (!g_storage[0]) return 0;
    int n = snprintf(out, cap, "%s/%s", g_storage, name);
    return n > 0 && (size_t)n < cap;
}
static int fn_writefile(struct mb_interpreter_t *s, void **l) {
    char *name = NULL, *data = NULL;
    mb_check(mb_attempt_open_bracket(s, l));
    mb_check(mb_pop_string(s, l, &name));
    mb_check(mb_pop_string(s, l, &data));
    mb_check(mb_attempt_close_bracket(s, l));
    char path[1200]; int ok = 0;
    if (safe_file_path(name, path, sizeof(path))) {
        FILE *f = fopen(path, "wb");
        if (f) { size_t n = data ? strlen(data) : 0; ok = fwrite(data ? data : "", 1, n, f) == n; fclose(f); }
    }
    return mb_push_int(s, l, ok);
}
static int fn_readfile(struct mb_interpreter_t *s, void **l) {
    char *name = NULL, data[65536];
    mb_check(mb_attempt_open_bracket(s, l));
    mb_check(mb_pop_string(s, l, &name));
    mb_check(mb_attempt_close_bracket(s, l));
    size_t n = 0; char path[1200];
    if (safe_file_path(name, path, sizeof(path))) {
        FILE *f = fopen(path, "rb");
        if (f) { n = fread(data, 1, sizeof(data) - 1, f); fclose(f); }
    }
    data[n] = '\0';
    return mb_push_string(s, l, mb_memdup(data, (unsigned)n + 1));
}
static int fn_fileexists(struct mb_interpreter_t *s, void **l) {
    char *name = NULL, path[1200]; struct stat st;
    mb_check(mb_attempt_open_bracket(s, l));
    mb_check(mb_pop_string(s, l, &name));
    mb_check(mb_attempt_close_bracket(s, l));
    int exists = safe_file_path(name, path, sizeof(path)) && stat(path, &st) == 0;
    return mb_push_int(s, l, exists);
}
static int fn_deletefile(struct mb_interpreter_t *s, void **l) {
    char *name = NULL, path[1200];
    mb_check(mb_attempt_open_bracket(s, l));
    mb_check(mb_pop_string(s, l, &name));
    mb_check(mb_attempt_close_bracket(s, l));
    return mb_push_int(s, l, safe_file_path(name, path, sizeof(path)) && unlink(path) == 0);
}

static void register_android_api(struct mb_interpreter_t *bas) {
    mb_set_printer(bas, basic_print);
    mb_set_inputer(bas, basic_input);
    mb_debug_set_stepped_handler(bas, basic_step, NULL);
    mb_register_func(bas, "GFX_CLS", fn_gfx_cls);
    mb_register_func(bas, "GFX_RECT", fn_gfx_rect);
    mb_register_func(bas, "GFX_LINE", fn_gfx_line);
    mb_register_func(bas, "GFX_CIRCLE", fn_gfx_circle);
    mb_register_func(bas, "GFX_TEXT", fn_gfx_text);
    mb_register_func(bas, "VIRTUAL_BUTTON", fn_virtual_button);
    mb_register_func(bas, "WAITKEY", fn_waitkey);
    mb_register_func(bas, "SCREENWIDTH", fn_screenwidth);
    mb_register_func(bas, "SCREENHEIGHT", fn_screenheight);
    mb_register_func(bas, "DENSITY", fn_density);
    mb_register_func(bas, "TOUCHX", fn_touchx);
    mb_register_func(bas, "TOUCHY", fn_touchy);
    mb_register_func(bas, "TOUCHDOWN", fn_touchdown);
    mb_register_func(bas, "TOUCHSTARTX", fn_touchstartx);
    mb_register_func(bas, "TOUCHSTARTY", fn_touchstarty);
    mb_register_func(bas, "ANDROID_RANDOM", fn_random);
    mb_register_func(bas, "ANDROID_STR", fn_android_str);
    mb_register_func(bas, "MILLIS", fn_millis);
    mb_register_func(bas, "SLEEP", fn_sleep);
    mb_register_func(bas, "ANDROID_VIBRATE", fn_vibrate);
    mb_register_func(bas, "ANDROID_BEEP", fn_beep);
    mb_register_func(bas, "ANDROID_TOAST", fn_toast);
    mb_register_func(bas, "ANDROID", fn_android);
    mb_register_func(bas, "WRITEFILE", fn_writefile);
    mb_register_func(bas, "READFILE", fn_readfile);
    mb_register_func(bas, "FILEEXISTS", fn_fileexists);
    mb_register_func(bas, "DELETEFILE", fn_deletefile);
}

#ifndef MYBASIC_TEST
JNIEXPORT void JNICALL
Java_de_zettelmuseum_mybasic_NativeBridge_run(JNIEnv *env, jclass clazz, jstring source, jstring storage) {
    const char *code = source ? (*env)->GetStringUTFChars(env, source, NULL) : "";
    const char *dir = storage ? (*env)->GetStringUTFChars(env, storage, NULL) : "";
    struct mb_interpreter_t *bas = NULL;
    int rc = MB_FUNC_OK;

    g_env = env;
    g_bridge_class = (jclass)(*env)->NewGlobalRef(env, clazz);
    g_vibrate_method = (*env)->GetStaticMethodID(env, clazz, "onNativeVibrate", "(I)V");
    g_beep_method = (*env)->GetStaticMethodID(env, clazz, "onNativeBeep", "()V");
    g_toast_method = (*env)->GetStaticMethodID(env, clazz, "onNativeToast", "(Ljava/lang/String;)V");

    pthread_mutex_lock(&g_mutex);
    g_running = 1; g_input_ready = 0; g_key_head = g_key_tail = 0;
    g_output[0] = '\0'; g_frame[0] = '\0';
    pthread_mutex_unlock(&g_mutex);

    if (dir && *dir) {
        snprintf(g_storage, sizeof(g_storage), "%s/mybasic", dir);
        mkdir(g_storage, 0700);
    }
    srand((unsigned)(time(NULL) ^ getpid()));

    rc = mb_init();
    if (rc == MB_FUNC_OK) rc = mb_open(&bas);
    if (rc == MB_FUNC_OK && bas) {
        register_android_api(bas);
        rc = mb_load_string(bas, code ? code : "", true);
        if (rc == MB_FUNC_OK) rc = mb_run(bas, true);
    }

    if (rc == MB_EXTENDED_ABORT && !g_running) {
        output_append("\\n[Stopped]\\n");
    } else if (rc != MB_FUNC_OK && rc != MB_FUNC_END) {
        const char *file = NULL; int pos = 0; unsigned short row = 0, col = 0;
        mb_error_e err = bas ? mb_get_last_error(bas, &file, &pos, &row, &col) : (mb_error_e)0;
        char message[1024];
        snprintf(message, sizeof(message), "\nMY-BASIC error %d at %u:%u: %s\n",
                 (int)err, (unsigned)row, (unsigned)col, mb_get_error_desc(err));
        output_append(message);
    } else {
        output_append("\n[Program finished]\n");
    }

    if (bas) mb_close(&bas);
    mb_dispose();

    pthread_mutex_lock(&g_mutex);
    g_running = 0;
    pthread_cond_broadcast(&g_cond);
    pthread_mutex_unlock(&g_mutex);

    if (g_bridge_class) (*env)->DeleteGlobalRef(env, g_bridge_class);
    g_bridge_class = NULL; g_vibrate_method = NULL; g_beep_method = NULL; g_toast_method = NULL;
    g_env = NULL;

    if (source && code) (*env)->ReleaseStringUTFChars(env, source, code);
    if (storage && dir) (*env)->ReleaseStringUTFChars(env, storage, dir);
}

JNIEXPORT void JNICALL Java_de_zettelmuseum_mybasic_NativeBridge_stop(JNIEnv *env, jclass clazz) {
    (void)env; (void)clazz;
    pthread_mutex_lock(&g_mutex); g_running = 0; pthread_cond_broadcast(&g_cond); pthread_mutex_unlock(&g_mutex);
}
JNIEXPORT jstring JNICALL Java_de_zettelmuseum_mybasic_NativeBridge_getOutput(JNIEnv *env, jclass clazz) {
    (void)clazz;
    pthread_mutex_lock(&g_mutex);
    char *copy = strdup(g_output);
    pthread_mutex_unlock(&g_mutex);
    jstring result = (*env)->NewStringUTF(env, copy ? copy : "");
    free(copy);
    return result;
}
JNIEXPORT jstring JNICALL Java_de_zettelmuseum_mybasic_NativeBridge_getFrame(JNIEnv *env, jclass clazz) {
    (void)clazz;
    pthread_mutex_lock(&g_mutex);
    char *copy = strdup(g_frame);
    pthread_mutex_unlock(&g_mutex);
    jstring result = (*env)->NewStringUTF(env, copy ? copy : "");
    free(copy);
    return result;
}
JNIEXPORT void JNICALL Java_de_zettelmuseum_mybasic_NativeBridge_sendKey(JNIEnv *env, jclass clazz, jint key) {
    (void)env; (void)clazz;
    pthread_mutex_lock(&g_mutex);
    int next = (g_key_tail + 1) % KEY_CAP;
    if (next == g_key_head) g_key_head = (g_key_head + 1) % KEY_CAP;
    g_keys[g_key_tail] = (int)key; g_key_tail = next;
    pthread_cond_broadcast(&g_cond);
    pthread_mutex_unlock(&g_mutex);
}
JNIEXPORT void JNICALL Java_de_zettelmuseum_mybasic_NativeBridge_sendTouch(JNIEnv *env, jclass clazz, jfloat x, jfloat y, jint action) {
    (void)env; (void)clazz;
    pthread_mutex_lock(&g_mutex);
    g_touch_x = x; g_touch_y = y;
    if (action == 1) { g_touch_start_x = x; g_touch_start_y = y; }
    g_touch_down = (action == 1 || action == 2);
    pthread_mutex_unlock(&g_mutex);
}
JNIEXPORT void JNICALL Java_de_zettelmuseum_mybasic_NativeBridge_setScreen(JNIEnv *env, jclass clazz, jint w, jint h, jfloat density) {
    (void)env; (void)clazz;
    pthread_mutex_lock(&g_mutex);
    g_screen_w = w > 0 ? w : 360; g_screen_h = h > 0 ? h : 480;
    g_density = density > 0 ? density : 1.0f;
    pthread_mutex_unlock(&g_mutex);
}
JNIEXPORT void JNICALL Java_de_zettelmuseum_mybasic_NativeBridge_submitInput(JNIEnv *env, jclass clazz, jstring text) {
    (void)clazz;
    const char *value = text ? (*env)->GetStringUTFChars(env, text, NULL) : "";
    pthread_mutex_lock(&g_mutex);
    snprintf(g_input, sizeof(g_input), "%s", value ? value : "");
    g_input_ready = 1;
    pthread_cond_broadcast(&g_cond);
    pthread_mutex_unlock(&g_mutex);
    if (text && value) (*env)->ReleaseStringUTFChars(env, text, value);
}
JNIEXPORT void JNICALL Java_de_zettelmuseum_mybasic_NativeBridge_clearOutput(JNIEnv *env, jclass clazz) {
    (void)env; (void)clazz;
    pthread_mutex_lock(&g_mutex); g_output[0] = '\0'; pthread_mutex_unlock(&g_mutex);
}

#else
int main(int argc, char **argv) {
    int failures = 0;
    if (argc < 2) {
        fprintf(stderr, "usage: mybasic_smoke <program.bas>...\n");
        return 2;
    }

    for (int file_index = 1; file_index < argc; ++file_index) {
        const char *path = argv[file_index];
        struct mb_interpreter_t *bas = NULL;
        int rc;

        memset(g_output, 0, sizeof(g_output));
        memset(g_frame, 0, sizeof(g_frame));
        memset(g_input, 0, sizeof(g_input));
        g_input_ready = 0;
        g_running = 1;
        g_screen_w = 360;
        g_screen_h = 600;
        g_density = 1.0f;
        g_key_head = 0;
        g_key_tail = 0;

        /* Play several frames, then send Escape so the sample must exit cleanly. */
        const int test_keys[] = {4, 1, 2, 3, 4, 6};
        for (size_t i = 0; i < sizeof(test_keys) / sizeof(test_keys[0]); ++i) {
            g_keys[g_key_tail] = test_keys[i];
            g_key_tail = (g_key_tail + 1) % KEY_CAP;
        }

        srand(1);
        rc = mb_init();
        if (rc == MB_FUNC_OK) rc = mb_open(&bas);
        if (rc == MB_FUNC_OK && bas) {
            register_android_api(bas);
            rc = mb_load_file(bas, path);
            if (rc == MB_FUNC_OK) rc = mb_run(bas, true);
        }

        if (rc == MB_FUNC_OK || rc == MB_FUNC_END) {
            printf("PASS %s\\n", path);
        } else {
            const char *file = NULL;
            int pos = 0;
            unsigned short row = 0, col = 0;
            mb_error_e err = bas ? mb_get_last_error(bas, &file, &pos, &row, &col) : (mb_error_e)0;
            fprintf(stderr, "FAIL %s: rc=%d error=%d at %u:%u: %s\\n",
                    path, rc, (int)err, (unsigned)row, (unsigned)col, mb_get_error_desc(err));
            failures++;
        }

        if (bas) mb_close(&bas);
        mb_dispose();
        g_running = 0;
    }

    return failures ? 1 : 0;
}
#endif
