#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <signal.h>
#include "utils.h"

#define SLEEP_TIME 1
#define START_TEMP 10.4

FILEDEVICE file;
int flag = 1;

void handle_int(int sigval)
{
    printf("bye bye\n");
    flag = 0;
}


int main(int argc, char* argv[])
{
    signal(SIGINT, &handle_int);
    float temp = START_TEMP; // starting temp
    if (argc != 2)
    {
        printf("Need an output file\n");
        fflush(stdout);
        return 0;
    }


    if (GetDevice(argv[1], &file))
        return GetLastError();

    while(flag)
    {
        float deviation = (float)rand() / RAND_MAX - 0.5;
        temp += deviation;

        char line[16];
        sprintf(line, "TEMP: %f\n", temp);
        Write(&file, line);

        #ifdef _WIN32
        Sleep(1000);
        #elif defined(__linux__)
        sleep(1);
        #endif
    }

    Close(&file);
    return 0;
}