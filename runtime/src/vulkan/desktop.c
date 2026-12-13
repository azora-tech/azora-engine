#define SDL_MAIN_HANDLED
#include "host.h"
#include <SDL.h>
#include <SDL_vulkan.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef _WIN32
#include <direct.h>
#define chdir _chdir
#else
#include <unistd.h>
#endif

void vkEnterWorkingDirectory(void) {
    const char *path = getenv("AZORA_WORKING_DIRECTORY");
    if (path && *path && chdir(path) != 0)
        perror("AZORA_WORKING_DIRECTORY");
}

static SDL_Window *window;
static SDL_GameController *pads[4];
static char *clipboard;
static int width, height;
static double mouse[2];

void hostClose(void) {
    for (int i = 0; i < 4; i++) {
        if (pads[i])
            SDL_GameControllerClose(pads[i]);
        pads[i] = NULL;
    }
    SDL_free(clipboard);
    clipboard = NULL;
    if (window) {
        SDL_DestroyWindow(window);
        window = NULL;
    }
    SDL_Quit();
}
int64_t vkWindowOpen(const char *title, int w, int h) {
    SDL_SetMainReady();
    if (!getenv("AZORA_SHADER_DIR")) {
        char *base = SDL_GetBasePath();
        if (base) {
            char *folder = SDL_malloc(strlen(base) + sizeof("shaders"));
            if (folder) {
                sprintf(folder, "%sshaders", base);
                SDL_setenv("AZORA_SHADER_DIR", folder, 0);
                SDL_free(folder);
            }
            SDL_free(base);
        }
    }
    width = w;
    height = h;
    const char *offscreen = getenv("AZORA_HEADLESS");
    if (offscreen && !strcmp(offscreen, "1"))
        return 1;
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMECONTROLLER) == 0) {
        window = SDL_CreateWindow(title, SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, w, h,
                                  SDL_WINDOW_VULKAN | SDL_WINDOW_RESIZABLE);
        if (window) {
            SDL_StartTextInput();
            return (intptr_t)window;
        }
    }
    fprintf(stderr, "azora-vulkan: SDL: %s\n", SDL_GetError());
    hostClose();
    return 0;
}
int hostExtensions(const char **out) {
    if (!window)
        return 0;
    unsigned count = 0;
    if (!SDL_Vulkan_GetInstanceExtensions(window, &count, NULL) || count > 30 ||
        !SDL_Vulkan_GetInstanceExtensions(window, &count, out))
        return -1;
    return count;
}
VkSurfaceKHR hostSurface(VkInstance instance) {
    VkSurfaceKHR surface;
    return SDL_Vulkan_CreateSurface(window, instance, &surface) ? surface : VK_NULL_HANDLE;
}
int vkMobilePerformance(void) { return 0; }
double vkTouchAxisX(double x, double y, double w, double h, double travel) { return 0.0; }
int vkHasTouch(void) { return 0; }
int vkTouchIn(double x, double y, double w, double h, int edge) { return 0; }
int vkWindowSize(int axis) { return axis ? height : width; }
double vkClock(void) { return (double)SDL_GetPerformanceCounter() / SDL_GetPerformanceFrequency(); }
double vkMouse(int axis) { return mouse[axis]; }
void vkFullscreen(void) {
    if (window)
        SDL_SetWindowFullscreen(
            window, SDL_GetWindowFlags(window) & SDL_WINDOW_FULLSCREEN ? 0 : SDL_WINDOW_FULLSCREEN_DESKTOP);
}
const char *vkClipboard(void) {
    SDL_free(clipboard);
    clipboard = SDL_GetClipboardText();
    return clipboard ? clipboard : "";
}
void vkCopyText(const char *text) { SDL_SetClipboardText(text); }
double vkController(int index, int button) {
    if (index < 0 || index >= 4 || !pads[index])
        return 0;
    if (button < 0)
        return 1;
    if (button >= 20) {
        double value =
            SDL_GameControllerGetAxis(pads[index], (SDL_GameControllerAxis)(button - 20)) / 32768.0;
        return button % 2 ? -value : value;
    }
    if (button == 6 || button == 7)
        return SDL_GameControllerGetAxis(pads[index], button == 6 ? SDL_CONTROLLER_AXIS_TRIGGERLEFT
                                                                  : SDL_CONTROLLER_AXIS_TRIGGERRIGHT) /
               32768.0;
    static const int map[] = {0, 1, 2, 3, 9, 10, 0, 0, 4, 6, 7, 8, 11, 12, 13, 14, 5};
    return button < 17 ? SDL_GameControllerGetButton(pads[index], (SDL_GameControllerButton)map[button]) : 0;
}
static int keyCode(SDL_Keycode k) {
    if (k >= 'a' && k <= 'z')
        return k - 'a' + 'A';
    if (k >= SDLK_F1 && k <= SDLK_F12)
        return k - SDLK_F1 + 1021;
    switch (k) {
    case SDLK_LEFT:
        return 1001;
    case SDLK_RIGHT:
        return 1002;
    case SDLK_UP:
        return 1003;
    case SDLK_DOWN:
        return 1004;
    case SDLK_LSHIFT:
    case SDLK_RSHIFT:
        return 1005;
    case SDLK_LCTRL:
    case SDLK_RCTRL:
        return 1006;
    case SDLK_LALT:
    case SDLK_RALT:
        return 1007;
    case SDLK_LGUI:
    case SDLK_RGUI:
        return 1008;
    case SDLK_CAPSLOCK:
        return 1009;
    case SDLK_INSERT:
        return 1010;
    case SDLK_DELETE:
        return 1011;
    case SDLK_HOME:
        return 1012;
    case SDLK_END:
        return 1013;
    case SDLK_PAGEUP:
        return 1014;
    case SDLK_PAGEDOWN:
        return 1015;
    default:
        return k > 0 && k < 128 ? k : 0;
    }
}
int vkPoll(int64_t state) {
    uint8_t *s = (uint8_t *)state;
    memset(s + 2048, 0, 2048);
    memset(s + 4100, 0, 556);
    if (!window)
        return 1;
    do {
        SDL_Event event;
        while (SDL_PollEvent(&event)) {
            switch (event.type) {
            case SDL_QUIT:
                return 0;
            case SDL_WINDOWEVENT:
                if (event.window.event == SDL_WINDOWEVENT_CLOSE)
                    return 0;
                if (event.window.event == SDL_WINDOWEVENT_FOCUS_LOST) {
                    memset(s, 0, 2048);
                    memset(s + 4096, 0, 3);
                }
                break;
            case SDL_KEYDOWN:
            case SDL_KEYUP: {
                int k = keyCode(event.key.keysym.sym);
                if (k) {
                    s[k] = event.type == SDL_KEYDOWN;
                    if (s[k])
                        s[k + 2048] |= event.key.repeat ? 2 : 1;
                }
                break;
            }
            case SDL_TEXTINPUT: {
                int64_t *n = (int64_t *)(s + 4120);
                size_t length = strlen(event.text.text);
                if (*n + length < 512) {
                    memcpy(s + 4128 + *n, event.text.text, length + 1);
                    *n += length;
                }
                break;
            }
            case SDL_MOUSEBUTTONDOWN:
            case SDL_MOUSEBUTTONUP: {
                int b = event.button.button == SDL_BUTTON_LEFT    ? 0
                        : event.button.button == SDL_BUTTON_RIGHT ? 1
                                                                  : 2;
                s[4096 + b] = event.type == SDL_MOUSEBUTTONDOWN;
                s[4100 + b] |= s[4096 + b];
                mouse[0] = event.button.x;
                mouse[1] = event.button.y;
                break;
            }
            case SDL_MOUSEMOTION:
                mouse[0] = event.motion.x;
                mouse[1] = event.motion.y;
                break;
            case SDL_MOUSEWHEEL:
                *(double *)(s + 4104) += event.wheel.preciseX;
                *(double *)(s + 4112) += event.wheel.preciseY;
                break;
            case SDL_MULTIGESTURE:
                *(double *)(s + 4640) += event.mgesture.dDist;
                break;
            case SDL_CONTROLLERDEVICEADDED:
                for (int i = 0; i < 4; i++)
                    if (!pads[i]) {
                        pads[i] = SDL_GameControllerOpen(event.cdevice.which);
                        break;
                    }
                break;
            case SDL_CONTROLLERDEVICEREMOVED:
                for (int i = 0; i < 4; i++)
                    if (pads[i] && !SDL_GameControllerGetAttached(pads[i])) {
                        SDL_GameControllerClose(pads[i]);
                        pads[i] = NULL;
                    }
            }
        }
        SDL_Vulkan_GetDrawableSize(window, &width, &height);
        if (width > 0 && height > 0 && !(SDL_GetWindowFlags(window) & SDL_WINDOW_MINIMIZED))
            return 1;
        SDL_Delay(16);
    } while (1);
}
