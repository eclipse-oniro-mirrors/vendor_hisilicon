/*
 * media_server_ai_inference (3403): start the stock media_server with the AI inference
 * endpoint preloaded. The endpoint is a pure socket server; it does
 * not touch MPP/SVP until the HDI client sends the first LOAD. The stock
 * media_server keeps ownership of MPP SYS/VB/SVP and Camera/Audio.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#define PRELOAD_MAX 1024
#define EXEC_FAIL_RC 127

static int exists(const char* path)
{
    return access(path, F_OK) == 0;
}

static int AppendText(char* dst, size_t dstSize, size_t* used, const char* text)
{
    size_t length = strlen(text);
    if (*used + length >= dstSize) {
        return -1;
    }
    for (size_t i = 0; i < length; ++i) {
        dst[*used + i] = text[i];
    }
    *used += length;
    dst[*used] = '\0';
    return 0;
}

int main(int argc, char** argv)
{
    (void)argc;
    /* Keep the stock Media startup path when the upstream NNRT runtime is absent. */
    if (access("/usr/lib/libneural_network_runtime.so", R_OK) != 0) {
        if (fprintf(stderr, "[media_server_ai_inference] NNRT runtime missing, stock fallback\n") < 0) {
            /* Logging is best effort. */
        }
        (void)execv("/bin/media_server", argv);
        return EXEC_FAIL_RC;
    }
    if (!exists("/usr/lib/libsvp_acl.so") || !exists("/usr/lib/libmedia_inference_service.so")) {
        if (fprintf(stderr, "[media_server_ai_inference] inference payload missing, stock fallback\n") < 0) {
            /* Logging is best effort. */
        }
        (void)execv("/bin/media_server", argv);
        return EXEC_FAIL_RC;
    }

    const char* oldPreload = getenv("LD_PRELOAD");
    char preload[PRELOAD_MAX] = {0};
    size_t used = 0;
    if (oldPreload != NULL && oldPreload[0] != 0) {
        if (AppendText(preload, sizeof(preload), &used, oldPreload) != 0 ||
            AppendText(preload, sizeof(preload), &used, ":") != 0) {
            if (fprintf(stderr, "[media_server_ai_inference] LD_PRELOAD too long\n") < 0) {
                /* Logging is best effort. */
            }
            return EXEC_FAIL_RC;
        }
    }
    if (AppendText(preload, sizeof(preload), &used,
        "/usr/lib/libsec_shared.so:"
        "/usr/lib/libprotobuf-c.so:"
        "/usr/lib/libot_irq.so:"
        "/usr/lib/libot_osal.so:"
        "/usr/lib/libss_upvqe.so:"
        "/usr/lib/libss_dnvqe.so:"
        "/usr/lib/libss_voice_engine.so:"
        "/usr/lib/libot_base.so:"
        "/usr/lib/libss_mpi.so:"
        "/usr/lib/libot_sys.so:"
        "/usr/lib/libsvp_acl.so:"
        "/usr/lib/libmedia_inference_service.so") != 0) {
        if (fprintf(stderr, "[media_server_ai_inference] LD_PRELOAD too long\n") < 0) {
            /* Logging is best effort. */
        }
        return EXEC_FAIL_RC;
    }
    (void)setenv("LD_PRELOAD", preload, 1);
    (void)setenv("NNRT_MEDIA_SOCKET", "/data/nnrt_media.sock", 1);
    (void)setenv("NNRT_MEDIA_LOG", "/data/nnrt_media.log", 1);
    (void)execv("/bin/media_server", argv);
    if (fprintf(stderr, "[media_server_ai_inference] execv failed\n") < 0) {
        /* Logging is best effort. */
    }
    return EXEC_FAIL_RC;
}
