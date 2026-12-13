/*
  SDL2 backend - Vulkan support
  The Vulkan loader, instance extension list and surface creation are all
  delegated to the SDL2 library, so SDL2's (possibly patched) WSI path is
  used. SDL3 only sees the resulting VkSurfaceKHR.
*/
#include "SDL_internal.h"

#if defined(SDL_VIDEO_DRIVER_SDL2)

#include "SDL_sdl2video.h"
#include "SDL_sdl2vulkan.h"

#ifdef SDL_VIDEO_VULKAN

#include "../SDL_vulkan_internal.h"

#define SDL2_WINDOW_HIDDEN_FLAG 0x00000008

/* Extension names, queried once from SDL2 and cached for the process. */
static char **s_extensions = NULL;
static Uint32 s_extension_count = 0;

static bool SDL2VK_LoadLibrary(SDL_VideoDevice *_this, const char *path)
{
    void *gipa;

    if (!path) {
        path = SDL_GetHint(SDL_HINT_VULKAN_LIBRARY); // NULL lets SDL2 use its default / SDL_VULKAN_LIBRARY
    }
    if (SDL2_Vulkan_LoadLibrary(path) != 0) {
        return SDL_SetError("SDL2_Vulkan_LoadLibrary failed: %s",
                            SDL2_GetError ? SDL2_GetError() : "unknown");
    }
    gipa = SDL2_Vulkan_GetVkGetInstanceProcAddr ? SDL2_Vulkan_GetVkGetInstanceProcAddr() : NULL;
    if (!gipa) {
        SDL2_Vulkan_UnloadLibrary();
        return SDL_SetError("SDL2 did not provide vkGetInstanceProcAddr");
    }
    _this->vulkan_config.vkGetInstanceProcAddr = gipa;
    _this->vulkan_config.vkEnumerateInstanceExtensionProperties =
        (void *)((PFN_vkGetInstanceProcAddr)gipa)(VK_NULL_HANDLE, "vkEnumerateInstanceExtensionProperties");
    SDL_strlcpy(_this->vulkan_config.loader_path, path ? path : "",
                SDL_arraysize(_this->vulkan_config.loader_path));
    return true;
}

static void SDL2VK_UnloadLibrary(SDL_VideoDevice *_this)
{
    SDL2_Vulkan_UnloadLibrary();
    _this->vulkan_config.vkGetInstanceProcAddr = NULL;
    _this->vulkan_config.vkEnumerateInstanceExtensionProperties = NULL;
    _this->vulkan_config.loader_path[0] = '\0';
}

/* SDL2 can only report instance extensions for a window created with
 * SDL_WINDOW_VULKAN, while SDL3 asks without a window. Probe with a
 * throwaway hidden window. */
static bool SDL2VK_QueryExtensions(void)
{
    void *win;
    unsigned int n = 0;
    const char **names = NULL;
    bool ok = false;

    win = SDL2_CreateWindow("", 0, 0, 1, 1, SDL2_WINDOW_HIDDEN_FLAG | SDL2_WINDOW_VULKAN);
    if (!win) {
        return SDL_SetError("SDL2 could not create a Vulkan probe window: %s",
                            SDL2_GetError ? SDL2_GetError() : "unknown");
    }
    if (SDL2_Vulkan_GetInstanceExtensions(win, &n, NULL) && n > 0) {
        names = (const char **)SDL_calloc(n, sizeof(*names));
        if (names && SDL2_Vulkan_GetInstanceExtensions(win, &n, names)) {
            s_extensions = (char **)SDL_calloc(n, sizeof(*s_extensions));
            if (s_extensions) {
                Uint32 i;
                for (i = 0; i < n; i++) {
                    s_extensions[i] = SDL_strdup(names[i]);
                }
                s_extension_count = n;
                ok = true;
            }
        }
        SDL_free(names);
    }
    if (!ok) {
        SDL_SetError("SDL2_Vulkan_GetInstanceExtensions failed: %s",
                     SDL2_GetError ? SDL2_GetError() : "unknown");
    }
    SDL2_DestroyWindow(win);
    return ok;
}

static char const *const *SDL2VK_GetInstanceExtensions(SDL_VideoDevice *_this, Uint32 *count)
{
    if (!s_extensions && !SDL2VK_QueryExtensions()) {
        if (count) {
            *count = 0;
        }
        return NULL;
    }
    if (count) {
        *count = s_extension_count;
    }
    return (char const *const *)s_extensions;
}

static bool SDL2VK_CreateSurface(SDL_VideoDevice *_this, SDL_Window *window, VkInstance instance,
                                 const struct VkAllocationCallbacks *allocator, VkSurfaceKHR *surface)
{
    SDL_WindowData *data = window->internal;

    if (!data || !data->sdl2_window) {
        return SDL_SetError("No SDL2 window for Vulkan surface creation");
    }
    /* SDL2 can't create a Vulkan surface on a window made without the flag,
     * and SDL3 can't convert the window in this driver. */
    if (SDL2_GetWindowFlags && !(SDL2_GetWindowFlags(data->sdl2_window) & SDL2_WINDOW_VULKAN)) {
        return SDL_SetError("Window was not created with SDL_WINDOW_VULKAN");
    }
    /* SDL2 has no allocator parameter; it always passes NULL. */
    if (!SDL2_Vulkan_CreateSurface(data->sdl2_window, (void *)instance, (void *)surface)) {
        return SDL_SetError("SDL2_Vulkan_CreateSurface failed: %s",
                            SDL2_GetError ? SDL2_GetError() : "unknown");
    }
    return true;
}

static void SDL2VK_DestroySurface(SDL_VideoDevice *_this, VkInstance instance, VkSurfaceKHR surface,
                                  const struct VkAllocationCallbacks *allocator)
{
    SDL_Vulkan_DestroySurface_Internal(_this->vulkan_config.vkGetInstanceProcAddr, instance, surface, allocator);
}

void SDL2_InitVulkanHooks(SDL_VideoDevice *device)
{
    if (!SDL2_Vulkan_LoadLibrary || !SDL2_Vulkan_GetVkGetInstanceProcAddr || !SDL2_Vulkan_UnloadLibrary ||
        !SDL2_Vulkan_GetInstanceExtensions || !SDL2_Vulkan_CreateSurface || !SDL2_CreateWindow ||
        !SDL2_DestroyWindow) {
        return; // this SDL2 has no Vulkan
    }
    device->Vulkan_LoadLibrary = SDL2VK_LoadLibrary;
    device->Vulkan_UnloadLibrary = SDL2VK_UnloadLibrary;
    device->Vulkan_GetInstanceExtensions = SDL2VK_GetInstanceExtensions;
    device->Vulkan_CreateSurface = SDL2VK_CreateSurface;
    device->Vulkan_DestroySurface = SDL2VK_DestroySurface;
}

#else /* !SDL_VIDEO_VULKAN */

void SDL2_InitVulkanHooks(SDL_VideoDevice *device)
{
    (void)device;
}

#endif /* SDL_VIDEO_VULKAN */

#endif /* SDL_VIDEO_DRIVER_SDL2 */
