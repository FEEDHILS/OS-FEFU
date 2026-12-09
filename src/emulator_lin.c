#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <signal.h>

#define SLEEP_TIME 1
#define START_TEMP 10.4
FILE* file;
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

    file = fopen(argv[1], "w+");
    if (!file)
    {
        perror("fopen");
        return 1;
    }

    while(flag){
        float deviation = (float)rand() / RAND_MAX - 0.5;
        temp += deviation;
        fprintf(file, "TEMP: %f\n", temp);
        fflush(file);
        sleep(SLEEP_TIME);
    }

    fclose(file);
    return 0;
}