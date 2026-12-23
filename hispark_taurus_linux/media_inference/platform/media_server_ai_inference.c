/*
 * media_server_ai_inference (3516): start the stock media_server with the AI inference
 * endpoint preloaded. The endpoint is a pure socket server; it does
 * not touch MPP/NNIE until the HDI client sends the first LOAD. The existing
 * media_server keeps ownership of MPP SYS/VB/NNIE and Camera/Audio.
 */
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

#define EXEC_FAIL_RC 127

static int exists(const char* path)
{
    return access(path, F_OK) == 0;
}

int main(int argc, char** argv)
{
    (void)argc;
    /* Keep the stock Media startup path when the upstream NNRT runtime is absent. */
    if (access("/usr/lib/libneural_network_runtime.so", R_OK) != 0) {
        (void)fprintf(stderr, "[media_server_ai_inference] NNRT runtime missing, stock fallback\n");
        (void)execv("/bin/media_server", argv);
        return EXEC_FAIL_RC;
    }
    if (!exists("/usr/lib/libsec_shared.so") || !exists("/usr/lib/libmedia_inference_service.so")) {
        (void)fprintf(stderr, "[media_server_ai_inference] inference payload missing, stock fallback\n");
        (void)execv("/bin/media_server", argv);
        return EXEC_FAIL_RC;
    }

    (void)setenv("LD_PRELOAD", "/usr/lib/libsec_shared.so:/usr/lib/libmedia_inference_service.so", 1);
    (void)setenv("NNRT_MEDIA_SOCKET", "/data/nnrt_media.sock", 1);
    (void)setenv("NNRT_MEDIA_LOG", "/data/nnrt_media.log", 1);
    // Media already owns SYS/VB/NNIE; do not re-init or tear it down.
    (void)setenv("NNRT_NNIE_INIT", "none", 1);
    (void)setenv("SVP_NNIE_INIT", "none", 1);

    (void)execv("/bin/media_server", argv);
    (void)fprintf(stderr, "[media_server_ai_inference] execv failed\n");
    return EXEC_FAIL_RC;
}
