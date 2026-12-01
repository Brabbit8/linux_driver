int main() 
{
    fd=open("file",O_RDONLY);
    read(fd,buf,10);
    close(fd);
    return 0;
}
    int fd;
    char buf[10]; 
    
}
