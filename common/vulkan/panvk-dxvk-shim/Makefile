CC ?= gcc
CFLAGS ?= -O2 -fPIC -Wall -Wextra
LDFLAGS ?= -shared -Wl,-soname,libVkLayer_armarch_dxvk.so -lpthread

TARGET = libVkLayer_armarch_dxvk.so

all: $(TARGET)

$(TARGET): panvk_dxvk_shim.c
	$(CC) $(CFLAGS) -o $@ $< $(LDFLAGS)

install: $(TARGET)
	install -Dm755 $(TARGET) $(DESTDIR)/usr/local/lib/$(TARGET)
	install -Dm644 VkLayer_armarch_dxvk.json $(DESTDIR)/usr/share/vulkan/implicit_layer.d/VkLayer_armarch_dxvk.json

clean:
	rm -f $(TARGET)

.PHONY: all install clean
