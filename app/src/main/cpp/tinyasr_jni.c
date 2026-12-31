/*
 * JNI bridge between dev.tinyasr.app.TinyAsr and the tinyasr C API
 * (https://github.com/dkaraush/tinyasr, GPL-3.0-or-later).
 *
 * Unlike Telegram's monolithic libtmessages.so this library has no JNI_OnLoad
 * and no dependency on any Telegram Java class, so it loads in any app.
 *
 * All calls for one models object must come from the same thread while a
 * session or file of it is running; the Java side serialises them.
****** JNI bridge between dev.tinyasr.app.TinyAsr and the tinyasr C API v10 (TZF7)
****** (https://github.com/dkaraush/tinyasr).
 */
#define _GNU_SOURCE
#include <android/log.h>
#include <jni.h>
#include <sched.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "tinyasr.h"

typedef struct {
    tinyasr_session *raw;
    char lang[32];
} jni_session;

typedef struct {
    tinyasr_file *raw;
    char lang[32];
} jni_file;

/* Pins the calling thread to the big cores; returns their count (0: unknown). */
static int pin_to_big_cores(void) {
#ifdef __linux__
    static int cap[CPU_SETSIZE];
    int n = 0, max = 0, big = 0;
    for (; n < CPU_SETSIZE; n++) {
        char path[64];
        snprintf(path, sizeof path, "/sys/devices/system/cpu/cpu%d/cpu_capacity", n);
        FILE *f = fopen(path, "r");
        if (f == NULL) break;
        if (fscanf(f, "%d", &cap[n]) != 1) cap[n] = 0;
        fclose(f);
        if (cap[n] > max) max = cap[n];
    }
    cpu_set_t set;
    CPU_ZERO(&set);
    for (int i = 0; i < n; i++)
        if (max > 0 && cap[i] * 10 >= max * 9) {
            CPU_SET(i, &set);
            big++;
        }
    if (big > 0) sched_setaffinity(0, sizeof set, &set);
    return big;
#else
    return 0;
#endif
}

static char *dup_utf(JNIEnv *env, jstring s) {
    if (s == NULL) return NULL;
    const char *c = (*env)->GetStringUTFChars(env, s, NULL);
    if (c == NULL) return NULL;
    char *d = strdup(c);
    (*env)->ReleaseStringUTFChars(env, s, c);
    return d;
}

/* tinyasr v10 requires exactly ONE language code (never NULL, "" or "en,fr"). */
static void pick_single_lang(const tinyasr_models *m, const char *preferred,
                             const char *list, char *out, size_t out_sz) {
    const char *src = (preferred != NULL && preferred[0] != '\0') ? preferred : list;
    out[0] = '\0';
    if (src != NULL) {
        while (*src == ' ' || *src == ',' || *src == '\t') src++;
        size_t i = 0;
        while (src[i] != '\0' && src[i] != ',' && src[i] != ' ' && i + 1 < out_sz) {
            out[i] = src[i];
            i++;
        }
        out[i] = '\0';
    }
    if (out[0] == '\0' && m != NULL) {
        const char *first = tinyasr_lang(m, 0);
        if (first != NULL && first[0] != '\0') {
            snprintf(out, out_sz, "%s", first);
        }
    }
    if (out[0] == '\0') {
        snprintf(out, out_sz, "%s", "en");
    }
}

JNIEXPORT jint JNICALL
Java_dev_tinyasr_app_TinyAsr_nativeVersion(JNIEnv *env, jclass clazz) {
    (void)env; (void)clazz;
    return (jint)tinyasr_version();
}

/* Loads a .tzf pack and silero_vad.onnx directly from disk (streams tensors). */
JNIEXPORT jlong JNICALL
Java_dev_tinyasr_app_TinyAsr_nativeLoadPaths(JNIEnv *env, jclass clazz,
                                             jstring modelPath, jstring vadPath,
                                             jint threads) {
    (void)clazz;
    char *mp = dup_utf(env, modelPath);
    char *vp = dup_utf(env, vadPath);
    tinyasr_models *m = NULL;
    if (mp != NULL && vp != NULL) {
        char err[256] = {0};
        m = tinyasr_load_file(mp, vp, err, sizeof err);
        if (m == NULL) {
            __android_log_print(ANDROID_LOG_ERROR, "tinyasr", "tinyasr_load_file: %s", err);
        }
    } else {
        __android_log_print(ANDROID_LOG_ERROR, "tinyasr", "null model or VAD path");
    }
    free(mp);
    free(vp);
    if (m != NULL) {
        int big = pin_to_big_cores();
        int t = threads;
        if (t <= 0) t = big > 0 ? big : 2;
        if (t > 4) t = 4;
        tinyasr_set_threads(m, (uint32_t)t);
    }
    return (jlong)(intptr_t)m;
}

JNIEXPORT void JNICALL
Java_dev_tinyasr_app_TinyAsr_nativeFree(JNIEnv *env, jclass clazz, jlong m) {
    (void)env; (void)clazz;
    tinyasr_free((tinyasr_models *)(intptr_t)m);
}

JNIEXPORT jint JNICALL
Java_dev_tinyasr_app_TinyAsr_nativeChunkMs(JNIEnv *env, jclass clazz, jlong m) {
    (void)env; (void)clazz;
    return (jint)tinyasr_chunk_ms((const tinyasr_models *)(intptr_t)m);
}

JNIEXPORT jint JNICALL
Java_dev_tinyasr_app_TinyAsr_nativeLangCount(JNIEnv *env, jclass clazz, jlong m) {
    (void)env; (void)clazz;
    return (jint)tinyasr_lang_count((const tinyasr_models *)(intptr_t)m);
}

JNIEXPORT jstring JNICALL
Java_dev_tinyasr_app_TinyAsr_nativeLang(JNIEnv *env, jclass clazz, jlong m, jint i) {
    (void)clazz;
    const char *c = tinyasr_lang((const tinyasr_models *)(intptr_t)m, (uint32_t)i);
    return c == NULL ? NULL : (*env)->NewStringUTF(env, c);
}

JNIEXPORT jint JNICALL
Java_dev_tinyasr_app_TinyAsr_nativePinFast(JNIEnv *env, jclass clazz) {
    (void)env; (void)clazz;
    return pin_to_big_cores();
}

JNIEXPORT void JNICALL
Java_dev_tinyasr_app_TinyAsr_nativeSetThreads(JNIEnv *env, jclass clazz, jlong m, jint n) {
    (void)env; (void)clazz;
    tinyasr_set_threads((tinyasr_models *)(intptr_t)m, (uint32_t)(n < 1 ? 1 : n));
}

/* ---- streaming ---------------------------------------------------------- */

JNIEXPORT jlong JNICALL
Java_dev_tinyasr_app_TinyAsr_nativeSessionNew(JNIEnv *env, jclass clazz, jlong m,
                                              jstring langs, jstring startLang, jint beam) {
    (void)clazz;
    const tinyasr_models *models = (const tinyasr_models *)(intptr_t)m;
    if (models == NULL) return 0;
    char *l = dup_utf(env, langs);
    char *s = dup_utf(env, startLang);
    char lang[32];
    pick_single_lang(models, s, l, lang, sizeof lang);
    free(l);
    free(s);

    char err[256] = {0};
    tinyasr_session *raw = tinyasr_session_new(models, lang, NULL, (uint32_t)beam, 0, err, sizeof err);
    if (raw == NULL) {
        __android_log_print(ANDROID_LOG_ERROR, "tinyasr", "tinyasr_session_new(%s): %s", lang, err);
        return 0;
    }
    jni_session *w = (jni_session *)calloc(1, sizeof *w);
    if (w == NULL) {
        tinyasr_session_free(raw);
        return 0;
    }
    w->raw = raw;
    snprintf(w->lang, sizeof w->lang, "%s", lang);
    return (jlong)(intptr_t)w;
}

JNIEXPORT jstring JNICALL
Java_dev_tinyasr_app_TinyAsr_nativeSessionPush(JNIEnv *env, jclass clazz, jlong s,
                                               jfloatArray pcm, jint n) {
    (void)clazz;
    jni_session *w = (jni_session *)(intptr_t)s;
    if (w == NULL || w->raw == NULL || pcm == NULL || n <= 0) return NULL;
    jfloat *p = (*env)->GetFloatArrayElements(env, pcm, NULL);
    if (p == NULL) return NULL;
    const char *r = tinyasr_session_push(w->raw, p, (size_t)n);
    jstring out = r == NULL ? NULL : (*env)->NewStringUTF(env, r);
    (*env)->ReleaseFloatArrayElements(env, pcm, p, JNI_ABORT);
    return out;
}

JNIEXPORT jstring JNICALL
Java_dev_tinyasr_app_TinyAsr_nativeSessionFinish(JNIEnv *env, jclass clazz, jlong s) {
    (void)clazz;
    jni_session *w = (jni_session *)(intptr_t)s;
    if (w == NULL || w->raw == NULL) return NULL;
    const char *r = tinyasr_session_finish(w->raw);
    return r == NULL ? NULL : (*env)->NewStringUTF(env, r);
}

JNIEXPORT jstring JNICALL
Java_dev_tinyasr_app_TinyAsr_nativeSessionLang(JNIEnv *env, jclass clazz, jlong s) {
    (void)clazz;
    jni_session *w = (jni_session *)(intptr_t)s;
    if (w == NULL || w->lang[0] == '\0') return NULL;
    return (*env)->NewStringUTF(env, w->lang);
}

JNIEXPORT void JNICALL
Java_dev_tinyasr_app_TinyAsr_nativeSessionFree(JNIEnv *env, jclass clazz, jlong s) {
    (void)env; (void)clazz;
    jni_session *w = (jni_session *)(intptr_t)s;
    if (w != NULL) {
        tinyasr_session_free(w->raw);
        free(w);
    }
}

/* ---- whole file --------------------------------------------------------- */

JNIEXPORT jlong JNICALL
Java_dev_tinyasr_app_TinyAsr_nativeFileNew(JNIEnv *env, jclass clazz, jlong m,
                                           jfloatArray pcm, jint n, jstring langs, jint beam) {
    (void)clazz;
    const tinyasr_models *models = (const tinyasr_models *)(intptr_t)m;
    if (models == NULL || pcm == NULL || n <= 0) return 0;
    char *l = dup_utf(env, langs);
    char lang[32];
    pick_single_lang(models, NULL, l, lang, sizeof lang);
    free(l);

    char err[256] = {0};
    tinyasr_file *raw = tinyasr_file_new(models, lang, (uint32_t)beam, err, sizeof err);
    if (raw == NULL) {
        __android_log_print(ANDROID_LOG_ERROR, "tinyasr", "tinyasr_file_new(%s): %s", lang, err);
        return 0;
    }

    jfloat *p = (*env)->GetFloatArrayElements(env, pcm, NULL);
    if (p == NULL) {
        tinyasr_file_free(raw);
        return 0;
    }
    tinyasr_file_push(raw, p, (size_t)n);
    tinyasr_file_finish(raw);
    (*env)->ReleaseFloatArrayElements(env, pcm, p, JNI_ABORT);

    jni_file *w = (jni_file *)calloc(1, sizeof *w);
    if (w == NULL) {
        tinyasr_file_free(raw);
        return 0;
    }
    w->raw = raw;
    snprintf(w->lang, sizeof w->lang, "%s", lang);
    return (jlong)(intptr_t)w;
}

JNIEXPORT jstring JNICALL
Java_dev_tinyasr_app_TinyAsr_nativeFileNext(JNIEnv *env, jclass clazz, jlong f) {
    (void)clazz;
    jni_file *w = (jni_file *)(intptr_t)f;
    if (w == NULL || w->raw == NULL) return NULL;
    const char *r = tinyasr_file_next(w->raw);
    return r == NULL ? NULL : (*env)->NewStringUTF(env, r);
}

JNIEXPORT jstring JNICALL
Java_dev_tinyasr_app_TinyAsr_nativeFileLang(JNIEnv *env, jclass clazz, jlong f) {
    (void)clazz;
    jni_file *w = (jni_file *)(intptr_t)f;
    if (w == NULL || w->lang[0] == '\0') return NULL;
    return (*env)->NewStringUTF(env, w->lang);
}

JNIEXPORT jfloat JNICALL
Java_dev_tinyasr_app_TinyAsr_nativeFileProgress(JNIEnv *env, jclass clazz, jlong f) {
    (void)env; (void)clazz;
    jni_file *w = (jni_file *)(intptr_t)f;
    if (w == NULL || w->raw == NULL) return -1.0f;
    return (jfloat)tinyasr_file_progress(w->raw);
}

JNIEXPORT void JNICALL
Java_dev_tinyasr_app_TinyAsr_nativeFileFree(JNIEnv *env, jclass clazz, jlong f) {
    (void)env; (void)clazz;
    jni_file *w = (jni_file *)(intptr_t)f;
    if (w != NULL) {
        tinyasr_file_free(w->raw);
        free(w);
    }
}
