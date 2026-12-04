/*
@file: gpioled.c
@brief: GPIO LED驱动程序
@version: 1.0
@date: 2026年12月4日13点22分
*/
#include <ctype.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>

int main(int argc, char *argv[])
{
    int fd;
    char buf[1];
    if(argc != 2)
    {
        printf("Usage: %s <0|1>\n", argv[0]);
        return -1;
    }
    fd = open("/dev/gpioled", O_RDWR);
    if(fd < 0)
    {
        perror("open");
        return -1;
    }
    buf[0] = atoi(argv[1]);
    int ret;
    ret = write(fd, buf, sizeof(buf));
    if(ret < 0)
    {
        perror("write");
        close(fd);
        return -1;
    }
    ret=close(fd);
    if(ret < 0)
    {
        perror("close");
        return -1;
    }
    return 0;
}