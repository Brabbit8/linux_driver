ifneq ($(KERNELRELEASE),)
obj-m += key_input_driver.o
key_input_driver-y := key_input.o key_hw.o
else

KDIR ?= /home/lai/imx-forge/third_party/linux_mainline
KOUT ?= /home/lai/imx-forge/out/linux
ARCH := arm
CROSS_COMPILE := /opt/arm-gnu-toolchain/bin/arm-none-linux-gnueabihf-
MODULE_DIR := $(CURDIR)
APP := app_test

.PHONY: all modules app clean

all: modules app

modules:
	$(MAKE) -C $(KDIR) O=$(KOUT) M=$(MODULE_DIR) ARCH=$(ARCH) CROSS_COMPILE=$(CROSS_COMPILE) modules

app: $(APP)

$(APP): app.c
	$(CROSS_COMPILE)gcc -Wall -Wextra -O2 -o $@ $<

clean:
	$(MAKE) -C $(KDIR) O=$(KOUT) M=$(MODULE_DIR) ARCH=$(ARCH) CROSS_COMPILE=$(CROSS_COMPILE) clean
	$(RM) $(APP)

endif
