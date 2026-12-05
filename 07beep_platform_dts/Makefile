ifneq ($(KERNELRELEASE),)
obj-m += beep_platform_dts.o
else
KDIR ?= /home/lai/imx-forge/third_party/linux_mainline
KOUT ?= /home/lai/imx-forge/out/linux
ARCH := arm
CROSS_COMPILE := /opt/arm-gnu-toolchain/bin/arm-none-linux-gnueabihf-

.PHONY: all clean
all:
	$(MAKE) -C $(KDIR) O=$(KOUT) M=$(CURDIR) ARCH=$(ARCH) CROSS_COMPILE=$(CROSS_COMPILE) modules

clean:
	$(MAKE) -C $(KDIR) O=$(KOUT) M=$(CURDIR) ARCH=$(ARCH) CROSS_COMPILE=$(CROSS_COMPILE) clean
endif
