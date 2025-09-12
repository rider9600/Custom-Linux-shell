#include "kernel/types.h"
#include "kernel/stat.h"
#include "user/user.h"
#include "kernel/fcntl.h"
int main(int argc, char *argv[]) 
{
    int initial = getreadcount();
    printf("Initial read count: %d\n", initial);

    int fd = open("testfile.txt", O_CREATE | O_WRONLY);
    if (fd < 0) { printf("Cannot create testfile\n"); exit(1); }
    write(fd, "1234567890... (100 bytes of data)", 100);
    close(fd);

    fd = open("testfile.txt", O_RDONLY);
    char buf[100];
    int n = read(fd, buf, 100);
    close(fd);
    printf("Bytes read: %d\n", n);

    int final = getreadcount();
    printf("Final read count: %d\n", final);
    printf("Difference: %d\n", final - initial);

    exit(0);
}
