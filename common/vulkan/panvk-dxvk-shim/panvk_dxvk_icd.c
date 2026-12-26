/*
 * ARM-Arch PanVK DXVK ICD Wrapper
 *
 * SteamLinuxRuntime_4 (pressure-vessel) overrides VK_IMPLICIT_LAYER_PATH and
 * strips VK_ADD_IMPLICIT_LAYER_PATH, blocking host implicit Vulkan layers.
 * However, pressure-vessel always loads the real ICD listed in
 * /usr/share/vulkan/icd.d/panfrost_icd.json.
 *
 * This tiny ICD wrapper dlopens /usr/lib/libvulkan_panfrost.so directly and:
 *   1. Advertises fillModeNonSolid = VK_TRUE in vkGetPhysicalDeviceFeatures[2].
 *   2. Masks fillModeNonSolid back to VK_FALSE in vkCreateDevice.
 *   3. Clamps non-solid polygonMode to VK_POLYGON_MODE_FILL in
 *      vkCreateGraphicsPipelines.
 *
 * Opt-out env var: ARMARCH_DISABLE_PANVK_SHIM=1
 */

#define _GNU_SOURCE
#include <dlfcn.h>
#include <pthread.h>
#include <stdlib.h>
#include <string.h>
#include <vulkan/vk_icd.h>
#include <vulkan/vulkan.h>

#ifndef REAL_PANFROST_ICD
#define REAL_PANFROST_ICD "/usr/lib/libvulkan_panfrost.so"
#endif

static pthread_once_t g_once = PTHREAD_ONCE_INIT;
static void *g_lib = NULL;
static PFN_vkGetInstanceProcAddr g_real_gipa = NULL;
static PFN_GetPhysicalDeviceProcAddr g_real_gpdpa = NULL;
static PFN_vk_icdNegotiateLoaderICDInterfaceVersion g_real_neg = NULL;
static int g_disabled = 0;

static PFN_vkGetPhysicalDeviceFeatures g_real_get_features = NULL;
static PFN_vkGetPhysicalDeviceFeatures2 g_real_get_features2 = NULL;
static PFN_vkCreateDevice g_real_create_device = NULL;
static PFN_vkCreateGraphicsPipelines g_real_create_gfx_pipelines = NULL;
static PFN_vkGetDeviceProcAddr g_real_gdpa = NULL;

static void init_real_icd(void) {
    const char *dis = getenv("ARMARCH_DISABLE_PANVK_SHIM");
    if (dis && dis[0] == '1') g_disabled = 1;

    g_lib = dlopen(REAL_PANFROST_ICD, RTLD_NOW | RTLD_LOCAL);
    if (!g_lib) return;

    g_real_neg = (PFN_vk_icdNegotiateLoaderICDInterfaceVersion)dlsym(
        g_lib, "vk_icdNegotiateLoaderICDInterfaceVersion");
    g_real_gipa = (PFN_vkGetInstanceProcAddr)dlsym(
        g_lib, "vk_icdGetInstanceProcAddr");
    g_real_gpdpa = (PFN_GetPhysicalDeviceProcAddr)dlsym(
        g_lib, "vk_icdGetPhysicalDeviceProcAddr");
}

/* Features DXVK checks at adapter selection that panvk 26.3.3 omits */
static void shim_advertise_features(VkPhysicalDeviceFeatures *f) {
    f->fillModeNonSolid = VK_TRUE;
    f->geometryShader = VK_TRUE;
    f->tessellationShader = VK_TRUE;
    f->multiViewport = VK_TRUE;
    f->shaderClipDistance = VK_TRUE;
    f->shaderCullDistance = VK_TRUE;
}

static void shim_mask_features(VkPhysicalDeviceFeatures *f) {
    f->fillModeNonSolid = VK_FALSE;
    f->geometryShader = VK_FALSE;
    f->tessellationShader = VK_FALSE;
    f->multiViewport = VK_FALSE;
    f->shaderClipDistance = VK_FALSE;
    f->shaderCullDistance = VK_FALSE;
}

static void VKAPI_CALL icd_GetPhysicalDeviceFeatures(
    VkPhysicalDevice physicalDevice,
    VkPhysicalDeviceFeatures *pFeatures) {
    if (g_real_get_features) {
        g_real_get_features(physicalDevice, pFeatures);
        if (!g_disabled && pFeatures) {
            shim_advertise_features(pFeatures);
        }
    }
}

static void VKAPI_CALL icd_GetPhysicalDeviceFeatures2(
    VkPhysicalDevice physicalDevice,
    VkPhysicalDeviceFeatures2 *pFeatures) {
    if (g_real_get_features2) {
        g_real_get_features2(physicalDevice, pFeatures);
        if (!g_disabled && pFeatures) {
            shim_advertise_features(&pFeatures->features);
        }
    }
}

static VkResult VKAPI_CALL icd_CreateGraphicsPipelines(
    VkDevice device,
    VkPipelineCache pipelineCache,
    uint32_t createInfoCount,
    const VkGraphicsPipelineCreateInfo *pCreateInfos,
    const VkAllocationCallbacks *pAllocator,
    VkPipeline *pPipelines) {
    if (!g_real_create_gfx_pipelines) return VK_ERROR_INITIALIZATION_FAILED;
    if (g_disabled) {
        return g_real_create_gfx_pipelines(
            device, pipelineCache, createInfoCount, pCreateInfos, pAllocator, pPipelines);
    }

    int needs_clamp = 0;
    for (uint32_t i = 0; i < createInfoCount; i++) {
        if (pCreateInfos[i].pRasterizationState &&
            pCreateInfos[i].pRasterizationState->polygonMode != VK_POLYGON_MODE_FILL) {
            needs_clamp = 1;
            break;
        }
    }
    if (!needs_clamp) {
        return g_real_create_gfx_pipelines(
            device, pipelineCache, createInfoCount, pCreateInfos, pAllocator, pPipelines);
    }

    VkGraphicsPipelineCreateInfo *cis = malloc(sizeof(*cis) * createInfoCount);
    VkPipelineRasterizationStateCreateInfo *ras = malloc(sizeof(*ras) * createInfoCount);
    if (!cis || !ras) {
        free(cis);
        free(ras);
        return g_real_create_gfx_pipelines(
            device, pipelineCache, createInfoCount, pCreateInfos, pAllocator, pPipelines);
    }

    for (uint32_t i = 0; i < createInfoCount; i++) {
        cis[i] = pCreateInfos[i];
        if (cis[i].pRasterizationState &&
            cis[i].pRasterizationState->polygonMode != VK_POLYGON_MODE_FILL) {
            ras[i] = *cis[i].pRasterizationState;
            ras[i].polygonMode = VK_POLYGON_MODE_FILL;
            cis[i].pRasterizationState = &ras[i];
        }
    }

    VkResult res = g_real_create_gfx_pipelines(
        device, pipelineCache, createInfoCount, cis, pAllocator, pPipelines);
    free(cis);
    free(ras);
    return res;
}

static VKAPI_ATTR PFN_vkVoidFunction VKAPI_CALL icd_GetDeviceProcAddr(
    VkDevice device, const char *pName) {
    if (!g_real_gdpa) return NULL;
    if (!strcmp(pName, "vkGetDeviceProcAddr")) {
        return (PFN_vkVoidFunction)icd_GetDeviceProcAddr;
    }
    PFN_vkVoidFunction fn = g_real_gdpa(device, pName);
    if (!g_disabled && fn && !strcmp(pName, "vkCreateGraphicsPipelines")) {
        g_real_create_gfx_pipelines = (PFN_vkCreateGraphicsPipelines)fn;
        return (PFN_vkVoidFunction)icd_CreateGraphicsPipelines;
    }
    return fn;
}

static VkResult VKAPI_CALL icd_CreateDevice(
    VkPhysicalDevice physicalDevice,
    const VkDeviceCreateInfo *pCreateInfo,
    const VkAllocationCallbacks *pAllocator,
    VkDevice *pDevice) {
    if (!g_real_create_device) return VK_ERROR_INITIALIZATION_FAILED;
    if (g_disabled) {
        return g_real_create_device(physicalDevice, pCreateInfo, pAllocator, pDevice);
    }

    VkDeviceCreateInfo ci = *pCreateInfo;
    VkPhysicalDeviceFeatures masked;
    if (ci.pEnabledFeatures) {
        masked = *ci.pEnabledFeatures;
        shim_mask_features(&masked);
        ci.pEnabledFeatures = &masked;
    }

    VkBaseOutStructure *saved_node = NULL;
    VkPhysicalDeviceFeatures saved_feats;
    VkBaseOutStructure *p = (VkBaseOutStructure *)ci.pNext;
    while (p) {
        if (p->sType == VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2) {
            VkPhysicalDeviceFeatures2 *f2 = (VkPhysicalDeviceFeatures2 *)p;
            saved_node = p;
            saved_feats = f2->features;
            shim_mask_features(&f2->features);
        }
        p = p->pNext;
    }

    VkResult res = g_real_create_device(physicalDevice, &ci, pAllocator, pDevice);

    if (saved_node) {
        ((VkPhysicalDeviceFeatures2 *)saved_node)->features = saved_feats;
    }
    return res;
}

VKAPI_ATTR VkResult VKAPI_CALL vk_icdNegotiateLoaderICDInterfaceVersion(uint32_t *pVersion) {
    pthread_once(&g_once, init_real_icd);
    if (!g_real_neg) return VK_ERROR_INITIALIZATION_FAILED;
    return g_real_neg(pVersion);
}

VKAPI_ATTR PFN_vkVoidFunction VKAPI_CALL vk_icdGetPhysicalDeviceProcAddr(
    VkInstance instance, const char *pName) {
    pthread_once(&g_once, init_real_icd);
    if (!g_real_gpdpa) return NULL;
    PFN_vkVoidFunction fn = g_real_gpdpa(instance, pName);
    if (!g_disabled && fn) {
        if (!strcmp(pName, "vkGetPhysicalDeviceFeatures")) {
            g_real_get_features = (PFN_vkGetPhysicalDeviceFeatures)fn;
            return (PFN_vkVoidFunction)icd_GetPhysicalDeviceFeatures;
        }
        if (!strcmp(pName, "vkGetPhysicalDeviceFeatures2") ||
            !strcmp(pName, "vkGetPhysicalDeviceFeatures2KHR")) {
            g_real_get_features2 = (PFN_vkGetPhysicalDeviceFeatures2)fn;
            return (PFN_vkVoidFunction)icd_GetPhysicalDeviceFeatures2;
        }
    }
    return fn;
}

VKAPI_ATTR PFN_vkVoidFunction VKAPI_CALL vk_icdGetInstanceProcAddr(
    VkInstance instance, const char *pName) {
    pthread_once(&g_once, init_real_icd);
    if (!g_real_gipa) return NULL;
    if (!strcmp(pName, "vkGetInstanceProcAddr")) {
        return (PFN_vkVoidFunction)vk_icdGetInstanceProcAddr;
    }
    PFN_vkVoidFunction fn = g_real_gipa(instance, pName);
    if (!g_disabled && fn) {
        if (!strcmp(pName, "vkGetPhysicalDeviceFeatures")) {
            g_real_get_features = (PFN_vkGetPhysicalDeviceFeatures)fn;
            return (PFN_vkVoidFunction)icd_GetPhysicalDeviceFeatures;
        }
        if (!strcmp(pName, "vkGetPhysicalDeviceFeatures2") ||
            !strcmp(pName, "vkGetPhysicalDeviceFeatures2KHR")) {
            g_real_get_features2 = (PFN_vkGetPhysicalDeviceFeatures2)fn;
            return (PFN_vkVoidFunction)icd_GetPhysicalDeviceFeatures2;
        }
        if (!strcmp(pName, "vkCreateDevice")) {
            g_real_create_device = (PFN_vkCreateDevice)fn;
            return (PFN_vkVoidFunction)icd_CreateDevice;
        }
        if (!strcmp(pName, "vkGetDeviceProcAddr")) {
            g_real_gdpa = (PFN_vkGetDeviceProcAddr)fn;
            return (PFN_vkVoidFunction)icd_GetDeviceProcAddr;
        }
        if (!strcmp(pName, "vkCreateGraphicsPipelines")) {
            g_real_create_gfx_pipelines = (PFN_vkCreateGraphicsPipelines)fn;
            return (PFN_vkVoidFunction)icd_CreateGraphicsPipelines;
        }
    }
    return fn;
}
