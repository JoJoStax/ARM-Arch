# `cachyos-pi` (`CachyOS/packageinstaller`) Patch Notes

On ARM64 Qt 6.12 / GCC 16, `src/graphics.cpp` fails to compile in `hasVulkanGpu()` due to a `VkPhysicalDevice` vs `void*` lambda concept mismatch with `std::ranges::any_of`.

Workaround used on `TB373FU`:
- Change `hasVulkanGpu()` in `src/graphics.cpp` to `return false;` so `cachyos-pi` uses Panfrost OpenGL cleanly.
