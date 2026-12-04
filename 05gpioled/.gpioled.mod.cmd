savedcmd_gpioled.mod := printf '%s\n'   gpioled.o | awk '!x[$$0]++ { print("./"$$0) }' > gpioled.mod
