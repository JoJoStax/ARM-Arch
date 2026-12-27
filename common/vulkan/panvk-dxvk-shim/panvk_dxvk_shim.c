/*
 * ARM-Arch PanVK DXVK Compatibility Implicit Layer
 *
 * ARM Mali GPUs (panvk) do not yet implement hardware non-solid polygon fill
 * (VK_POLYGON_MODE_LINE / POINT), so Mesa reports fillModeNonSolid = VK_FALSE.
 * DXVK strictly requires fillModeNonSolid at adapter selection time and skips
 * Mali GPUs outright.
 *
 * This lightweight Vulkan implicit layer:
 *   1. Advertises fillModeNonSolid = VK_TRUE in vkGetPhysicalDeviceFeatures[2].
 *   2. Masks fillModeNonSolid back to VK_FALSE in vkCreateDevice so panvk does
 *      not return VK_ERROR_FEATURE_NOT_PRESENT.
 *   3. Clamps non-solid polygonMode values to VK_POLYGON_MODE_FILL inside
 *      vkCreateGraphicsPipelines so pipelines compile safely on Mali hardware.
 *
 * Opt-out env var: ARMARCH_DISABLE_PANVK_SHIM=1
 */

#define _GNU_SOURCE
#include <pthread.h>
#include <stdlib.h>
#include <string.h>
#include <vulkan/vk_layer.h>
#include <vulkan/vulkan.h>

#define MAX_INST 64
#define MAX_DEV 64

typedef struct {
    void *key;
    PFN_vkGetInstanceProcAddr gipa;
    PFN_vkDestroyInstance destroy;
    PFN_vkGetPhysicalDeviceFeatures get_features;
    PFN_vkGetPhysicalDeviceFeatures2 get_features2;
    PFN_vkGetPhysicalDeviceFeatures2 get_features2_khr;
    PFN_vkGetPhysicalDeviceFormatProperties get_fmt_props;
    PFN_vkGetPhysicalDeviceFormatProperties2 get_fmt_props2;
    PFN_vkGetPhysicalDeviceFormatProperties2 get_fmt_props2_khr;
    PFN_vkGetPhysicalDeviceImageFormatProperties get_img_fmt_props;
    PFN_vkGetPhysicalDeviceImageFormatProperties2 get_img_fmt_props2;
    PFN_vkGetPhysicalDeviceImageFormatProperties2 get_img_fmt_props2_khr;
    PFN_vkGetPhysicalDeviceMemoryProperties get_mem_props;
    PFN_vkGetPhysicalDeviceMemoryProperties2 get_mem_props2;
    PFN_vkGetPhysicalDeviceMemoryProperties2 get_mem_props2_khr;
} InstEntry;

typedef struct {
    void *key;
    PFN_vkGetDeviceProcAddr gdpa;
    PFN_vkDestroyDevice destroy;
    PFN_vkCreateGraphicsPipelines create_gfx_pipelines;
} DevEntry;

static pthread_mutex_t g_lock = PTHREAD_MUTEX_INITIALIZER;
static InstEntry g_inst[MAX_INST];
static DevEntry g_dev[MAX_DEV];

static void *dispatch_key(const void *obj) {
    return *(void *const *)obj;
}

static InstEntry *find_inst(const void *obj) {
    void *k = dispatch_key(obj);
    for (int i = 0; i < MAX_INST; i++) {
        if (g_inst[i].key == k) return &g_inst[i];
    }
    return NULL;
}

static DevEntry *find_dev(const void *obj) {
    void *k = dispatch_key(obj);
    for (int i = 0; i < MAX_DEV; i++) {
        if (g_dev[i].key == k) return &g_dev[i];
    }
    return NULL;
}

static void add_inst(void *obj, PFN_vkGetInstanceProcAddr gipa, VkInstance inst) {
    void *k = dispatch_key(obj);
    pthread_mutex_lock(&g_lock);
    for (int i = 0; i < MAX_INST; i++) {
        if (g_inst[i].key == NULL || g_inst[i].key == k) {
            g_inst[i].key = k;
            g_inst[i].gipa = gipa;
            g_inst[i].destroy = (PFN_vkDestroyInstance)gipa(inst, "vkDestroyInstance");
            g_inst[i].get_features = (PFN_vkGetPhysicalDeviceFeatures)gipa(inst, "vkGetPhysicalDeviceFeatures");
            g_inst[i].get_features2 = (PFN_vkGetPhysicalDeviceFeatures2)gipa(inst, "vkGetPhysicalDeviceFeatures2");
            g_inst[i].get_features2_khr = (PFN_vkGetPhysicalDeviceFeatures2)gipa(inst, "vkGetPhysicalDeviceFeatures2KHR");
            g_inst[i].get_fmt_props = (PFN_vkGetPhysicalDeviceFormatProperties)gipa(inst, "vkGetPhysicalDeviceFormatProperties");
            g_inst[i].get_fmt_props2 = (PFN_vkGetPhysicalDeviceFormatProperties2)gipa(inst, "vkGetPhysicalDeviceFormatProperties2");
            g_inst[i].get_fmt_props2_khr = (PFN_vkGetPhysicalDeviceFormatProperties2)gipa(inst, "vkGetPhysicalDeviceFormatProperties2KHR");
            g_inst[i].get_img_fmt_props = (PFN_vkGetPhysicalDeviceImageFormatProperties)gipa(inst, "vkGetPhysicalDeviceImageFormatProperties");
            g_inst[i].get_img_fmt_props2 = (PFN_vkGetPhysicalDeviceImageFormatProperties2)gipa(inst, "vkGetPhysicalDeviceImageFormatProperties2");
            g_inst[i].get_img_fmt_props2_khr = (PFN_vkGetPhysicalDeviceImageFormatProperties2)gipa(inst, "vkGetPhysicalDeviceImageFormatProperties2KHR");
            g_inst[i].get_mem_props = (PFN_vkGetPhysicalDeviceMemoryProperties)gipa(inst, "vkGetPhysicalDeviceMemoryProperties");
            g_inst[i].get_mem_props2 = (PFN_vkGetPhysicalDeviceMemoryProperties2)gipa(inst, "vkGetPhysicalDeviceMemoryProperties2");
            g_inst[i].get_mem_props2_khr = (PFN_vkGetPhysicalDeviceMemoryProperties2)gipa(inst, "vkGetPhysicalDeviceMemoryProperties2KHR");
            break;
        }
    }
    pthread_mutex_unlock(&g_lock);
}

static void del_inst(void *obj) {
    void *k = dispatch_key(obj);
    pthread_mutex_lock(&g_lock);
    for (int i = 0; i < MAX_INST; i++) {
        if (g_inst[i].key == k) {
            memset(&g_inst[i], 0, sizeof(g_inst[i]));
            break;
        }
    }
    pthread_mutex_unlock(&g_lock);
}

static void add_dev(void *obj, PFN_vkGetDeviceProcAddr gdpa, VkDevice dev) {
    void *k = dispatch_key(obj);
    pthread_mutex_lock(&g_lock);
    for (int i = 0; i < MAX_DEV; i++) {
        if (g_dev[i].key == NULL || g_dev[i].key == k) {
            g_dev[i].key = k;
            g_dev[i].gdpa = gdpa;
            g_dev[i].destroy = (PFN_vkDestroyDevice)gdpa(dev, "vkDestroyDevice");
            g_dev[i].create_gfx_pipelines = (PFN_vkCreateGraphicsPipelines)gdpa(dev, "vkCreateGraphicsPipelines");
            break;
        }
    }
    pthread_mutex_unlock(&g_lock);
}

static void del_dev(void *obj) {
    void *k = dispatch_key(obj);
    pthread_mutex_lock(&g_lock);
    for (int i = 0; i < MAX_DEV; i++) {
        if (g_dev[i].key == k) {
            memset(&g_dev[i], 0, sizeof(g_dev[i]));
            break;
        }
    }
    pthread_mutex_unlock(&g_lock);
}

static VkResult VKAPI_CALL shim_CreateInstance(
    const VkInstanceCreateInfo *pCreateInfo,
    const VkAllocationCallbacks *pAllocator,
    VkInstance *pInstance) {

    VkLayerInstanceCreateInfo *chain_info = (VkLayerInstanceCreateInfo *)pCreateInfo->pNext;
    while (chain_info &&
           !(chain_info->sType == VK_STRUCTURE_TYPE_LOADER_INSTANCE_CREATE_INFO &&
             chain_info->function == VK_LAYER_LINK_INFO)) {
        chain_info = (VkLayerInstanceCreateInfo *)chain_info->pNext;
    }
    if (!chain_info) return VK_ERROR_INITIALIZATION_FAILED;

    PFN_vkGetInstanceProcAddr gipa = chain_info->u.pLayerInfo->pfnNextGetInstanceProcAddr;
    chain_info->u.pLayerInfo = chain_info->u.pLayerInfo->pNext;

    PFN_vkCreateInstance create = (PFN_vkCreateInstance)gipa(NULL, "vkCreateInstance");
    if (!create) return VK_ERROR_INITIALIZATION_FAILED;

    VkResult res = create(pCreateInfo, pAllocator, pInstance);
    if (res == VK_SUCCESS) {
        add_inst(*pInstance, gipa, *pInstance);
    }
    return res;
}

static void VKAPI_CALL shim_DestroyInstance(
    VkInstance instance,
    const VkAllocationCallbacks *pAllocator) {
    if (!instance) return;
    pthread_mutex_lock(&g_lock);
    InstEntry *e = find_inst(instance);
    PFN_vkDestroyInstance fn = e ? e->destroy : NULL;
    pthread_mutex_unlock(&g_lock);
    if (fn) fn(instance, pAllocator);
    del_inst(instance);
}

static int fake_bc_enabled(void) {
    const char *v = getenv("ARMARCH_FAKE_BC");
    return v && v[0] == '1';
}

static void VKAPI_CALL shim_GetPhysicalDeviceFeatures(
    VkPhysicalDevice physicalDevice,
    VkPhysicalDeviceFeatures *pFeatures) {
    pthread_mutex_lock(&g_lock);
    InstEntry *e = find_inst(physicalDevice);
    PFN_vkGetPhysicalDeviceFeatures fn = e ? e->get_features : NULL;
    pthread_mutex_unlock(&g_lock);
    if (fn) {
        fn(physicalDevice, pFeatures);
        if (pFeatures) {
            pFeatures->fillModeNonSolid = VK_TRUE;
            if (fake_bc_enabled()) pFeatures->textureCompressionBC = VK_TRUE;
        }
    }
}

static void VKAPI_CALL shim_GetPhysicalDeviceFeatures2(
    VkPhysicalDevice physicalDevice,
    VkPhysicalDeviceFeatures2 *pFeatures) {
    pthread_mutex_lock(&g_lock);
    InstEntry *e = find_inst(physicalDevice);
    PFN_vkGetPhysicalDeviceFeatures2 fn = e ? e->get_features2 : NULL;
    pthread_mutex_unlock(&g_lock);
    if (fn) {
        fn(physicalDevice, pFeatures);
        if (pFeatures) {
            pFeatures->features.fillModeNonSolid = VK_TRUE;
            if (fake_bc_enabled()) pFeatures->features.textureCompressionBC = VK_TRUE;
        }
    }
}

static void VKAPI_CALL shim_GetPhysicalDeviceFeatures2KHR(
    VkPhysicalDevice physicalDevice,
    VkPhysicalDeviceFeatures2 *pFeatures) {
    pthread_mutex_lock(&g_lock);
    InstEntry *e = find_inst(physicalDevice);
    PFN_vkGetPhysicalDeviceFeatures2 fn = e ? e->get_features2_khr : NULL;
    pthread_mutex_unlock(&g_lock);
    if (fn) {
        fn(physicalDevice, pFeatures);
        if (pFeatures) {
            pFeatures->features.fillModeNonSolid = VK_TRUE;
            if (fake_bc_enabled()) pFeatures->features.textureCompressionBC = VK_TRUE;
        }
    }
}

static VkFormat map_bc_to_astc(VkFormat format) {
    switch (format) {
        case VK_FORMAT_BC1_RGB_SRGB_BLOCK:
        case VK_FORMAT_BC1_RGBA_SRGB_BLOCK:
        case VK_FORMAT_BC2_SRGB_BLOCK:
        case VK_FORMAT_BC3_SRGB_BLOCK:
        case VK_FORMAT_BC7_SRGB_BLOCK:
            return VK_FORMAT_ASTC_4x4_SRGB_BLOCK;
        case VK_FORMAT_BC1_RGB_UNORM_BLOCK:
        case VK_FORMAT_BC1_RGBA_UNORM_BLOCK:
        case VK_FORMAT_BC2_UNORM_BLOCK:
        case VK_FORMAT_BC3_UNORM_BLOCK:
        case VK_FORMAT_BC4_UNORM_BLOCK:
        case VK_FORMAT_BC4_SNORM_BLOCK:
        case VK_FORMAT_BC5_UNORM_BLOCK:
        case VK_FORMAT_BC5_SNORM_BLOCK:
        case VK_FORMAT_BC6H_UFLOAT_BLOCK:
        case VK_FORMAT_BC6H_SFLOAT_BLOCK:
        case VK_FORMAT_BC7_UNORM_BLOCK:
            return VK_FORMAT_ASTC_4x4_UNORM_BLOCK;
        default:
            return format;
    }
}

static void VKAPI_CALL shim_GetPhysicalDeviceFormatProperties(
    VkPhysicalDevice physicalDevice,
    VkFormat format,
    VkFormatProperties *pFormatProperties) {
    pthread_mutex_lock(&g_lock);
    InstEntry *e = find_inst(physicalDevice);
    PFN_vkGetPhysicalDeviceFormatProperties fn = e ? e->get_fmt_props : NULL;
    pthread_mutex_unlock(&g_lock);
    if (fn) {
        fn(physicalDevice, map_bc_to_astc(format), pFormatProperties);
    }
}

static void VKAPI_CALL shim_GetPhysicalDeviceFormatProperties2(
    VkPhysicalDevice physicalDevice,
    VkFormat format,
    VkFormatProperties2 *pFormatProperties) {
    pthread_mutex_lock(&g_lock);
    InstEntry *e = find_inst(physicalDevice);
    PFN_vkGetPhysicalDeviceFormatProperties2 fn = e ? e->get_fmt_props2 : NULL;
    pthread_mutex_unlock(&g_lock);
    if (fn) {
        fn(physicalDevice, map_bc_to_astc(format), pFormatProperties);
    }
}

static void VKAPI_CALL shim_GetPhysicalDeviceFormatProperties2KHR(
    VkPhysicalDevice physicalDevice,
    VkFormat format,
    VkFormatProperties2 *pFormatProperties) {
    pthread_mutex_lock(&g_lock);
    InstEntry *e = find_inst(physicalDevice);
    PFN_vkGetPhysicalDeviceFormatProperties2 fn = e ? e->get_fmt_props2_khr : NULL;
    pthread_mutex_unlock(&g_lock);
    if (fn) {
        fn(physicalDevice, map_bc_to_astc(format), pFormatProperties);
    }
}

static VkResult VKAPI_CALL shim_GetPhysicalDeviceImageFormatProperties(
    VkPhysicalDevice physicalDevice,
    VkFormat format,
    VkImageType type,
    VkImageTiling tiling,
    VkImageUsageFlags usage,
    VkImageCreateFlags flags,
    VkImageFormatProperties *pImageFormatProperties) {
    pthread_mutex_lock(&g_lock);
    InstEntry *e = find_inst(physicalDevice);
    PFN_vkGetPhysicalDeviceImageFormatProperties fn = e ? e->get_img_fmt_props : NULL;
    pthread_mutex_unlock(&g_lock);
    if (!fn) return VK_ERROR_FORMAT_NOT_SUPPORTED;
    return fn(physicalDevice, map_bc_to_astc(format), type, tiling, usage, flags, pImageFormatProperties);
}

static VkResult VKAPI_CALL shim_GetPhysicalDeviceImageFormatProperties2(
    VkPhysicalDevice physicalDevice,
    const VkPhysicalDeviceImageFormatInfo2 *pImageFormatInfo,
    VkImageFormatProperties2 *pImageFormatProperties) {
    pthread_mutex_lock(&g_lock);
    InstEntry *e = find_inst(physicalDevice);
    PFN_vkGetPhysicalDeviceImageFormatProperties2 fn = e ? e->get_img_fmt_props2 : NULL;
    pthread_mutex_unlock(&g_lock);
    if (!fn) return VK_ERROR_FORMAT_NOT_SUPPORTED;
    if (!pImageFormatInfo) return fn(physicalDevice, pImageFormatInfo, pImageFormatProperties);
    VkFormat mapped = map_bc_to_astc(pImageFormatInfo->format);
    if (mapped == pImageFormatInfo->format) {
        return fn(physicalDevice, pImageFormatInfo, pImageFormatProperties);
    }
    VkPhysicalDeviceImageFormatInfo2 info = *pImageFormatInfo;
    info.format = mapped;
    return fn(physicalDevice, &info, pImageFormatProperties);
}

static VkDeviceSize max_vram_bytes(void) {
    const char *v = getenv("ARMARCH_MAX_VRAM_MB");
    if (!v || !v[0]) return 0;
    long mb = strtol(v, NULL, 10);
    if (mb <= 0) return 0;
    return (VkDeviceSize)mb * 1024ULL * 1024ULL;
}

static void clamp_memory_heaps(VkPhysicalDeviceMemoryProperties *props, void *pNext) {
    if (!props) return;
    VkDeviceSize cap = max_vram_bytes();
    if (cap == 0) return;
    for (uint32_t i = 0; i < props->memoryHeapCount; i++) {
        if ((props->memoryHeaps[i].flags & VK_MEMORY_HEAP_DEVICE_LOCAL_BIT) &&
            props->memoryHeaps[i].size > cap) {
            props->memoryHeaps[i].size = cap;
        }
    }
    VkBaseOutStructure *p = (VkBaseOutStructure *)pNext;
    while (p) {
        if (p->sType == VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_MEMORY_BUDGET_PROPERTIES_EXT) {
            VkPhysicalDeviceMemoryBudgetPropertiesEXT *b =
                (VkPhysicalDeviceMemoryBudgetPropertiesEXT *)p;
            for (uint32_t i = 0; i < props->memoryHeapCount; i++) {
                if ((props->memoryHeaps[i].flags & VK_MEMORY_HEAP_DEVICE_LOCAL_BIT) &&
                    b->heapBudget[i] > cap) {
                    b->heapBudget[i] = cap;
                }
            }
        }
        p = p->pNext;
    }
}

static void VKAPI_CALL shim_GetPhysicalDeviceMemoryProperties(
    VkPhysicalDevice physicalDevice,
    VkPhysicalDeviceMemoryProperties *pMemoryProperties) {
    pthread_mutex_lock(&g_lock);
    InstEntry *e = find_inst(physicalDevice);
    PFN_vkGetPhysicalDeviceMemoryProperties fn = e ? e->get_mem_props : NULL;
    pthread_mutex_unlock(&g_lock);
    if (fn) {
        fn(physicalDevice, pMemoryProperties);
        clamp_memory_heaps(pMemoryProperties, NULL);
    }
}

static void VKAPI_CALL shim_GetPhysicalDeviceMemoryProperties2(
    VkPhysicalDevice physicalDevice,
    VkPhysicalDeviceMemoryProperties2 *pMemoryProperties) {
    pthread_mutex_lock(&g_lock);
    InstEntry *e = find_inst(physicalDevice);
    PFN_vkGetPhysicalDeviceMemoryProperties2 fn = e ? e->get_mem_props2 : NULL;
    pthread_mutex_unlock(&g_lock);
    if (fn) {
        fn(physicalDevice, pMemoryProperties);
        if (pMemoryProperties) {
            clamp_memory_heaps(&pMemoryProperties->memoryProperties, pMemoryProperties->pNext);
        }
    }
}

static void VKAPI_CALL shim_GetPhysicalDeviceMemoryProperties2KHR(
    VkPhysicalDevice physicalDevice,
    VkPhysicalDeviceMemoryProperties2 *pMemoryProperties) {
    pthread_mutex_lock(&g_lock);
    InstEntry *e = find_inst(physicalDevice);
    PFN_vkGetPhysicalDeviceMemoryProperties2 fn = e ? e->get_mem_props2_khr : NULL;
    pthread_mutex_unlock(&g_lock);
    if (fn) {
        fn(physicalDevice, pMemoryProperties);
        if (pMemoryProperties) {
            clamp_memory_heaps(&pMemoryProperties->memoryProperties, pMemoryProperties->pNext);
        }
    }
}

static VkResult VKAPI_CALL shim_GetPhysicalDeviceImageFormatProperties2KHR(
    VkPhysicalDevice physicalDevice,
    const VkPhysicalDeviceImageFormatInfo2 *pImageFormatInfo,
    VkImageFormatProperties2 *pImageFormatProperties) {
    pthread_mutex_lock(&g_lock);
    InstEntry *e = find_inst(physicalDevice);
    PFN_vkGetPhysicalDeviceImageFormatProperties2 fn = e ? e->get_img_fmt_props2_khr : NULL;
    pthread_mutex_unlock(&g_lock);
    if (!fn) return VK_ERROR_FORMAT_NOT_SUPPORTED;
    if (!pImageFormatInfo) return fn(physicalDevice, pImageFormatInfo, pImageFormatProperties);
    VkFormat mapped = map_bc_to_astc(pImageFormatInfo->format);
    if (mapped == pImageFormatInfo->format) {
        return fn(physicalDevice, pImageFormatInfo, pImageFormatProperties);
    }
    VkPhysicalDeviceImageFormatInfo2 info = *pImageFormatInfo;
    info.format = mapped;
    return fn(physicalDevice, &info, pImageFormatProperties);
}

static VkResult VKAPI_CALL shim_CreateDevice(
    VkPhysicalDevice physicalDevice,
    const VkDeviceCreateInfo *pCreateInfo,
    const VkAllocationCallbacks *pAllocator,
    VkDevice *pDevice) {

    VkLayerDeviceCreateInfo *chain_info = (VkLayerDeviceCreateInfo *)pCreateInfo->pNext;
    while (chain_info &&
           !(chain_info->sType == VK_STRUCTURE_TYPE_LOADER_DEVICE_CREATE_INFO &&
             chain_info->function == VK_LAYER_LINK_INFO)) {
        chain_info = (VkLayerDeviceCreateInfo *)chain_info->pNext;
    }
    if (!chain_info) return VK_ERROR_INITIALIZATION_FAILED;

    PFN_vkGetInstanceProcAddr gipa = chain_info->u.pLayerInfo->pfnNextGetInstanceProcAddr;
    PFN_vkGetDeviceProcAddr gdpa = chain_info->u.pLayerInfo->pfnNextGetDeviceProcAddr;
    chain_info->u.pLayerInfo = chain_info->u.pLayerInfo->pNext;

    PFN_vkCreateDevice create = (PFN_vkCreateDevice)gipa(NULL, "vkCreateDevice");
    if (!create) return VK_ERROR_INITIALIZATION_FAILED;

    /* Copy VkDeviceCreateInfo so we can mask unsupported features safely */
    VkDeviceCreateInfo ci = *pCreateInfo;
    VkPhysicalDeviceFeatures masked_features;
    if (ci.pEnabledFeatures) {
        masked_features = *ci.pEnabledFeatures;
        masked_features.fillModeNonSolid = VK_FALSE;
        masked_features.textureCompressionBC = VK_FALSE;
        ci.pEnabledFeatures = &masked_features;
    }

    /* Also mask any VkPhysicalDeviceFeatures2 chained in pNext */
    VkBaseOutStructure *saved_node = NULL;
    VkBool32 saved_fill = VK_FALSE;
    VkBool32 saved_bc = VK_FALSE;
    VkBaseOutStructure *p = (VkBaseOutStructure *)ci.pNext;
    while (p) {
        if (p->sType == VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2) {
            VkPhysicalDeviceFeatures2 *f2 = (VkPhysicalDeviceFeatures2 *)p;
            if (f2->features.fillModeNonSolid || f2->features.textureCompressionBC) {
                saved_node = p;
                saved_fill = f2->features.fillModeNonSolid;
                saved_bc = f2->features.textureCompressionBC;
                f2->features.fillModeNonSolid = VK_FALSE;
                f2->features.textureCompressionBC = VK_FALSE;
            }
        }
        p = p->pNext;
    }

    VkResult res = create(physicalDevice, &ci, pAllocator, pDevice);

    /* Restore caller's struct if we toggled it */
    if (saved_node) {
        VkPhysicalDeviceFeatures2 *f2 = (VkPhysicalDeviceFeatures2 *)saved_node;
        f2->features.fillModeNonSolid = saved_fill;
        f2->features.textureCompressionBC = saved_bc;
    }

    if (res == VK_SUCCESS) {
        add_dev(*pDevice, gdpa, *pDevice);
    }
    return res;
}

static void VKAPI_CALL shim_DestroyDevice(
    VkDevice device,
    const VkAllocationCallbacks *pAllocator) {
    if (!device) return;
    pthread_mutex_lock(&g_lock);
    DevEntry *e = find_dev(device);
    PFN_vkDestroyDevice fn = e ? e->destroy : NULL;
    pthread_mutex_unlock(&g_lock);
    if (fn) fn(device, pAllocator);
    del_dev(device);
}

static VkResult VKAPI_CALL shim_CreateGraphicsPipelines(
    VkDevice device,
    VkPipelineCache pipelineCache,
    uint32_t createInfoCount,
    const VkGraphicsPipelineCreateInfo *pCreateInfos,
    const VkAllocationCallbacks *pAllocator,
    VkPipeline *pPipelines) {

    pthread_mutex_lock(&g_lock);
    DevEntry *e = find_dev(device);
    PFN_vkCreateGraphicsPipelines fn = e ? e->create_gfx_pipelines : NULL;
    pthread_mutex_unlock(&g_lock);
    if (!fn) return VK_ERROR_INITIALIZATION_FAILED;

    int needs_clamp = 0;
    for (uint32_t i = 0; i < createInfoCount; i++) {
        if (pCreateInfos[i].pRasterizationState &&
            pCreateInfos[i].pRasterizationState->polygonMode != VK_POLYGON_MODE_FILL) {
            needs_clamp = 1;
            break;
        }
    }
    if (!needs_clamp) {
        return fn(device, pipelineCache, createInfoCount, pCreateInfos, pAllocator, pPipelines);
    }

    VkGraphicsPipelineCreateInfo *cis = malloc(sizeof(*cis) * createInfoCount);
    VkPipelineRasterizationStateCreateInfo *ras = malloc(sizeof(*ras) * createInfoCount);
    if (!cis || !ras) {
        free(cis);
        free(ras);
        return fn(device, pipelineCache, createInfoCount, pCreateInfos, pAllocator, pPipelines);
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

    VkResult res = fn(device, pipelineCache, createInfoCount, cis, pAllocator, pPipelines);
    free(cis);
    free(ras);
    return res;
}

VKAPI_ATTR PFN_vkVoidFunction VKAPI_CALL vkGetDeviceProcAddr(VkDevice device, const char *pName) {
    if (!strcmp(pName, "vkGetDeviceProcAddr")) return (PFN_vkVoidFunction)vkGetDeviceProcAddr;
    if (!strcmp(pName, "vkDestroyDevice")) return (PFN_vkVoidFunction)shim_DestroyDevice;
    if (!strcmp(pName, "vkCreateGraphicsPipelines")) return (PFN_vkVoidFunction)shim_CreateGraphicsPipelines;
    pthread_mutex_lock(&g_lock);
    DevEntry *e = find_dev(device);
    PFN_vkGetDeviceProcAddr gdpa = e ? e->gdpa : NULL;
    pthread_mutex_unlock(&g_lock);
    return gdpa ? gdpa(device, pName) : NULL;
}

VKAPI_ATTR PFN_vkVoidFunction VKAPI_CALL vkGetInstanceProcAddr(VkInstance instance, const char *pName) {
    if (!strcmp(pName, "vkGetInstanceProcAddr")) return (PFN_vkVoidFunction)vkGetInstanceProcAddr;
    if (!strcmp(pName, "vkCreateInstance")) return (PFN_vkVoidFunction)shim_CreateInstance;
    if (!strcmp(pName, "vkDestroyInstance")) return (PFN_vkVoidFunction)shim_DestroyInstance;
    if (!strcmp(pName, "vkCreateDevice")) return (PFN_vkVoidFunction)shim_CreateDevice;
    if (!strcmp(pName, "vkGetPhysicalDeviceFeatures")) return (PFN_vkVoidFunction)shim_GetPhysicalDeviceFeatures;
    if (!strcmp(pName, "vkGetPhysicalDeviceFeatures2")) return (PFN_vkVoidFunction)shim_GetPhysicalDeviceFeatures2;
    if (!strcmp(pName, "vkGetPhysicalDeviceFeatures2KHR")) return (PFN_vkVoidFunction)shim_GetPhysicalDeviceFeatures2KHR;
    if (!strcmp(pName, "vkGetPhysicalDeviceFormatProperties")) return (PFN_vkVoidFunction)shim_GetPhysicalDeviceFormatProperties;
    if (!strcmp(pName, "vkGetPhysicalDeviceFormatProperties2")) return (PFN_vkVoidFunction)shim_GetPhysicalDeviceFormatProperties2;
    if (!strcmp(pName, "vkGetPhysicalDeviceFormatProperties2KHR")) return (PFN_vkVoidFunction)shim_GetPhysicalDeviceFormatProperties2KHR;
    if (!strcmp(pName, "vkGetPhysicalDeviceImageFormatProperties")) return (PFN_vkVoidFunction)shim_GetPhysicalDeviceImageFormatProperties;
    if (!strcmp(pName, "vkGetPhysicalDeviceImageFormatProperties2")) return (PFN_vkVoidFunction)shim_GetPhysicalDeviceImageFormatProperties2;
    if (!strcmp(pName, "vkGetPhysicalDeviceImageFormatProperties2KHR")) return (PFN_vkVoidFunction)shim_GetPhysicalDeviceImageFormatProperties2KHR;
    if (!strcmp(pName, "vkGetPhysicalDeviceMemoryProperties")) return (PFN_vkVoidFunction)shim_GetPhysicalDeviceMemoryProperties;
    if (!strcmp(pName, "vkGetPhysicalDeviceMemoryProperties2")) return (PFN_vkVoidFunction)shim_GetPhysicalDeviceMemoryProperties2;
    if (!strcmp(pName, "vkGetPhysicalDeviceMemoryProperties2KHR")) return (PFN_vkVoidFunction)shim_GetPhysicalDeviceMemoryProperties2KHR;
    pthread_mutex_lock(&g_lock);
    InstEntry *e = find_inst(instance);
    PFN_vkGetInstanceProcAddr gipa = e ? e->gipa : NULL;
    pthread_mutex_unlock(&g_lock);
    return gipa ? gipa(instance, pName) : NULL;
}

VKAPI_ATTR VkResult VKAPI_CALL vkNegotiateLoaderLayerInterfaceVersion(VkNegotiateLayerInterface *pVersionStruct) {
    if (!pVersionStruct || pVersionStruct->sType != LAYER_NEGOTIATE_INTERFACE_STRUCT) {
        return VK_ERROR_INITIALIZATION_FAILED;
    }
    if (pVersionStruct->loaderLayerInterfaceVersion >= 2) {
        pVersionStruct->loaderLayerInterfaceVersion = 2;
        pVersionStruct->pfnGetInstanceProcAddr = vkGetInstanceProcAddr;
        pVersionStruct->pfnGetDeviceProcAddr = vkGetDeviceProcAddr;
        pVersionStruct->pfnGetPhysicalDeviceProcAddr = NULL;
    }
    return VK_SUCCESS;
}
