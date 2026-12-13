// The window owns the surface lifetime. The device survives Android window changes.
#pragma once
#include <stdint.h>
#include <stdbool.h>
#include <vulkan/vulkan.h>

int hostExtensions(const char **out);
VkSurfaceKHR hostSurface(VkInstance instance);
void detachSurface(void);
int vkWindowSize(int axis);
double vkClock(void);
int writeFrame(const char *path, unsigned char *pixels, int width, int height, bool bgra);
void closeFonts(void);
void hostClose(void);
void closeAudio(void);
#ifdef __ANDROID__
void hostInputScale(double x, double y);
#endif
