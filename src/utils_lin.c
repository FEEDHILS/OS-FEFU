#pragma once
#include <fcntl.h>
#include <stdio.h>
#include <termios.h>
#include <unistd.h>
#include <string.h>
#include "utils.h"


int GetDevice(char* filepath, int* fd)
{
    *fd = open(filepath, O_RDONLY | O_NOCTTY);
    if (*fd < 0)
    {
        perror("open");
        return 1;
    }
    struct termios t;
    tcgetattr(*fd, &t);
    cfmakeraw(&t);
    tcsetattr(*fd, TCSANOW, &t);
    // tcflush(fd, TCIOFLUSH);

    return 0;
}

int Write(int file, char* data)
{
    int totalWritten = 0;
    while (totalWritten < strlen(data)*sizeof(char))
    {
        int written = write(file, data+totalWritten, strlen(data)-totalWritten);
        if (written < 0)
        {
            perror("Error while writing");
            return 1;
        }
        totalWritten += written;

        if (written == 0)
        {
            printf("Write timeout\n");
            return 2;
        }
    }

    return 0;
}

int Read(int file, char* buf, int size)
{
    int bytesRead = read(file, buf, size - 1);
    // printf("Reading with handle=%p\n", (void*)*file);

    if (bytesRead < 0) 
    {
        perror("Read error");
        return -1;
    }

    buf[bytesRead] = '\0';
    return bytesRead;
}

void Close(int file)
{
    close(file);
}