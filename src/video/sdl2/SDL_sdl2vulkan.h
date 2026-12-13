/*
  SDL2 backend - Vulkan support (delegated to the loaded SDL2)
*/
#ifndef SDL_sdl2vulkan_h
#define SDL_sdl2vulkan_h

#include "SDL_internal.h"

#ifdef SDL_VIDEO_DRIVER_SDL2

/* Installs the Vulkan_* hooks on `device` when SDL_VIDEO_VULKAN is enabled
 * and the loaded SDL2 exports the needed SDL_Vulkan_* functions. Otherwise
 * leaves them NULL so SDL3 reports Vulkan as unsupported. */
extern void SDL2_InitVulkanHooks(SDL_VideoDevice *device);

#endif /* SDL_VIDEO_DRIVER_SDL2 */

#endif /* SDL_sdl2vulkan_h */
