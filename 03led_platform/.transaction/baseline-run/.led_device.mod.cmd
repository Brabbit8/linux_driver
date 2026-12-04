savedcmd_led_device.mod := printf '%s\n'   led_device.o | awk '!x[$$0]++ { print("./"$$0) }' > led_device.mod
