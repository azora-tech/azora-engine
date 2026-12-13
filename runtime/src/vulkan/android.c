#define VK_USE_PLATFORM_ANDROID_KHR
#include "host.h"
#include <android_native_app_glue.h>
#include <android/log.h>
#include <android/keycodes.h>
#include <android/window.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <sys/stat.h>
#include <unistd.h>

static struct android_app *app;
static uint8_t *input;
static bool resumed;
static double mouse[2];
static int primary = -1;
static int keyCode(int k) {
    if (k >= AKEYCODE_A && k <= AKEYCODE_Z)
        return 'A' + k - AKEYCODE_A;
    if (k >= AKEYCODE_0 && k <= AKEYCODE_9)
        return '0' + k - AKEYCODE_0;
    switch (k) {
    case AKEYCODE_BACK:
    case AKEYCODE_ESCAPE:
        return 27;
    case AKEYCODE_SPACE:
        return 32;
    case AKEYCODE_ENTER:
        return 13;
    case AKEYCODE_DEL:
        return 8;
    case AKEYCODE_TAB:
        return 9;
    case AKEYCODE_DPAD_LEFT:
        return 1001;
    case AKEYCODE_DPAD_RIGHT:
        return 1002;
    case AKEYCODE_DPAD_UP:
        return 1003;
    case AKEYCODE_DPAD_DOWN:
        return 1004;
    case AKEYCODE_SHIFT_LEFT:
    case AKEYCODE_SHIFT_RIGHT:
        return 1005;
    case AKEYCODE_CTRL_LEFT:
    case AKEYCODE_CTRL_RIGHT:
        return 1006;
    case AKEYCODE_ALT_LEFT:
    case AKEYCODE_ALT_RIGHT:
        return 1007;
    default:
        return 0;
    }
}
static int32_t event(struct android_app *a, AInputEvent *ev) {
    if (!input)
        return 0;
    if (AInputEvent_getType(ev) == AINPUT_EVENT_TYPE_KEY) {
        int key = keyCode(AKeyEvent_getKeyCode(ev));
        if (!key)
            return 0;
        input[key] = AKeyEvent_getAction(ev) == AKEY_EVENT_ACTION_DOWN;
        if (input[key])
            input[key + 2048] |= AKeyEvent_getRepeatCount(ev) ? 2 : 1;
        return 1;
    }
    if (AInputEvent_getType(ev) != AINPUT_EVENT_TYPE_MOTION)
        return 0;
    int action = AMotionEvent_getAction(ev), kind = action & AMOTION_EVENT_ACTION_MASK;
    size_t index =
        (action & AMOTION_EVENT_ACTION_POINTER_INDEX_MASK) >> AMOTION_EVENT_ACTION_POINTER_INDEX_SHIFT;
    if (kind == AMOTION_EVENT_ACTION_CANCEL) {
        input[4096] = 0;
        primary = -1;
        return 1;
    }
    if (kind == AMOTION_EVENT_ACTION_DOWN) {
        primary = AMotionEvent_getPointerId(ev, 0);
        input[4096] = input[4100] = 1;
    }
    for (size_t i = 0; i < AMotionEvent_getPointerCount(ev); i++) {
        if (AMotionEvent_getPointerId(ev, i) != primary)
            continue;
        mouse[0] = AMotionEvent_getX(ev, i);
        mouse[1] = AMotionEvent_getY(ev, i);
        if (kind == AMOTION_EVENT_ACTION_UP || (kind == AMOTION_EVENT_ACTION_POINTER_UP && i == index)) {
            input[4096] = 0;
            primary = -1;
        }
        break;
    }
    return 1;
}
static void lifecycle(struct android_app *a, int32_t command) {
    if (command == APP_CMD_TERM_WINDOW)
        detachSurface();
    if (command == APP_CMD_RESUME)
        resumed = true;
    if (command == APP_CMD_PAUSE) {
        resumed = false;
        primary = -1;
        if (input)
            memset(input, 0, 4656);
    }
}
static bool pump(bool wait) {
    struct android_poll_source *source = NULL;
    int events;
    int id = ALooper_pollOnce(wait ? -1 : 0, NULL, &events, (void **)&source);
    if (id >= 0 && source)
        source->process(app, source);
    return id >= 0;
}
int vkPoll(int64_t state) {
    input = (uint8_t *)state;
    if (input) {
        memset(input + 2048, 0, 2048);
        memset(input + 4100, 0, 556);
    }
    while (!app->destroyRequested) {
        bool ready = resumed && app->window && ANativeWindow_getWidth(app->window) > 0 &&
                     ANativeWindow_getHeight(app->window) > 0;
        if (!pump(!ready) && ready)
            return 1;
    }
    return 0;
}
int64_t vkWindowOpen(const char *title, int w, int h) { return vkPoll(0) ? (int64_t)app->window : 0; }
int vkWindowSize(int axis) {
    return axis ? ANativeWindow_getHeight(app->window) : ANativeWindow_getWidth(app->window);
}
double vkClock(void) {
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return t.tv_sec + t.tv_nsec * 1e-9;
}
double vkMouse(int axis) { return mouse[axis]; }
void vkFullscreen(void) { ANativeActivity_setWindowFlags(app->activity, AWINDOW_FLAG_FULLSCREEN, 0); }
const char *vkClipboard(void) { return ""; }
void vkCopyText(const char *text) {}
double vkController(int index, int button) { return 0; }
int hostExtensions(const char **out) {
    out[0] = VK_KHR_SURFACE_EXTENSION_NAME;
    out[1] = VK_KHR_ANDROID_SURFACE_EXTENSION_NAME;
    return 2;
}
VkSurfaceKHR hostSurface(VkInstance instance) {
    VkAndroidSurfaceCreateInfoKHR ci = {VK_STRUCTURE_TYPE_ANDROID_SURFACE_CREATE_INFO_KHR, NULL, 0,
                                        app->window};
    VkSurfaceKHR surface;
    return vkCreateAndroidSurfaceKHR(instance, &ci, NULL, &surface) == VK_SUCCESS ? surface : VK_NULL_HANDLE;
}
// android_main has already unpacked the game into the private data directory.
void vkEnterWorkingDirectory(void) {}
void hostClose(void) {
    input = NULL;
    primary = -1;
}

// Native engine file APIs use paths, including mmap. Unpack only the generated
// asset list under the app's private directory, preserving relative names.
static bool unpack(AAssetManager *manager) {
    AAsset *list = AAssetManager_open(manager, "azora-files", AASSET_MODE_BUFFER);
    if (!list)
        return false;
    size_t len = AAsset_getLength(list);
    char *names = malloc(len + 1);
    if (!names || AAsset_read(list, names, len) != (int)len) {
        AAsset_close(list);
        free(names);
        return false;
    }
    names[len] = 0;
    AAsset_close(list);
    bool ok = true;
    char *state = NULL;
    for (char *name = strtok_r(names, "\n", &state); name; name = strtok_r(NULL, "\n", &state)) {
        if (name[0] == '/' || strstr(name, "../")) {
            ok = false;
            break;
        }
        for (char *p = name; *p; p++)
            if (*p == '/') {
                *p = 0;
                mkdir(name, 0700);
                *p = '/';
            }
        AAsset *asset = AAssetManager_open(manager, name, AASSET_MODE_STREAMING);
        if (!asset) {
            ok = false;
            break;
        }
        FILE *out = fopen(name, "wb");
        if (!out) {
            AAsset_close(asset);
            ok = false;
            break;
        }
        char data[16384];
        int n;
        while ((n = AAsset_read(asset, data, sizeof data)) > 0)
            if (fwrite(data, 1, n, out) != (size_t)n) {
                ok = false;
                break;
            }
        if (fclose(out) || n < 0)
            ok = false;
        AAsset_close(asset);
        if (!ok)
            break;
    }
    free(names);
    return ok;
}
extern int main(void);
void android_main(struct android_app *instance) {
    app = instance;
    resumed = false;
    app->onAppCmd = lifecycle;
    app->onInputEvent = event;
    const char *path = app->activity->internalDataPath;
    mkdir(path, 0700);
    if (chdir(path) == 0 && unpack(app->activity->assetManager)) {
        setenv("AZORA_SHADER_DIR", "shaders", 1);
        main();
    } else
        __android_log_print(ANDROID_LOG_ERROR, "Azora", "Asset extraction failed");
    input = NULL;
    if (!app->destroyRequested)
        ANativeActivity_finish(app->activity);
    while (!app->destroyRequested)
        pump(true);
    app = NULL;
}
