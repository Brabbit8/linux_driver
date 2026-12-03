ifneq ($(KERNELRELEASE),)
obj-m += led_device.o
obj-m += led_driver.o
else

KDIR ?= /home/lai/imx-forge/third_party/linux_mainline
KOUT ?= /home/lai/imx-forge/out/linux
ARCH ?= arm
CROSS_COMPILE ?= /opt/arm-gnu-toolchain/bin/arm-none-linux-gnueabihf-
MODULE_DIR := $(CURDIR)

.PHONY: all clean
all:
	$(MAKE) -C $(KDIR) O=$(KOUT) M=$(MODULE_DIR) ARCH=$(ARCH) CROSS_COMPILE=$(CROSS_COMPILE) modules

clean:
	$(MAKE) -C $(KDIR) O=$(KOUT) M=$(MODULE_DIR) ARCH=$(ARCH) CROSS_COMPILE=$(CROSS_COMPILE) clean

endif
