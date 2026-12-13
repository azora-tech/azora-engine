// Vulkan 1.0–1.4 bindings for engine.objc.device. Rendering policy, pass order,
// resource slots, uniforms and draws are shared with the Metal implementation.
// The engine records multiple command buffers on one thread and submits them
// in commit order, which can differ from their creation order.
#include "host.h"
#ifdef __ANDROID__
#include <android/log.h>
#endif
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <math.h>

typedef int64_t H;
_Static_assert(sizeof(void *) == sizeof(H), "Azora native handles require a 64-bit target");
#define PTR(T, x) ((T *)(intptr_t)(x))
#define HANDLE(x) ((H)(intptr_t)(x))
#define COUNT(x) (sizeof(x) / sizeof(*(x)))
#define CHECK(call)                                                                                          \
    do {                                                                                                     \
        VkResult result_ = (call);                                                                           \
        if (result_ != VK_SUCCESS) {                                                                         \
            fprintf(stderr, "azora-vulkan: %s failed (%d)\n", #call, result_);                               \
            goto fail;                                                                                       \
        }                                                                                                    \
    } while (0)

typedef struct Resource Resource;
struct Resource {
    Resource *next, **prev;
    void (*drop)(Resource *);
    int references;
};
typedef struct {
    float lo[3], hi[3];
} Bounds;
typedef struct {
    Resource base;
    Bounds *bounds;
    bool immutable, mapped;
    VkBuffer buffer;
    VkDeviceMemory memory;
    void *data;
    VkDeviceSize length;
} Buffer;
typedef struct {
    Resource base;
    VkImage image;
    VkImageView view, level0;
    VkDeviceMemory memory;
    VkFormat format;
    VkImageAspectFlags aspect;
    VkExtent3D size;
    uint32_t levels, pixel;
} Texture;
typedef struct {
    Resource base;
    uint32_t pixel, load, store;
    Texture *texture;
    VkClearValue clear;
    VkPipelineColorBlendAttachmentState blend;
} Attachment;
typedef struct Shader Shader;
typedef struct {
    Resource base;
    Attachment color[2], depth;
    Shader *vertex, *fragment;
} Specification;
typedef struct {
    // pixel must be at the same offset as in Attachment for gfxSetPixelFormat.
    Resource base;
    uint32_t pixel, width, height, depth, levels, usage, type, storage;
    uint32_t compare, write, min, mag;
} Options;
typedef struct {
    Resource base;
    VkCommandBuffer cmd;
    VkFramebuffer framebuffer;
    VkRenderPass pass;
    VkExtent2D extent;
    VkQueryPool queries;
    double start, end;
} Commands;
typedef struct Arena {
    struct Arena *next;
    Buffer *block;
    VkDeviceSize offset;
} Arena;
typedef struct Pool {
    struct Pool *next;
    VkDescriptorPool pool;
} Pool;
typedef struct {
    VkImage image;
    VkSemaphore done;
} PresentImage;

// Only recycle CPU-visible state after this slot's submission completes.
// Shared GPU images remain ordered by the existing queue barriers.
typedef struct {
    VkCommandPool commands;
    VkCommandBuffer uploads;
    VkCommandBuffer *buffers;
    uint32_t allocated, used;
    VkSemaphore acquired;
    VkFence fence;
    Resource *retired;
    Arena *arena;
    Pool *pools, *current;
    bool mapped;
} Flight;
#define FLIGHT (vk.flights[vk.slot])

static struct {
    VkInstance instance;
    uint32_t instanceVersion, deviceVersion;
    VkSurfaceKHR surface;
    VkPhysicalDevice physical;
    VkPhysicalDeviceProperties properties;
    VkPhysicalDeviceMemoryProperties memory;
    VkDevice device;
    VkQueue queue;
    uint32_t family, timestampBits;
    Flight flights[2];
    unsigned slot;
    bool pending;
    VkSwapchainKHR swapchain;
    VkFormat format;
    VkExtent2D extent, window;
    PresentImage *images;
    uint32_t count, index;
    bool headless, dirty, failed, presented;
    Texture *screen, *white;
    VkSampler samplers[16];
    Resource *live;
} vk;
#define DEV vk.device
#define GENERAL VK_IMAGE_LAYOUT_GENERAL

// Descriptor objects, encoders and discarded GPU allocations live until the
// submission that can reference them has finished. The live list also handles
// application-owned meshes left behind when the device is shut down.
static void *resource(size_t size, void (*drop)(Resource *), bool temporary) {
    Resource *r = calloc(1, size);
    if (!r) {
        fprintf(stderr, "azora-vulkan: out of memory\n");
        abort();
    }
    r->drop = drop;
    r->references = 1;
    Resource **head = temporary ? &FLIGHT.retired : &vk.live;
    r->next = *head;
    if (r->next)
        r->next->prev = &r->next;
    r->prev = head;
    *head = r;
    return r;
}
static void release(void *object) {
    Resource *r = object;
    if (!r || --r->references > 0)
        return;
    *r->prev = r->next;
    if (r->next)
        r->next->prev = r->prev;
    r->next = FLIGHT.retired;
    if (r->next)
        r->next->prev = &r->next;
    r->prev = &FLIGHT.retired;
    FLIGHT.retired = r;
}
static void collect(void) {
    while (FLIGHT.retired) {
        Resource *r = FLIGHT.retired;
        FLIGHT.retired = r->next;
        if (FLIGHT.retired)
            FLIGHT.retired->prev = &FLIGHT.retired;
        if (r->drop)
            r->drop(r);
        free(r);
    }
}
H gfxRelease(H object) {
    // ECS components can outlive App.shutdown. At that point the device
    // has already drained its live list, including these retained handles.
    if (DEV && object && object != HANDLE(&vk))
        release(PTR(Resource, object));
    return 0;
}
H gfxAutorelease(H object) {
    gfxRelease(object);
    return object;
}
H gfxNewCommandQueue(H device) { return device; }
H gfxLayer(H device, double scale) { return device; }
H gfxRenderPipelineDescriptor(void) { return HANDLE(resource(sizeof(Specification), NULL, false)); }
H gfxRenderPassDescriptor(void) { return HANDLE(resource(sizeof(Specification), NULL, true)); }
H gfxColor(H spec, H n) { return HANDLE(&PTR(Specification, spec)->color[n]); }
H gfxDepthAttachment(H spec) { return HANDLE(&PTR(Specification, spec)->depth); }
H gfxTextureDescriptor(void) { return HANDLE(resource(sizeof(Options), NULL, false)); }
H gfxDepthStencilDescriptor(void) { return gfxTextureDescriptor(); }
H gfxSamplerDescriptor(void) { return gfxTextureDescriptor(); }
H gfxDepthState(H device, H desc) {
    PTR(Resource, desc)->references++;
    return desc;
}
H gfxSamplerState(H device, H desc) { return gfxDepthState(device, desc); }
H gfxTexture2D(H format, H w, H h, H mip) {
    Options *o = resource(sizeof(*o), NULL, true);
    o->pixel = format;
    o->width = w;
    o->height = h;
    o->depth = 1;
    o->levels = 1;
    if (mip)
        for (H n = w > h ? w : h; n > 1; n /= 2)
            o->levels++;
    return HANDLE(o);
}
static VkBlendFactor blendFactor(H value) {
    switch (value) {
    case 1:
        return VK_BLEND_FACTOR_ONE;
    case 4:
        return VK_BLEND_FACTOR_SRC_ALPHA;
    case 5:
        return VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA;
    default:
        return VK_BLEND_FACTOR_ZERO;
    }
}
#define SETTER(name, T, member, value)                                                                       \
    H gfxSet##name(H h, H x) {                                                                               \
        if (h)                                                                                               \
            PTR(T, h)->member = (value);                                                                     \
        return 0;                                                                                            \
    }
SETTER(VertexFunction, Specification, vertex, PTR(Shader, x))
SETTER(FragmentFunction, Specification, fragment, PTR(Shader, x))
SETTER(DepthAttachmentPixelFormat, Specification, depth.pixel, x)
SETTER(Width, Options, width, x)
SETTER(Height, Options, height, x)
SETTER(Depth, Options, depth, x)
SETTER(MipmapLevelCount, Options, levels, x)
SETTER(Usage, Options, usage, x)
SETTER(StorageMode, Options, storage, x)
SETTER(TextureType, Options, type, x)
SETTER(DepthCompareFunction, Options, compare, x)
SETTER(DepthWriteEnabled, Options, write, x)
SETTER(MinFilter, Options, min, x)
SETTER(MagFilter, Options, mag, x)
SETTER(Texture, Attachment, texture, PTR(Texture, x))
SETTER(LoadAction, Attachment, load, x)
SETTER(StoreAction, Attachment, store, x)
SETTER(BlendingEnabled, Attachment, blend.blendEnable, x)
SETTER(SourceRGBBlendFactor, Attachment, blend.srcColorBlendFactor, blendFactor(x))
SETTER(DestinationRGBBlendFactor, Attachment, blend.dstColorBlendFactor, blendFactor(x))
SETTER(SourceAlphaBlendFactor, Attachment, blend.srcAlphaBlendFactor, blendFactor(x))
SETTER(DestinationAlphaBlendFactor, Attachment, blend.dstAlphaBlendFactor, blendFactor(x))
H gfxSetPixelFormat(H h, H x) {
    _Static_assert(offsetof(Attachment, pixel) == offsetof(Options, pixel), "pixel offset");
    uint32_t pixel = x;
    memcpy(PTR(char, h) + offsetof(Options, pixel), &pixel, sizeof pixel);
    return 0;
}
H gfxSetClearColor(H h, double r, double g, double b, double a) {
    PTR(Attachment, h)->clear.color = (VkClearColorValue){{r, g, b, a}};
    return 0;
}
H gfxSetClearDepth(H h, double d) {
    PTR(Attachment, h)->clear.depthStencil.depth = d;
    return 0;
}

static VkDeviceMemory allocate(VkMemoryRequirements req, VkMemoryPropertyFlags flags) {
    for (uint32_t i = 0; i < vk.memory.memoryTypeCount; i++) {
        if (!(req.memoryTypeBits & (1u << i)) || (vk.memory.memoryTypes[i].propertyFlags & flags) != flags)
            continue;
        VkMemoryAllocateInfo info = {VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO, NULL, req.size, i};
        VkDeviceMemory mem;
        if (vkAllocateMemory(DEV, &info, NULL, &mem) == VK_SUCCESS)
            return mem;
    }
    fprintf(stderr, "azora-vulkan: no suitable memory for %llu bytes\n", (unsigned long long)req.size);
    return VK_NULL_HANDLE;
}
static void dropBuffer(Resource *r) {
    Buffer *b = (Buffer *)r;
    free(b->bounds);
    if (b->data)
        vkUnmapMemory(DEV, b->memory);
    vkDestroyBuffer(DEV, b->buffer, NULL);
    vkFreeMemory(DEV, b->memory, NULL);
}
static Buffer *buffer(VkDeviceSize bytes) {
    Buffer *b = resource(sizeof(*b), dropBuffer, false);
    b->length = bytes;
    VkBufferCreateInfo info = {VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO};
    info.size = bytes;
    info.usage = VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT | VK_BUFFER_USAGE_STORAGE_BUFFER_BIT |
                 VK_BUFFER_USAGE_INDEX_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_SRC_BIT |
                 VK_BUFFER_USAGE_TRANSFER_DST_BIT;
    CHECK(vkCreateBuffer(DEV, &info, NULL, &b->buffer));
    VkMemoryRequirements req;
    vkGetBufferMemoryRequirements(DEV, b->buffer, &req);
    b->memory = allocate(req, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT);
    if (!b->memory)
        goto fail;
    CHECK(vkBindBufferMemory(DEV, b->buffer, b->memory, 0));
    CHECK(vkMapMemory(DEV, b->memory, 0, VK_WHOLE_SIZE, 0, &b->data));
    return b;
fail:
    release(b);
    return NULL;
}
H gfxCreateBuffer(H device, H length, H options) { return length > 0 ? HANDLE(buffer(length)) : 0; }
H gfxContents(H h) {
    if (!h)
        return 0;
    Buffer *b = PTR(Buffer, h);
    // gfxContents can expose a persistent writable pointer. Drain a previous
    // use on first mapping, then fence frames which bind a mapped buffer.
    if (!b->mapped && vk.flights[1 - vk.slot].fence &&
        vkWaitForFences(DEV, 1, &vk.flights[1 - vk.slot].fence, VK_TRUE, UINT64_MAX) != VK_SUCCESS)
        vk.failed = true;
    b->immutable = false;
    b->mapped = true;
    return HANDLE(b->data);
}
H gfxUploadBuffer(H device, H bytes, H length, H options) {
    H h = gfxCreateBuffer(device, length, options);
    if (h && bytes) {
        memcpy(PTR(Buffer, h)->data, PTR(void, bytes), length);
        PTR(Buffer, h)->immutable = true;
    }
    return h;
}
// Small uniform and storage snapshots share persistently mapped chunks.
static VkDescriptorBufferInfo reserveBytes(VkDeviceSize length, char **data) {
    VkDeviceSize alignment = vk.properties.limits.minUniformBufferOffsetAlignment;
    if (alignment < vk.properties.limits.minStorageBufferOffsetAlignment)
        alignment = vk.properties.limits.minStorageBufferOffsetAlignment;
    if (alignment < 16)
        alignment = 16;
    VkDeviceSize size = (length + alignment - 1) & ~(alignment - 1);
    Arena **p = &FLIGHT.arena;
    while (*p && (*p)->offset + size > (*p)->block->length)
        p = &(*p)->next;
    if (!*p) {
        Buffer *b = buffer(size > 4194304 ? size : 4194304);
        if (!b) {
            vk.failed = true;
            return (VkDescriptorBufferInfo){0};
        }
        *p = calloc(1, sizeof(Arena));
        (*p)->block = b;
    }
    Arena *a = *p;
    VkDescriptorBufferInfo result = {a->block->buffer, a->offset, length};
    char *dst = (char *)a->block->data + a->offset;
    *data = dst;
    a->offset += size;
    return result;
}
static VkDescriptorBufferInfo snapshot(const void *src, VkDeviceSize length) {
    char *dst = NULL;
    VkDescriptorBufferInfo result = reserveBytes(length, &dst);
    if (dst)
        memcpy(dst, src, length);
    return result;
}
static void barrier(VkCommandBuffer cmd) {
    VkMemoryBarrier m = {VK_STRUCTURE_TYPE_MEMORY_BARRIER, NULL, VK_ACCESS_MEMORY_WRITE_BIT,
                         VK_ACCESS_MEMORY_READ_BIT | VK_ACCESS_MEMORY_WRITE_BIT};
    vkCmdPipelineBarrier(cmd, VK_PIPELINE_STAGE_ALL_COMMANDS_BIT, VK_PIPELINE_STAGE_ALL_COMMANDS_BIT, 0, 1,
                         &m, 0, NULL, 0, NULL);
}
static VkCommandBuffer begin(void) {
    VkCommandBuffer cmd;
    VkCommandBufferAllocateInfo alloc = {VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO, NULL,
                                         FLIGHT.commands, VK_COMMAND_BUFFER_LEVEL_PRIMARY, 1};
    if (FLIGHT.used == FLIGHT.allocated) {
        VkCommandBuffer *more = realloc(FLIGHT.buffers, (FLIGHT.allocated + 1) * sizeof(*more));
        if (!more)
            goto fail;
        FLIGHT.buffers = more;
        CHECK(vkAllocateCommandBuffers(DEV, &alloc, &FLIGHT.buffers[FLIGHT.allocated]));
        FLIGHT.allocated++;
    }
    cmd = FLIGHT.buffers[FLIGHT.used++];
    VkCommandBufferBeginInfo info = {VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO, NULL,
                                     VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT};
    CHECK(vkBeginCommandBuffer(cmd, &info));
    barrier(cmd);
    return cmd;
fail:
    vk.failed = true;
    return VK_NULL_HANDLE;
}
static VkCommandBuffer uploads(void) {
    if (!FLIGHT.uploads)
        FLIGHT.uploads = begin();
    return FLIGHT.uploads;
}
static void transition(VkCommandBuffer cmd, VkImage image, VkImageAspectFlags aspect, VkImageLayout old,
                       VkImageLayout next) {
    VkImageMemoryBarrier b = {VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER};
    b.srcAccessMask = old == VK_IMAGE_LAYOUT_UNDEFINED ? 0 : VK_ACCESS_MEMORY_WRITE_BIT;
    b.dstAccessMask = VK_ACCESS_MEMORY_READ_BIT | VK_ACCESS_MEMORY_WRITE_BIT;
    b.oldLayout = old;
    b.newLayout = next;
    b.srcQueueFamilyIndex = b.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    b.image = image;
    b.subresourceRange = (VkImageSubresourceRange){aspect, 0, VK_REMAINING_MIP_LEVELS, 0, 1};
    vkCmdPipelineBarrier(cmd, VK_PIPELINE_STAGE_ALL_COMMANDS_BIT, VK_PIPELINE_STAGE_ALL_COMMANDS_BIT, 0, 0,
                         NULL, 0, NULL, 1, &b);
}
static void dropTexture(Resource *resource) {
    Texture *t = (Texture *)resource;
    if (t->level0 != t->view)
        vkDestroyImageView(DEV, t->level0, NULL);
    vkDestroyImageView(DEV, t->view, NULL);
    vkDestroyImage(DEV, t->image, NULL);
    vkFreeMemory(DEV, t->memory, NULL);
}
static VkFormat formatOf(uint32_t pixel) {
    switch (pixel) {
    case 10:
        return VK_FORMAT_R8_UNORM;
    case 25:
        return VK_FORMAT_R16_SFLOAT;
    case 30:
        return VK_FORMAT_R8G8_UNORM;
    case 70:
        return VK_FORMAT_R8G8B8A8_UNORM;
    case 80:
        return vk.format;
    case 115:
        return VK_FORMAT_R16G16B16A16_SFLOAT;
    case 125:
        return VK_FORMAT_R32G32B32A32_SFLOAT;
    case 252:
        return VK_FORMAT_D32_SFLOAT;
    default:
        return VK_FORMAT_UNDEFINED;
    }
}
H gfxCreateTexture(H device, H desc) {
    if (!desc)
        return 0;
    Options *o = PTR(Options, desc);
    Texture *t = resource(sizeof(*t), dropTexture, false);
    t->pixel = o->pixel;
    t->format = formatOf(o->pixel);
    t->aspect = o->pixel == 252 ? VK_IMAGE_ASPECT_DEPTH_BIT : VK_IMAGE_ASPECT_COLOR_BIT;
    t->levels = o->levels ? o->levels : 1;
    t->size = (VkExtent3D){o->width, o->height, o->depth ? o->depth : 1};
    if (!t->format || !o->width || !o->height)
        goto fail;
    VkImageCreateInfo ci = {VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO};
    ci.imageType = o->type == 7 ? VK_IMAGE_TYPE_3D : VK_IMAGE_TYPE_2D;
    ci.format = t->format;
    ci.extent = t->size;
    ci.mipLevels = t->levels;
    ci.arrayLayers = 1;
    ci.samples = VK_SAMPLE_COUNT_1_BIT;
    ci.usage = VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT;
    if (o->usage & 2)
        ci.usage |= VK_IMAGE_USAGE_STORAGE_BIT;
    if (o->usage & 4)
        ci.usage |= o->pixel == 252 ? VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT
                                    : VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;
    CHECK(vkCreateImage(DEV, &ci, NULL, &t->image));
    VkMemoryRequirements req;
    vkGetImageMemoryRequirements(DEV, t->image, &req);
    t->memory = allocate(req, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
    if (!t->memory)
        goto fail;
    CHECK(vkBindImageMemory(DEV, t->image, t->memory, 0));
    VkImageViewCreateInfo view = {VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO};
    view.image = t->image;
    view.viewType = o->type == 7 ? VK_IMAGE_VIEW_TYPE_3D : VK_IMAGE_VIEW_TYPE_2D;
    view.format = ci.format;
    view.subresourceRange = (VkImageSubresourceRange){t->aspect, 0, t->levels, 0, 1};
    CHECK(vkCreateImageView(DEV, &view, NULL, &t->view));
    t->level0 = t->view;
    if (t->levels > 1) {
        view.subresourceRange.levelCount = 1;
        CHECK(vkCreateImageView(DEV, &view, NULL, &t->level0));
    }
    // A texture may be sampled, filled by compute and used as a render
    // target by separately recorded command buffers. Keep a stable layout.
    transition(uploads(), t->image, t->aspect, VK_IMAGE_LAYOUT_UNDEFINED, GENERAL);
    return HANDLE(t);
fail:
    release(t);
    return 0;
}
H gfxWidth(H t) { return t ? PTR(Texture, t)->size.width : 0; }
H gfxHeight(H t) { return t ? PTR(Texture, t)->size.height : 0; }
H gfxPixelFormat(H t) { return t ? PTR(Texture, t)->pixel : 0; }
H gfxUploadRegion(H handle, H x, H y, H z, H w, H h, H depth, H mip, H src, H pitch) {
    Texture *t = PTR(Texture, handle);
    if (!t || !src || w <= 0 || h <= 0 || depth != 1 || mip < 0 || mip >= t->levels || x < 0 || y < 0 ||
        z != 0 || x + w > (t->size.width >> mip) || y + h > (t->size.height >> mip))
        return 0;
    int bpp = t->pixel == 10                     ? 1
              : t->pixel == 25 || t->pixel == 30 ? 2
              : t->pixel == 115                  ? 8
              : t->pixel == 125                  ? 16
                                                 : 4;
    if (pitch < w * bpp || pitch % bpp)
        return 0;
    VkDescriptorBufferInfo data = snapshot(PTR(void, src), pitch * (h - 1) + w * bpp);
    if (!data.buffer)
        return 0;
    VkBufferImageCopy copy = {data.offset, pitch / bpp, 0, {t->aspect, mip, 0, 1}, {x, y, z}, {w, h, depth}};
    barrier(uploads());
    vkCmdCopyBufferToImage(uploads(), data.buffer, t->image, GENERAL, 1, &copy);
    return 0;
}

// Per-stage layouts are reflected once at cook time (tools/vulkan-shaders.py).
typedef struct {
    uint8_t kind, slot, flags, pad;
} Binding;
struct Shader {
    Resource base;
    VkShaderModule module;
    VkDescriptorSetLayout layout;
    uint32_t stage, count;
    char entry[128];
    Binding bindings[64];
};
typedef struct {
    Resource base;
    char prefix[];
} Library;
typedef struct Variant {
    struct Variant *next;
    VkPipeline handle;
    uint64_t key;
} Variant;
typedef struct {
    Resource base;
    VkPipelineLayout layout;
    Shader *stages[2];
    Variant *variants;
    VkPipelineColorBlendAttachmentState blends[2];
} Program;
typedef struct {
    VkDescriptorBufferInfo buffers[32];
    Texture *textures[32];
    uint8_t samplers[32];
} Slots;
typedef struct {
    Resource base;
    Commands *commands;
    VkRenderPass pass;
    VkFramebuffer framebuffer;
    VkExtent2D extent;
    uint32_t colors, cull, winding, depthFormat;
    VkFormat colorFormats[2];
    Program *program;
    Options *depth;
    VkPipeline active;
    unsigned quadCount;
    char *quadData;
    H quadTexture, quadSampler;
    Program *quadProgram;
    Slots slots[2];
} Encoder;
#define CMD(e) ((e)->commands->cmd)

static void dropShader(Resource *r) {
    Shader *s = (Shader *)r;
    vkDestroyShaderModule(DEV, s->module, NULL);
    vkDestroyDescriptorSetLayout(DEV, s->layout, NULL);
}
H loadShaderLibrary(H device, const char *manifest) {
    size_t n = strlen(manifest);
    if (n <= 10 || strcmp(manifest + n - 10, ".spv.stamp"))
        return 0;
    FILE *f = fopen(manifest, "rb");
    if (!f) {
        fprintf(stderr, "azora-vulkan: missing %s\n", manifest);
        return 0;
    }
    fclose(f);
    Library *lib = resource(sizeof(*lib) + n + 1, NULL, false);
    memcpy(lib->prefix, manifest, n - 10);
    return HANDLE(lib);
}
H gfxFunction(H library, const char *name) {
    if (!library)
        return 0;
    char path[4096];
    if (snprintf(path, sizeof path, "%s.%s.vk", PTR(Library, library)->prefix, name) >= (int)sizeof path)
        return 0;
    FILE *file = fopen(path, "rb");
    if (!file) {
        fprintf(stderr, "azora-vulkan: missing %s\n", path);
        return 0;
    }
    Shader *s = resource(sizeof(*s), dropShader, false);
    uint32_t *code = NULL;
    char magic[4];
    fseek(file, 0, SEEK_END);
    long length = ftell(file);
    rewind(file);
    if (length < 160 || length > 67108864 || length % 4 || fread(magic, 1, 4, file) != 4 ||
        memcmp(magic, "AZV1", 4) || fread(&s->stage, 4, 1, file) != 1 || fread(&s->count, 4, 1, file) != 1 ||
        s->count > COUNT(s->bindings) || fread(s->entry, 1, 128, file) != 128 || s->entry[127] ||
        strcmp(s->entry, name) || fread(s->bindings, 4, s->count, file) != s->count)
        goto fail;
    length -= ftell(file);
    if (length < 20)
        goto fail;
    code = malloc(length);
    if (!code || fread(code, 1, length, file) != (size_t)length)
        goto fail;
    VkShaderModuleCreateInfo module = {VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO, NULL, 0, length, code};
    CHECK(vkCreateShaderModule(DEV, &module, NULL, &s->module));
    VkDescriptorSetLayoutBinding bindings[64];
    for (uint32_t i = 0; i < s->count; i++) {
        Binding b = s->bindings[i];
        if (b.slot >= 32 || (b.kind != 0 && b.kind != 2 && b.kind != 3 && b.kind != 6 && b.kind != 7))
            goto fail;
        bindings[i] = (VkDescriptorSetLayoutBinding){i, b.kind, 1, s->stage, NULL};
    }
    VkDescriptorSetLayoutCreateInfo info = {VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO, NULL, 0,
                                            s->count, bindings};
    CHECK(vkCreateDescriptorSetLayout(DEV, &info, NULL, &s->layout));
    free(code);
    fclose(file);
    return HANDLE(s);
fail:
    fprintf(stderr, "azora-vulkan: invalid shader %s\n", path);
    free(code);
    fclose(file);
    release(s);
    return 0;
}
static VkPipelineShaderStageCreateInfo stage(Shader *s) {
    return (VkPipelineShaderStageCreateInfo){
        VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, NULL, 0, s->stage, s->module, s->entry, NULL};
}
static void dropProgram(Resource *r) {
    Program *p = (Program *)r;
    while (p->variants) {
        Variant *v = p->variants;
        p->variants = v->next;
        vkDestroyPipeline(DEV, v->handle, NULL);
        free(v);
    }
    vkDestroyPipelineLayout(DEV, p->layout, NULL);
    release(p->stages[0]);
    release(p->stages[1]);
}
static Program *program(Shader *first, Shader *second) {
    if (!first)
        return NULL;
    Program *p = resource(sizeof(*p), dropProgram, false);
    p->stages[0] = first;
    first->base.references++;
    if (second) {
        p->stages[1] = second;
        second->base.references++;
    }
    VkDescriptorSetLayout layouts[] = {first->layout, second ? second->layout : VK_NULL_HANDLE};
    VkPipelineLayoutCreateInfo info = {VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO, NULL, 0, second ? 2 : 1,
                                       layouts};
    CHECK(vkCreatePipelineLayout(DEV, &info, NULL, &p->layout));
    return p;
fail:
    release(p);
    return NULL;
}
H gfxComputePipeline(H device, H function, H diagnostic) {
    Program *p = program(PTR(Shader, function), NULL);
    if (!p)
        return 0;
    p->variants = calloc(1, sizeof(Variant));
    VkComputePipelineCreateInfo ci = {VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO};
    ci.stage = stage(p->stages[0]);
    ci.layout = p->layout;
    CHECK(vkCreateComputePipelines(DEV, VK_NULL_HANDLE, 1, &ci, NULL, &p->variants->handle));
    return HANDLE(p);
fail:
    release(p);
    return 0;
}
H gfxRenderPipeline(H device, H descriptor, H diagnostic) {
    Specification *spec = PTR(Specification, descriptor);
    if (!spec->vertex || (!spec->fragment && spec->color[0].pixel))
        return 0;
    Program *p = program(spec->vertex, spec->fragment);
    if (!p)
        return 0;
    for (int i = 0; i < 2; i++) {
        p->blends[i] = spec->color[i].blend;
        p->blends[i].colorWriteMask = 15;
    }
    return HANDLE(p);
}
static VkPipeline pipeline(Encoder *e, H primitive) {
    Program *p = e->program;
    uint32_t compare = e->depth ? e->depth->compare : 7, write = e->depth ? e->depth->write : 0;
    // A cached pipeline must be compatible with every attachment format.
    // The formats supported by formatOf are all core values below 256.
    uint64_t key = ((uint64_t)e->colorFormats[0] << 32) | ((uint64_t)e->colorFormats[1] << 40) | primitive |
                   (compare << 3) | (write << 6) | (e->cull << 7) | (e->winding << 9) | (e->colors << 10) |
                   (e->depthFormat << 12);
    for (Variant *v = p->variants; v; v = v->next)
        if (v->key == key)
            return v->handle;
    VkPipelineShaderStageCreateInfo stages[2] = {stage(p->stages[0])};
    if (p->stages[1])
        stages[1] = stage(p->stages[1]);
    VkPipelineVertexInputStateCreateInfo input = {VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO};
    VkPipelineInputAssemblyStateCreateInfo assembly = {
        VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO};
    assembly.topology =
        primitive == 4 ? VK_PRIMITIVE_TOPOLOGY_TRIANGLE_STRIP : VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
    VkPipelineViewportStateCreateInfo viewport = {VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO};
    viewport.viewportCount = viewport.scissorCount = 1;
    VkPipelineRasterizationStateCreateInfo raster = {
        VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO};
    raster.lineWidth = 1;
    raster.cullMode = e->cull;
    raster.frontFace = e->winding ? VK_FRONT_FACE_COUNTER_CLOCKWISE : VK_FRONT_FACE_CLOCKWISE;
    VkPipelineMultisampleStateCreateInfo ms = {VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO};
    ms.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT;
    VkPipelineDepthStencilStateCreateInfo depth = {
        VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO};
    depth.depthTestEnable = e->depthFormat && (compare != 7 || write);
    depth.depthWriteEnable = write;
    depth.depthCompareOp = compare;
    VkPipelineColorBlendStateCreateInfo blend = {VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO};
    blend.attachmentCount = e->colors;
    blend.pAttachments = p->blends;
    VkDynamicState states[] = {VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR};
    VkPipelineDynamicStateCreateInfo dynamic = {VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO, NULL, 0,
                                                2, states};
    VkGraphicsPipelineCreateInfo info = {VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO};
    info.stageCount = p->stages[1] ? 2 : 1;
    info.pStages = stages;
    info.pVertexInputState = &input;
    info.pInputAssemblyState = &assembly;
    info.pViewportState = &viewport;
    info.pRasterizationState = &raster;
    info.pMultisampleState = &ms;
    info.pDepthStencilState = &depth;
    info.pColorBlendState = &blend;
    info.pDynamicState = &dynamic;
    info.layout = p->layout;
    info.renderPass = e->pass;
    VkPipeline handle;
    CHECK(vkCreateGraphicsPipelines(DEV, VK_NULL_HANDLE, 1, &info, NULL, &handle));
    Variant *v = calloc(1, sizeof(*v));
    *v = (Variant){p->variants, handle, key};
    p->variants = v;
    return handle;
fail:
    vk.failed = true;
    return VK_NULL_HANDLE;
}
static VkSampler sampler(uint32_t flags) {
    flags &= 15;
    if (vk.samplers[flags])
        return vk.samplers[flags];
    VkSamplerCreateInfo s = {VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO};
    s.minFilter = s.magFilter = flags & 1 ? VK_FILTER_NEAREST : VK_FILTER_LINEAR;
    s.addressModeU = s.addressModeV = s.addressModeW =
        flags & 2 ? VK_SAMPLER_ADDRESS_MODE_REPEAT : VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
    s.compareEnable = (flags & 8) != 0;
    s.compareOp = VK_COMPARE_OP_LESS_OR_EQUAL;
    if (flags & 4) {
        s.mipmapMode = VK_SAMPLER_MIPMAP_MODE_LINEAR;
        s.maxLod = VK_LOD_CLAMP_NONE;
    }
    CHECK(vkCreateSampler(DEV, &s, NULL, &vk.samplers[flags]));
    return vk.samplers[flags];
fail:
    vk.failed = true;
    return VK_NULL_HANDLE;
}
static VkDescriptorSet allocateSet(VkDescriptorSetLayout layout) {
    Pool **next = FLIGHT.current ? &FLIGHT.current : &FLIGHT.pools;
    for (;;) {
        if (!*next) {
            VkDescriptorPoolSize sizes[] = {{VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, 512},
                                            {VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 2048},
                                            {VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE, 1024},
                                            {VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 256},
                                            {VK_DESCRIPTOR_TYPE_SAMPLER, 1536}};
            VkDescriptorPoolCreateInfo info = {
                VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO, NULL, 0, 512, COUNT(sizes), sizes};
            *next = calloc(1, sizeof(Pool));
            CHECK(vkCreateDescriptorPool(DEV, &info, NULL, &(*next)->pool));
        }
        FLIGHT.current = *next;
        VkDescriptorSetAllocateInfo alloc = {VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO, NULL,
                                             FLIGHT.current->pool, 1, &layout};
        VkDescriptorSet set;
        VkResult res = vkAllocateDescriptorSets(DEV, &alloc, &set);
        if (res == VK_SUCCESS)
            return set;
        if (res != VK_ERROR_OUT_OF_POOL_MEMORY && res != VK_ERROR_FRAGMENTED_POOL)
            goto fail;
        next = &FLIGHT.current->next;
    }
fail:
    vk.failed = true;
    return VK_NULL_HANDLE;
}
// The pipeline and descriptors are recorded when a batch opens. Only
// scissor changes, another draw, or ending the pass can interrupt the run.
enum { QUAD_BYTES = 56 * sizeof(float), QUAD_BATCH = 64 };
static void flushQuads(Encoder *e) {
    if (e->quadCount) {
        vkCmdDraw(CMD(e), 6 * e->quadCount, 1, 0, 0);
        e->quadCount = 0;
    }
}
static bool bind(Encoder *e, VkPipelineBindPoint point, VkPipeline pipe) {
    flushQuads(e);
    if (!pipe || vk.failed)
        return false;
    if (e->active != pipe) {
        vkCmdBindPipeline(CMD(e), point, pipe);
        e->active = pipe;
    }
    for (int n = 0; n < 2; n++) {
        Shader *s = e->program->stages[n];
        if (!s || !s->count)
            continue;
        Slots *slots = &e->slots[n];
        VkDescriptorSet set = allocateSet(s->layout);
        if (!set)
            return false;
        VkWriteDescriptorSet writes[64];
        VkDescriptorImageInfo images[64] = {0};
        for (uint32_t i = 0; i < s->count; i++) {
            Binding b = s->bindings[i];
            uint32_t k = b.slot;
            VkWriteDescriptorSet w = {VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, NULL, set, i, 0, 1, b.kind};
            if (b.kind == VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER || b.kind == VK_DESCRIPTOR_TYPE_STORAGE_BUFFER) {
                w.pBufferInfo = &slots->buffers[k];
                if (!w.pBufferInfo->buffer) {
                    fprintf(stderr, "azora-vulkan: %s missing buffer %u\n", s->entry, k);
                    vk.failed = true;
                    return false;
                }
            } else {
                w.pImageInfo = &images[i];
                if (b.kind == VK_DESCRIPTOR_TYPE_SAMPLER)
                    images[i].sampler = sampler(b.flags ? b.flags : slots->samplers[k]);
                else {
                    Texture *t = slots->textures[k];
                    if (!t && b.kind == VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE)
                        t = vk.white;
                    if (!t) {
                        vk.failed = true;
                        return false;
                    }
                    images[i].imageView = b.kind == VK_DESCRIPTOR_TYPE_STORAGE_IMAGE ? t->level0 : t->view;
                    images[i].imageLayout = GENERAL;
                }
            }
            writes[i] = w;
        }
        vkUpdateDescriptorSets(DEV, s->count, writes, 0, NULL);
        vkCmdBindDescriptorSets(CMD(e), point, e->program->layout, n, 1, &set, 0, NULL);
    }
    return true;
}
SETTER(RenderPipelineState, Encoder, program, PTR(Program, x))
SETTER(ComputePipelineState, Encoder, program, PTR(Program, x))
SETTER(DepthStencilState, Encoder, depth, PTR(Options, x))
SETTER(CullMode, Encoder, cull, x)
SETTER(FrontFacingWinding, Encoder, winding, x)
H gfxSetFragmentSamplerState(H h, H samplerState, H index) {
    Options *o = PTR(Options, samplerState);
    if (h && (uint64_t)index < 32)
        PTR(Encoder, h)->slots[1].samplers[index] = o && !o->min && !o->mag;
    return 0;
}
static H bindBuffer(H h, int stage, H handle, H offset, H slot) {
    Buffer *b = PTR(Buffer, handle);
    if (!h || !b || (uint64_t)offset >= b->length || (uint64_t)slot >= 32) {
        vk.failed = true;
        return 0;
    }
    FLIGHT.mapped |= b->mapped;
    VkDescriptorBufferInfo info = {b->buffer, offset, b->length - offset};
    // CPU-generated skin matrices and vertex streams can start mid-alignment.
    // GPU-written counters use separately aligned slots in engine.particles.
    if (offset % vk.properties.limits.minStorageBufferOffsetAlignment ||
        offset % vk.properties.limits.minUniformBufferOffsetAlignment)
        info = snapshot((char *)b->data + offset, b->length - offset);
    PTR(Encoder, h)->slots[stage].buffers[slot] = info;
    return 0;
}
#define SLOTS(prefix, n)                                                                                     \
    H gfxSet##prefix##Buffer(H h, H buffer, H off, H slot) { return bindBuffer(h, n, buffer, off, slot); }   \
    H gfxSet##prefix##Bytes(H h, H src, H length, H slot) {                                                  \
        if (h && (uint64_t)slot < 32 && src && length > 0)                                                   \
            PTR(Encoder, h)->slots[n].buffers[slot] = snapshot(PTR(void, src), length);                      \
        return 0;                                                                                            \
    }
SLOTS(Vertex, 0)
SLOTS(Fragment, 1)
SLOTS(, 0)
#define TEXTURES(prefix, n)                                                                                  \
    H gfxSet##prefix##Texture(H h, H tex, H slot) {                                                          \
        if (h && (uint64_t)slot < 32)                                                                        \
            PTR(Encoder, h)->slots[n].textures[slot] = PTR(Texture, tex);                                    \
        return 0;                                                                                            \
    }
TEXTURES(Vertex, 0)
TEXTURES(Fragment, 1)
TEXTURES(Compute, 0)
void gfxSetScissorRect(H h, H x, H y, H w, H height) {
    Encoder *e = PTR(Encoder, h);
    if (!e)
        return;
    flushQuads(e);
    if (x > e->extent.width)
        x = e->extent.width;
    if (y > e->extent.height)
        y = e->extent.height;
    if (x + w > e->extent.width)
        w = e->extent.width - x;
    if (y + height > e->extent.height)
        height = e->extent.height - y;
    VkRect2D rect = {{x, y}, {w, height}};
    vkCmdSetScissor(CMD(e), 0, 1, &rect);
}
H gfxDrawQuad(H h, H data, H samplerState, H texture) {
    Encoder *e = PTR(Encoder, h);
    if (!e || !e->program || !data)
        return 0;
    if (!e->quadCount || e->quadCount == QUAD_BATCH || e->quadTexture != texture ||
        e->quadSampler != samplerState || e->quadProgram != e->program) {
        flushQuads(e);
        e->quadTexture = texture;
        e->quadSampler = samplerState;
        e->quadProgram = e->program;
        e->slots[0].buffers[0] = reserveBytes(QUAD_BATCH * QUAD_BYTES, &e->quadData);
        gfxSetFragmentSamplerState(h, samplerState, 0);
        gfxSetFragmentTexture(h, texture, 0);
        if (!bind(e, VK_PIPELINE_BIND_POINT_GRAPHICS, pipeline(e, 3)))
            return 0;
    }
    memcpy(e->quadData + e->quadCount++ * QUAD_BYTES, PTR(void, data), QUAD_BYTES);
    return 0;
}
H gfxDrawInstanced(H h, H primitive, H start, H count, H instances) {
    Encoder *e = PTR(Encoder, h);
    if (e && e->program && bind(e, VK_PIPELINE_BIND_POINT_GRAPHICS, pipeline(e, primitive)))
        vkCmdDraw(CMD(e), count, instances, start, 0);
    return 0;
}
H gfxDraw(H h, H primitive, H start, H count) { return gfxDrawInstanced(h, primitive, start, count, 1); }
// Azora's immutable position/normal triangle lists. Bound short consecutive
// runs once. Adjacent runs in view share a draw, preserving triangle order
// and vertex IDs. All tests are in mesh space, including the sun's view.
enum { RUN_VERTICES = 192 };
static bool meshBounds(Buffer *b, uint32_t count) {
    if (!b->immutable || count < RUN_VERTICES * 4 || (uint64_t)count * 24 != b->length)
        return false;
    if (b->bounds)
        return true;
    const float *v = b->data;
    b->bounds = malloc(((count + RUN_VERTICES - 1) / RUN_VERTICES) * sizeof(*b->bounds));
    if (!b->bounds)
        return false;
    for (uint32_t i = 0; i < count; i += RUN_VERTICES) {
        Bounds *box = &b->bounds[i / RUN_VERTICES];
        for (int k = 0; k < 3; k++)
            box->lo[k] = box->hi[k] = v[i * 6 + k];
        for (uint32_t j = i + 1; j < count && j < i + RUN_VERTICES; j++) {
            for (int k = 0; k < 3; k++) {
                float value = v[j * 6 + k];
                if (value < box->lo[k])
                    box->lo[k] = value;
                if (value > box->hi[k])
                    box->hi[k] = value;
            }
        }
    }
    return true;
}
static bool inView(const Bounds *box, const float planes[6][4]) {
    for (int p = 0; p < 6; p++) {
        const float *plane = planes[p];
        float farthest = plane[3];
        for (int k = 0; k < 3; k++)
            farthest += plane[k] * (plane[k] < 0 ? box->lo[k] : box->hi[k]);
        if (farthest < -0.001f)
            return false;
    }
    return true;
}
H gfxDrawMesh(H handle, H mesh, H vertices, H uniforms) {
    Buffer *b = PTR(Buffer, mesh);
    if (!b || !meshBounds(b, vertices))
        return gfxDraw(handle, 3, 0, vertices);
    Encoder *e = PTR(Encoder, handle);
    const float *view = PTR(float, uniforms), *model = view + 16;
    float planes[6][4];
    for (int col = 0; col < 4; col++) {
        float c[4] = {0};
        for (int i = 0; i < 4; i++)
            for (int row = 0; row < 4; row++)
                c[row] += view[i * 4 + row] * model[col * 4 + i];
        planes[0][col] = c[3] + c[0];
        planes[1][col] = c[3] - c[0];
        planes[2][col] = c[3] + c[1];
        planes[3][col] = c[3] - c[1];
        planes[4][col] = c[2];
        planes[5][col] = c[3] - c[2];
    }
    bool bound = false;
    uint32_t first = 0;
    for (uint32_t i = 0; i < vertices; i += RUN_VERTICES) {
        bool visible = inView(&b->bounds[i / RUN_VERTICES], planes);
        if (visible && i + RUN_VERTICES < vertices)
            continue;
        uint32_t end = visible ? vertices : i;
        if (first < end) {
            if (!bound && !bind(e, VK_PIPELINE_BIND_POINT_GRAPHICS, pipeline(e, 3)))
                return 0;
            bound = true;
            vkCmdDraw(CMD(e), end - first, 1, first, 0);
        }
        first = i + RUN_VERTICES;
    }
    return 0;
}
H gfxDrawIndexed(H h, H primitive, H count, H type, H indices, H offset) {
    Encoder *e = PTR(Encoder, h);
    if (e && indices && e->program && bind(e, VK_PIPELINE_BIND_POINT_GRAPHICS, pipeline(e, primitive))) {
        FLIGHT.mapped |= PTR(Buffer, indices)->mapped;
        vkCmdBindIndexBuffer(CMD(e), PTR(Buffer, indices)->buffer, offset,
                             type ? VK_INDEX_TYPE_UINT32 : VK_INDEX_TYPE_UINT16);
        vkCmdDrawIndexed(CMD(e), count, 1, 0, 0, 0);
    }
    return 0;
}
H gfxDispatch(H h, H groups, H threads) {
    Encoder *e = PTR(Encoder, h);
    H *size = PTR(H, groups);
    if (e && e->program && bind(e, VK_PIPELINE_BIND_POINT_COMPUTE, e->program->variants->handle)) {
        vkCmdDispatch(CMD(e), size[0], size[1], size[2]);
        barrier(CMD(e));
    }
    return 0;
}
H gfxFillBuffer(H h, H buffer, H offset, H bytes, H value) {
    Encoder *e = PTR(Encoder, h);
    FLIGHT.mapped |= PTR(Buffer, buffer)->mapped;
    PTR(Buffer, buffer)->immutable = false;
    vkCmdFillBuffer(CMD(e), PTR(Buffer, buffer)->buffer, offset, bytes, value);
    barrier(CMD(e));
    return 0;
}
H gfxCopyTexture(H h, H src, H dst) {
    Encoder *e = PTR(Encoder, h);
    Texture *a = PTR(Texture, src), *b = PTR(Texture, dst);
    if (!a || !b)
        return 0;
    VkImageCopy copy = {{a->aspect, 0, 0, 1}, {0}, {b->aspect, 0, 0, 1}, {0}, a->size};
    vkCmdCopyImage(CMD(e), a->image, GENERAL, b->image, GENERAL, 1, &copy);
    barrier(CMD(e));
    return 0;
}
H gfxMipmaps(H h, H handle) {
    Encoder *e = PTR(Encoder, h);
    Texture *t = PTR(Texture, handle);
    if (!t)
        return 0;
    VkOffset3D size = {t->size.width, t->size.height, t->size.depth};
    for (uint32_t level = 1; level < t->levels; level++) {
        VkOffset3D half = {size.x > 1 ? size.x / 2 : 1, size.y > 1 ? size.y / 2 : 1,
                           size.z > 1 ? size.z / 2 : 1};
        VkImageBlit blit = {{t->aspect, level - 1, 0, 1}, {{0}, size}, {t->aspect, level, 0, 1}, {{0}, half}};
        vkCmdBlitImage(CMD(e), t->image, GENERAL, t->image, GENERAL, 1, &blit, VK_FILTER_LINEAR);
        barrier(CMD(e));
        size = half;
    }
    return 0;
}

// Command buffers are submitted in API order. A frame's upload batch is
// flushed before its first consumer, including separate compute submissions.
static void dropCommands(Resource *r) {
    Commands *c = (Commands *)r;
    vkDestroyQueryPool(DEV, c->queries, NULL);
}
H gfxCommandBuffer(H queue) {
    Commands *c = resource(sizeof(*c), dropCommands, true);
    c->cmd = begin();
    if (!c->cmd)
        return 0;
    if (vk.timestampBits && getenv("AZORA_GPU_TIMING")) {
        VkQueryPoolCreateInfo info = {VK_STRUCTURE_TYPE_QUERY_POOL_CREATE_INFO, NULL, 0,
                                      VK_QUERY_TYPE_TIMESTAMP, 2};
        if (vkCreateQueryPool(DEV, &info, NULL, &c->queries) == VK_SUCCESS) {
            vkCmdResetQueryPool(c->cmd, c->queries, 0, 2);
            vkCmdWriteTimestamp(c->cmd, VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT, c->queries, 0);
        }
    }
    return HANDLE(c);
}
static void dropEncoder(Resource *r) {
    Encoder *e = (Encoder *)r;
    vkDestroyFramebuffer(DEV, e->framebuffer, NULL);
    vkDestroyRenderPass(DEV, e->pass, NULL);
}
H gfxComputeCommandEncoder(H h) {
    Encoder *e = resource(sizeof(*e), dropEncoder, true);
    e->commands = PTR(Commands, h);
    return HANDLE(e);
}
H gfxBlitCommandEncoder(H h) { return gfxComputeCommandEncoder(h); }
H gfxRenderEncoder(H h, H desc) {
    if (!h || !desc)
        return 0;
    Encoder *e = PTR(Encoder, gfxComputeCommandEncoder(h));
    Specification *spec = PTR(Specification, desc);
    VkAttachmentDescription attachments[3] = {0};
    VkImageView views[3];
    VkClearValue clears[3];
    VkAttachmentReference refs[3];
    VkSubpassDescription subpass = {0};
    subpass.pColorAttachments = refs;
    uint32_t count = 0;
    for (int i = 0; i < 3; i++) {
        Attachment *a = i == 2 ? &spec->depth : &spec->color[i];
        Texture *t = a->texture;
        if (!t)
            continue;
        e->extent = (VkExtent2D){t->size.width, t->size.height};
        views[count] = t->level0;
        clears[count] = a->clear;
        refs[count] = (VkAttachmentReference){count, GENERAL};
        if (i == 2) {
            subpass.pDepthStencilAttachment = &refs[count];
            e->depthFormat = t->pixel;
        } else {
            e->colorFormats[subpass.colorAttachmentCount++] = t->format;
        }
        VkAttachmentDescription *att = &attachments[count++];
        att->format = t->format;
        att->samples = VK_SAMPLE_COUNT_1_BIT;
        att->loadOp = a->load == 2   ? VK_ATTACHMENT_LOAD_OP_CLEAR
                      : a->load == 1 ? VK_ATTACHMENT_LOAD_OP_LOAD
                                     : VK_ATTACHMENT_LOAD_OP_DONT_CARE;
        att->storeOp = a->store ? VK_ATTACHMENT_STORE_OP_STORE : VK_ATTACHMENT_STORE_OP_DONT_CARE;
        att->stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
        att->stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
        att->initialLayout = att->finalLayout = GENERAL;
    }
    e->colors = subpass.colorAttachmentCount;
    if (!count)
        goto fail;
    VkRenderPassCreateInfo pass = {
        VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO, NULL, 0, count, attachments, 1, &subpass};
    CHECK(vkCreateRenderPass(DEV, &pass, NULL, &e->pass));
    VkFramebufferCreateInfo fb = {VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO,
                                  NULL,
                                  0,
                                  e->pass,
                                  count,
                                  views,
                                  e->extent.width,
                                  e->extent.height,
                                  1};
    CHECK(vkCreateFramebuffer(DEV, &fb, NULL, &e->framebuffer));
    VkRenderPassBeginInfo info = {VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO,
                                  NULL,
                                  e->pass,
                                  e->framebuffer,
                                  {{0}, e->extent},
                                  count,
                                  clears};
    vkCmdBeginRenderPass(CMD(e), &info, VK_SUBPASS_CONTENTS_INLINE);
    // Negative viewport height preserves the engine's Y-up clip coordinates
    // and top-left fragment coordinates. Depth already uses [0,1].
    VkViewport viewport = {0, e->extent.height, e->extent.width, -(float)e->extent.height, 0, 1};
    vkCmdSetViewport(CMD(e), 0, 1, &viewport);
    gfxSetScissorRect(HANDLE(e), 0, 0, e->extent.width, e->extent.height);
    return HANDLE(e);
fail:
    vk.failed = true;
    return 0;
}
H gfxEndEncoding(H h) {
    if (!h)
        return 0;
    Encoder *e = PTR(Encoder, h);
    flushQuads(e);
    if (e->pass)
        vkCmdEndRenderPass(CMD(e));
    barrier(CMD(e));
    return 0;
}
static bool submit(Commands *c, bool present) {
    VkCommandBuffer buffers[2];
    int n = 0;
    if (FLIGHT.uploads) {
        CHECK(vkEndCommandBuffer(FLIGHT.uploads));
        buffers[n++] = FLIGHT.uploads;
        FLIGHT.uploads = VK_NULL_HANDLE;
    }
    if (c->queries)
        vkCmdWriteTimestamp(c->cmd, VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT, c->queries, 1);
    CHECK(vkEndCommandBuffer(c->cmd));
    buffers[n++] = c->cmd;
    VkPipelineStageFlags wait = VK_PIPELINE_STAGE_TRANSFER_BIT;
    VkSubmitInfo info = {VK_STRUCTURE_TYPE_SUBMIT_INFO};
    info.commandBufferCount = n;
    info.pCommandBuffers = buffers;
    if (present && !vk.headless) {
        info.waitSemaphoreCount = info.signalSemaphoreCount = 1;
        info.pWaitSemaphores = &FLIGHT.acquired;
        info.pWaitDstStageMask = &wait;
        info.pSignalSemaphores = &vk.images[vk.index].done;
    }
    if (present)
        CHECK(vkResetFences(DEV, 1, &FLIGHT.fence));
    CHECK(vkQueueSubmit(vk.queue, 1, &info, present ? FLIGHT.fence : VK_NULL_HANDLE));
    vk.pending = !present;
    return true;
fail:
    vk.failed = true;
    return false;
}
H gfxCommit(H h) { return h && submit(PTR(Commands, h), false); }
H gfxWaitUntilCompleted(H h) {
    Commands *c = PTR(Commands, h);
    if (vkQueueWaitIdle(vk.queue) != VK_SUCCESS) {
        vk.failed = true;
        return 0;
    }
    if (c && c->queries) {
        uint64_t ticks[2];
        if (vkGetQueryPoolResults(DEV, c->queries, 0, 2, sizeof ticks, ticks, 8, VK_QUERY_RESULT_64_BIT) ==
            VK_SUCCESS) {
            uint64_t mask = UINT64_MAX >> (64 - vk.timestampBits);
            c->end = ((ticks[1] - ticks[0]) & mask) * vk.properties.limits.timestampPeriod * 1e-9;
        }
    }
    return 0;
}
double gfxStartTime(H h) { return PTR(Commands, h)->start; }
double gfxEndTime(H h) { return PTR(Commands, h)->end; }

static void discardSwapchain(void) {
    if (!DEV)
        return;
    vkDeviceWaitIdle(DEV);
    for (uint32_t i = 0; i < vk.count; i++)
        vkDestroySemaphore(DEV, vk.images[i].done, NULL);
    free(vk.images);
    vk.images = NULL;
    vk.count = 0;
    if (vk.swapchain)
        vkDestroySwapchainKHR(DEV, vk.swapchain, NULL);
    vk.swapchain = VK_NULL_HANDLE;
    for (unsigned i = 0; i < COUNT(vk.flights); ++i) {
        vkDestroySemaphore(DEV, vk.flights[i].acquired, NULL);
        vk.flights[i].acquired = VK_NULL_HANDLE;
    }
    release(vk.screen);
    vk.screen = NULL;
}
void detachSurface(void) {
    discardSwapchain();
    if (vk.surface)
        vkDestroySurfaceKHR(vk.instance, vk.surface, NULL);
    vk.surface = VK_NULL_HANDLE;
}
static void shutdownDevice(void) {
    detachSurface();
    if (DEV) {
        for (vk.slot = 0; vk.slot < COUNT(vk.flights); ++vk.slot) {
            vkDestroyFence(DEV, FLIGHT.fence, NULL);
            vkDestroyCommandPool(DEV, FLIGHT.commands, NULL);
            free(FLIGHT.buffers);
            while (FLIGHT.pools) {
                Pool *p = FLIGHT.pools;
                FLIGHT.pools = p->next;
                vkDestroyDescriptorPool(DEV, p->pool, NULL);
                free(p);
            }
            while (FLIGHT.arena) {
                Arena *a = FLIGHT.arena;
                FLIGHT.arena = a->next;
                free(a);
            }
            collect();
        }
        vk.slot = 0;
        // Drain programs first: they retain their shader modules.
        for (Resource *r = vk.live, *next; r; r = next) {
            next = r->next;
            if (r->drop == dropProgram)
                release(r);
        }
        collect();
        while (vk.live) {
            vk.live->references = 1;
            release(vk.live);
        }
        collect();
        for (size_t i = 0; i < COUNT(vk.samplers); i++)
            vkDestroySampler(DEV, vk.samplers[i], NULL);
        vkDestroyDevice(DEV, NULL);
    }
    if (vk.instance)
        vkDestroyInstance(vk.instance, NULL);
    memset(&vk, 0, sizeof vk);
}
void vkWindowClose(void) {
    shutdownDevice();
    closeFonts();
    closeAudio();
    hostClose();
}
// Do not import vkEnumerateInstanceVersion at link time. A 1.0 loader lacks it.
static uint32_t loaderVersion(void) {
    PFN_vkEnumerateInstanceVersion query =
        (PFN_vkEnumerateInstanceVersion)vkGetInstanceProcAddr(NULL, "vkEnumerateInstanceVersion");
    uint32_t version = VK_API_VERSION_1_0;
    if (query && query(&version) != VK_SUCCESS)
        return VK_API_VERSION_1_0;
    uint32_t cap = VK_MAKE_VERSION(1, 4, 0);
    const char *limit = getenv("AZORA_VULKAN_MAX_VERSION");
    for (int i = 0; limit && i <= 4; i++) {
        char label[] = "1.0";
        label[2] += i;
        if (!strcmp(limit, label))
            cap = VK_MAKE_VERSION(1, i, 0);
    }
    return version < cap ? version : cap;
}

static bool selectDevice(VkPhysicalDevice physical, uint32_t requested) {
    VkPhysicalDeviceFeatures available;
    vkGetPhysicalDeviceProperties(physical, &vk.properties);
    vkGetPhysicalDeviceFeatures(physical, &available);
    if (vk.properties.apiVersion < requested || !available.independentBlend)
        return false;
    uint32_t count;
    vkGetPhysicalDeviceQueueFamilyProperties(physical, &count, NULL);
    VkQueueFamilyProperties *queues = calloc(count, sizeof(*queues));
    vkGetPhysicalDeviceQueueFamilyProperties(physical, &count, queues);
    for (vk.family = 0; vk.family < count; vk.family++) {
        VkBool32 supported = VK_TRUE;
        if (vk.surface)
            vkGetPhysicalDeviceSurfaceSupportKHR(physical, vk.family, vk.surface, &supported);
        VkQueueFlags required = VK_QUEUE_GRAPHICS_BIT | VK_QUEUE_COMPUTE_BIT;
        if (supported && (queues[vk.family].queueFlags & required) == required) {
            vk.timestampBits = queues[vk.family].timestampValidBits;
            break;
        }
    }
    free(queues);
    if (vk.family == count)
        return false;
    float priority = 1;
    VkDeviceQueueCreateInfo q = {
        VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO, NULL, 0, vk.family, 1, &priority};
    const char *extensions[3];
    unsigned n = 0;
    // 1.1 promoted maintenance1, used by the Y-flipped viewport and
    // descriptor-pool exhaustion handling. On 1.0 the extension is required.
    if (requested < VK_API_VERSION_1_1)
        extensions[n++] = VK_KHR_MAINTENANCE1_EXTENSION_NAME;
    if (!vk.headless)
        extensions[n++] = VK_KHR_SWAPCHAIN_EXTENSION_NAME;
#ifdef __APPLE__
    extensions[n++] = "VK_KHR_portability_subset";
#endif
    VkPhysicalDeviceFeatures features = {0};
    features.independentBlend = VK_TRUE;
    features.shaderStorageImageExtendedFormats = available.shaderStorageImageExtendedFormats;
    VkDeviceCreateInfo device = {
        VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO, NULL, 0, 1, &q, 0, NULL, n, extensions, &features};
    if (vkCreateDevice(physical, &device, NULL, &vk.device) != VK_SUCCESS)
        return false;
    vk.physical = physical;
    vk.deviceVersion = requested;
    vkGetPhysicalDeviceMemoryProperties(physical, &vk.memory);
    vkGetDeviceQueue(DEV, vk.family, 0, &vk.queue);
    return true;
}
static bool chooseFormat(void) {
    if (vk.headless) {
        vk.format = VK_FORMAT_B8G8R8A8_UNORM;
        return true;
    }
    uint32_t n = 0;
    CHECK(vkGetPhysicalDeviceSurfaceFormatsKHR(vk.physical, vk.surface, &n, NULL));
    VkSurfaceFormatKHR *formats = calloc(n, sizeof(*formats));
    if (vkGetPhysicalDeviceSurfaceFormatsKHR(vk.physical, vk.surface, &n, formats) != VK_SUCCESS) {
        free(formats);
        return false;
    }
    for (uint32_t i = 0; i < n; i++) {
        VkFormat f = formats[i].format;
        if (formats[i].colorSpace == VK_COLOR_SPACE_SRGB_NONLINEAR_KHR &&
            (f == VK_FORMAT_B8G8R8A8_UNORM || f == VK_FORMAT_R8G8B8A8_UNORM)) {
            vk.format = f;
            break;
        }
    }
    free(formats);
    return vk.format != VK_FORMAT_UNDEFINED;
fail:
    return false;
}
H gfxDevice(void) {
    if (DEV)
        return HANDLE(&vk);
    const char *ext[32];
    int n = hostExtensions(ext);
    if (n < 0)
        goto fail;
    vk.headless = n == 0;
    VkApplicationInfo app = {
        VK_STRUCTURE_TYPE_APPLICATION_INFO, NULL, "Azora", 1, "Azora Engine", 1, loaderVersion()};
    VkInstanceCreateInfo ci = {VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO};
#ifdef __APPLE__
    ext[n++] = VK_KHR_PORTABILITY_ENUMERATION_EXTENSION_NAME;
    ext[n++] = VK_KHR_GET_PHYSICAL_DEVICE_PROPERTIES_2_EXTENSION_NAME;
    ci.flags = VK_INSTANCE_CREATE_ENUMERATE_PORTABILITY_BIT_KHR;
#endif
    ci.pApplicationInfo = &app;
    ci.enabledExtensionCount = n;
    ci.ppEnabledExtensionNames = ext;
    for (int minor = (int)VK_VERSION_MINOR(app.apiVersion); minor >= 0; --minor) {
        app.apiVersion = VK_MAKE_VERSION(1, minor, 0);
        VkResult created = vkCreateInstance(&ci, NULL, &vk.instance);
        if (created == VK_SUCCESS) {
            vk.instanceVersion = app.apiVersion;
            break;
        }
        vk.instance = VK_NULL_HANDLE;
        if (created != VK_ERROR_INCOMPATIBLE_DRIVER) {
            fprintf(stderr, "azora-vulkan: vkCreateInstance failed (%d)\n", created);
            goto fail;
        }
    }
    if (!vk.instance)
        goto fail;
    if (!vk.headless && !(vk.surface = hostSurface(vk.instance)))
        goto fail;
    uint32_t count = 0;
    CHECK(vkEnumeratePhysicalDevices(vk.instance, &count, NULL));
    VkPhysicalDevice *devices = calloc(count, sizeof(*devices));
    if (devices && vkEnumeratePhysicalDevices(vk.instance, &count, devices) == VK_SUCCESS) {
        // Prefer the highest usable common version across all adapters.
        for (int minor = (int)VK_VERSION_MINOR(vk.instanceVersion); minor >= 0 && !DEV; --minor)
            for (uint32_t i = 0; i < count; i++)
                if (selectDevice(devices[i], VK_MAKE_VERSION(1, minor, 0)))
                    break;
    }
    free(devices);
    if (!DEV || !chooseFormat())
        goto fail;
    VkCommandPoolCreateInfo pool = {VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO, NULL,
                                    VK_COMMAND_POOL_CREATE_TRANSIENT_BIT, vk.family};
    VkFenceCreateInfo fence = {VK_STRUCTURE_TYPE_FENCE_CREATE_INFO, NULL, VK_FENCE_CREATE_SIGNALED_BIT};
    for (unsigned i = 0; i < COUNT(vk.flights); ++i) {
        CHECK(vkCreateCommandPool(DEV, &pool, NULL, &vk.flights[i].commands));
        CHECK(vkCreateFence(DEV, &fence, NULL, &vk.flights[i].fence));
    }
    H white = gfxCreateTexture(0, gfxTexture2D(70, 1, 1, 0));
    if (!white)
        goto fail;
    vk.white = PTR(Texture, white);
    uint32_t pixel = UINT32_MAX;
    gfxUploadRegion(white, 0, 0, 0, 1, 1, 1, 0, HANDLE(&pixel), 4);
    char message[384];
    snprintf(message, sizeof message, "Vulkan 1.%u on %s (instance 1.%u, GPU 1.%u.%u)%s",
             VK_VERSION_MINOR(vk.deviceVersion), vk.properties.deviceName,
             VK_VERSION_MINOR(vk.instanceVersion), VK_VERSION_MINOR(vk.properties.apiVersion),
             VK_VERSION_PATCH(vk.properties.apiVersion), vk.headless ? " (offscreen)" : "");
    fprintf(stderr, "azora-vulkan: device %s\n", message);
#ifdef __ANDROID__
    __android_log_print(ANDROID_LOG_INFO, "AzoraVulkan", "%s", message);
#endif
    return HANDLE(&vk);
fail:
    fprintf(stderr, "azora-vulkan: need graphics, compute and independent blending (1.0 also requires "
                    "VK_KHR_maintenance1)\n");
    shutdownDevice();
    return 0;
}
static bool resize(uint32_t width, uint32_t height) {
    discardSwapchain();
    vk.window = vk.extent = (VkExtent2D){width, height};
    if (!vk.headless) {
        if (!vk.surface && !(vk.surface = hostSurface(vk.instance)))
            goto fail;
        VkSurfaceCapabilitiesKHR caps;
        CHECK(vkGetPhysicalDeviceSurfaceCapabilitiesKHR(vk.physical, vk.surface, &caps));
        if (caps.currentExtent.width != UINT32_MAX)
            vk.extent = caps.currentExtent;
#ifdef __ANDROID__
        // Android WSI scales swapchain images to the surface during presentation.
        // Leave the native window alone, including its input coordinate space.
        const uint32_t limit = AZORA_ANDROID_SHORT_EDGE;
        uint32_t shortEdge = vk.extent.width < vk.extent.height ? vk.extent.width : vk.extent.height;
        if (limit && shortEdge > limit) {
            uint32_t w = (vk.extent.width * limit + shortEdge / 2) / shortEdge;
            uint32_t h = (vk.extent.height * limit + shortEdge / 2) / shortEdge;
            if (w >= caps.minImageExtent.width && h >= caps.minImageExtent.height)
                vk.extent = (VkExtent2D){w, h};
        }
        hostInputScale((double)vk.extent.width / width, (double)vk.extent.height / height);
#endif
        if (!(caps.supportedUsageFlags & VK_IMAGE_USAGE_TRANSFER_DST_BIT) || !vk.extent.width ||
            !vk.extent.height)
            goto fail;
        VkSwapchainCreateInfoKHR ci = {VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR};
        ci.surface = vk.surface;
        ci.minImageCount = caps.minImageCount + 1;
        if (caps.maxImageCount && ci.minImageCount > caps.maxImageCount)
            ci.minImageCount = caps.maxImageCount;
        ci.imageFormat = vk.format;
        ci.imageColorSpace = VK_COLOR_SPACE_SRGB_NONLINEAR_KHR;
        ci.imageExtent = vk.extent;
        ci.imageArrayLayers = 1;
        ci.imageUsage = VK_IMAGE_USAGE_TRANSFER_DST_BIT;
        ci.preTransform = (caps.supportedTransforms & VK_SURFACE_TRANSFORM_IDENTITY_BIT_KHR)
                              ? VK_SURFACE_TRANSFORM_IDENTITY_BIT_KHR
                              : caps.currentTransform;
        ci.compositeAlpha = caps.supportedCompositeAlpha & (~caps.supportedCompositeAlpha + 1);
        ci.presentMode = VK_PRESENT_MODE_FIFO_KHR;
        ci.clipped = VK_TRUE;
        CHECK(vkCreateSwapchainKHR(DEV, &ci, NULL, &vk.swapchain));
        uint32_t count;
        CHECK(vkGetSwapchainImagesKHR(DEV, vk.swapchain, &count, NULL));
        VkImage *images = calloc(count, sizeof(*images));
        if (vkGetSwapchainImagesKHR(DEV, vk.swapchain, &count, images) != VK_SUCCESS) {
            free(images);
            goto fail;
        }
        vk.images = calloc(count, sizeof(PresentImage));
        vk.count = count;
        for (uint32_t i = 0; i < count; i++)
            vk.images[i].image = images[i];
        free(images);
        VkSemaphoreCreateInfo sem = {VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO};
        for (unsigned i = 0; i < COUNT(vk.flights); ++i)
            CHECK(vkCreateSemaphore(DEV, &sem, NULL, &vk.flights[i].acquired));
        for (uint32_t i = 0; i < count; i++)
            CHECK(vkCreateSemaphore(DEV, &sem, NULL, &vk.images[i].done));
    }
    H desc = gfxTexture2D(80, vk.extent.width, vk.extent.height, 0);
    gfxSetUsage(desc, 5);
    vk.screen = PTR(Texture, gfxCreateTexture(0, desc));
    vk.dirty = false;
    return vk.screen != NULL;
fail:
    fprintf(stderr, "azora-vulkan: cannot create swapchain\n");
    return false;
}
static bool recreateOn(VkResult result) {
#ifdef __ANDROID__
    // With compositor scaling or a rotated display Android may continuously
    // report SUBOPTIMAL for a usable swapchain. Window-size changes, surface
    // loss and OUT_OF_DATE still recreate it.
    return result == VK_ERROR_OUT_OF_DATE_KHR;
#else
    return result == VK_ERROR_OUT_OF_DATE_KHR || result == VK_SUBOPTIMAL_KHR;
#endif
}
H vkAcquire(void) {
    if (vk.failed)
        return 0;
    // Startup work and submissions outside a frame have no presentation fence.
    if (FLIGHT.uploads && !gfxCommit(gfxCommandBuffer(0)))
        goto fail;
    if (vk.pending) {
        CHECK(vkQueueWaitIdle(vk.queue));
        vk.pending = false;
    } else if (FLIGHT.mapped) {
        CHECK(vkWaitForFences(DEV, 1, &FLIGHT.fence, VK_TRUE, UINT64_MAX));
    }
    vk.slot = 1 - vk.slot;
    CHECK(vkWaitForFences(DEV, 1, &FLIGHT.fence, VK_TRUE, UINT64_MAX));
    FLIGHT.mapped = false;
    CHECK(vkResetCommandPool(DEV, FLIGHT.commands, 0));
    for (Pool *p = FLIGHT.pools; p; p = p->next)
        CHECK(vkResetDescriptorPool(DEV, p->pool, 0));
    FLIGHT.used = 0;
    FLIGHT.current = FLIGHT.pools;
    for (Arena *a = FLIGHT.arena; a; a = a->next)
        a->offset = 0;
    collect();
    uint32_t width = vkWindowSize(0), height = vkWindowSize(1);
    for (int tries = 0; tries < 3; tries++) {
        if (!vk.screen || vk.dirty || width != vk.window.width || height != vk.window.height)
            if (!resize(width, height))
                goto fail;
        if (vk.headless)
            return HANDLE(vk.screen);
        VkResult res =
            vkAcquireNextImageKHR(DEV, vk.swapchain, UINT64_MAX, FLIGHT.acquired, VK_NULL_HANDLE, &vk.index);
        vk.dirty = recreateOn(res);
        if (res == VK_SUCCESS || res == VK_SUBOPTIMAL_KHR)
            return HANDLE(vk.screen);
        if (res == VK_ERROR_SURFACE_LOST_KHR)
            detachSurface();
        else if (res != VK_ERROR_OUT_OF_DATE_KHR)
            break;
    }
fail:
    fprintf(stderr, "azora-vulkan: frame acquisition failed\n");
    return 0;
}
int vkPresentFrame(H h, const char *path) {
    Commands *c = PTR(Commands, h);
    if (!c || vk.failed)
        return 0;
    Texture *screen = vk.screen;
    Buffer *capture = NULL;
    if (path && *path) {
        capture = buffer((VkDeviceSize)vk.extent.width * vk.extent.height * 4);
        if (!capture)
            return 0;
        VkBufferImageCopy copy = {0, 0, 0, {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1}, {0}, screen->size};
        vkCmdCopyImageToBuffer(c->cmd, screen->image, GENERAL, capture->buffer, 1, &copy);
    }
    if (!vk.headless) {
        VkImage out = vk.images[vk.index].image;
        transition(c->cmd, out, screen->aspect, VK_IMAGE_LAYOUT_UNDEFINED,
                   VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
        VkImageCopy copy = {{screen->aspect, 0, 0, 1}, {0}, {screen->aspect, 0, 0, 1}, {0}, screen->size};
        vkCmdCopyImage(c->cmd, screen->image, GENERAL, out, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &copy);
        transition(c->cmd, out, screen->aspect, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
                   VK_IMAGE_LAYOUT_PRESENT_SRC_KHR);
    }
    if (!submit(c, true))
        return 0;
    if (!vk.headless) {
        VkPresentInfoKHR info = {VK_STRUCTURE_TYPE_PRESENT_INFO_KHR,
                                 NULL,
                                 1,
                                 &vk.images[vk.index].done,
                                 1,
                                 &vk.swapchain,
                                 &vk.index,
                                 NULL};
        VkResult result = vkQueuePresentKHR(vk.queue, &info);
#ifdef __ANDROID__
        if (!vk.presented && (result == VK_SUCCESS || result == VK_SUBOPTIMAL_KHR)) {
            vk.presented = true;
            __android_log_print(ANDROID_LOG_INFO, "AzoraVulkan", "First frame presented");
        }
#endif
        if (result == VK_ERROR_SURFACE_LOST_KHR)
            detachSurface();
        else if (recreateOn(result))
            vk.dirty = true;
        else if (result != VK_SUCCESS && result != VK_SUBOPTIMAL_KHR) {
            fprintf(stderr, "azora-vulkan: present failed (%d)\n", result);
            return 0;
        }
    }
    if (capture) {
        gfxWaitUntilCompleted(h);
        if (!writeFrame(path, capture->data, vk.extent.width, vk.extent.height,
                        vk.format == VK_FORMAT_B8G8R8A8_UNORM))
            fprintf(stderr, "azora-vulkan: capture failed: %s\n", path);
        release(capture);
    }
    return 1;
}

H gfxCopyBuffer(H h, H src, H from, H dst, H to, H length) {
    Encoder *e = PTR(Encoder, h);
    VkBufferCopy copy = {from, to, length};
    FLIGHT.mapped |= PTR(Buffer, dst)->mapped || PTR(Buffer, src)->mapped;
    PTR(Buffer, dst)->immutable = false;
    vkCmdCopyBuffer(CMD(e), PTR(Buffer, src)->buffer, PTR(Buffer, dst)->buffer, 1, &copy);
    barrier(CMD(e));
    return 0;
}
