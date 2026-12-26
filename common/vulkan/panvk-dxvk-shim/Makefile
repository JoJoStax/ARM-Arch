CC ?= gcc
CFLAGS ?= -O2 -fPIC -Wall -Wextra
LDFLAGS_LAYER ?= -shared -Wl,-soname,libVkLayer_armarch_dxvk.so -lpthread
LDFLAGS_ICD ?= -shared -Wl,-soname,libvulkan_panfrost_dxvk.so -ldl -lpthread

LAYER = libVkLayer_armarch_dxvk.so
ICD = libvulkan_panfrost_dxvk.so

all: $(LAYER) $(ICD)

$(LAYER): panvk_dxvk_shim.c
	$(CC) $(CFLAGS) -o $@ $< $(LDFLAGS_LAYER)

$(ICD): panvk_dxvk_icd.c
	$(CC) $(CFLAGS) -o $@ $< $(LDFLAGS_ICD)

install: $(LAYER) $(ICD)
	install -Dm755 $(LAYER) $(DESTDIR)/usr/local/lib/$(LAYER)
	install -Dm755 $(ICD) $(DESTDIR)/usr/local/lib/$(ICD)
	install -Dm644 VkLayer_armarch_dxvk.json $(DESTDIR)/usr/share/vulkan/implicit_layer.d/VkLayer_armarch_dxvk.json

clean:
	rm -f $(LAYER) $(ICD)

.PHONY: all install clean
