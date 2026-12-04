savedcmd_mychar.mod := printf '%s\n'   mychar.o | awk '!x[$$0]++ { print("./"$$0) }' > mychar.mod
