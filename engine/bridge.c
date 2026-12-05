#include <dlfcn.h>
#include <node_api.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

enum { SAMPLE_RATE = 48000, FRAME_MS = 10, FRAME_SAMPLES = SAMPLE_RATE * FRAME_MS / 1000 };

static napi_value fail(napi_env env, const char *message) {
    napi_throw_error(env, NULL, message);
    return NULL;
}

static napi_value process_pcm(napi_env env, napi_callback_info info) {
    napi_value args[3];
    size_t count = 3;
    char paths[3][4096];
    if (napi_get_cb_info(env, info, &count, args, NULL, NULL) != napi_ok || count != 3) {
        return fail(env, "Expected module, input PCM and output PCM paths");
    }
    for (size_t i = 0; i < count; i++) {
        size_t length;
        if (napi_get_value_string_utf8(env, args[i], NULL, 0, &length) != napi_ok ||
            length >= sizeof(paths[i])) {
            return fail(env, "Invalid file path");
        }
        napi_get_value_string_utf8(env, args[i], paths[i], sizeof(paths[i]), NULL);
    }

    void *module = dlopen(paths[0], RTLD_NOW | RTLD_LOCAL);
    if (!module) return fail(env, dlerror());
    int (*initialize)(void) = dlsym(module, "KrispInitializeExternal");
    void *(*setup)(int, int, bool) = dlsym(module, "KrispNCSetup");
    int (*process)(void *, int16_t *, size_t, int16_t *, size_t) = dlsym(module, "KrispNCProcess");
    void (*reset)(void *) = dlsym(module, "KrispNCReset");

    const char *error = NULL;
    void *session = NULL;
    FILE *input = NULL;
    FILE *output = NULL;
    if (!initialize || !setup || !process || !reset) {
        error = "Krisp exports are missing";
        goto done;
    }
    if (initialize() != 0 || !(session = setup(SAMPLE_RATE, FRAME_MS, false))) {
        error = "Krisp initialization failed";
        goto done;
    }
    input = fopen(paths[1], "rb");
    output = fopen(paths[2], "wb");
    if (!input || !output) {
        error = "Could not open PCM files";
        goto done;
    }

    int16_t source[FRAME_SAMPLES];
    int16_t filtered[FRAME_SAMPLES];
    size_t samples;
    while ((samples = fread(source, sizeof(*source), FRAME_SAMPLES, input)) > 0) {
        memset(source + samples, 0, (FRAME_SAMPLES - samples) * sizeof(*source));
        if (process(session, source, FRAME_SAMPLES, filtered, FRAME_SAMPLES) != 0) {
            error = "Krisp failed to process a frame";
            goto done;
        }
        if (fwrite(filtered, sizeof(*filtered), samples, output) != samples) {
            error = "Could not write processed PCM";
            goto done;
        }
    }
    if (ferror(input)) error = "Could not read PCM";

done:
    if (input) fclose(input);
    if (output && fclose(output) != 0 && !error) error = "Could not close processed PCM";
    if (session) reset(session);
    dlclose(module);
    if (error) return fail(env, error);
    napi_value result;
    napi_get_undefined(env, &result);
    return result;
}

NAPI_MODULE_INIT() {
    (void)exports;
    napi_value function;
    napi_create_function(env, "processPcm", NAPI_AUTO_LENGTH, process_pcm, NULL, &function);
    return function;
}
