#include <fcntl.h>
#include <stdio.h>
#include <termios.h>
#include <unistd.h>
#include <stdlib.h>
#include <time.h>

#define LOG1_FREQUENCY 1
#define LOG2_FREQUENCY 10
#define LOG3_FREQUENCY 30
#define LINE_LEN 32 // магическое число, равное числу байт в одной строке. см. 92стр.
#define MAX_LINES 10

typedef struct Logger
{
    int len;
    float sum;
    FILE* file;
    int wait;
    time_t nextLog;
    int lines;
    int maxLines;
} Logger;

Logger logger; Logger hourLogger; Logger daysLogger;

__u_long find_ring_pos(FILE *f, __u_long cap)
{
    fseek(f, 0, SEEK_END);
    __u_long lines = (__u_long)ftell(f) / LINE_LEN; 
    if (lines < cap)
        return lines;

    time_t best = 0;
    __u_long best_i = 0;
    char line[LINE_LEN + 1];

    for (__u_long i = 0; i < cap; i++) {
        fseek(f, (long)(i * LINE_LEN), SEEK_SET);
        if (fread(line, 1, LINE_LEN, f) != LINE_LEN) break;
        line[LINE_LEN] = '\0';

        struct tm tm = {0};
        if (sscanf(line, "%2d-%2d-%4d %2d:%2d:%2d",
                   &tm.tm_mday, &tm.tm_mon, &tm.tm_year,
                   &tm.tm_hour, &tm.tm_min, &tm.tm_sec) != 6)
            continue;
        tm.tm_mon -= 1;
        tm.tm_year -= 1900;
        tm.tm_isdst = -1;

        time_t t = mktime(&tm);
        if (t > best) { best = t; best_i = i; }
    }
    return (best_i + 1) % cap;
}


int get_temp(char* line, float* temp)
{
    if (sscanf(line, "TEMP: %f", temp) != 1)
    {
        printf("Bad formatting \n");
        return 1;
    }
    return 0;
}

void get_current_time(char* buffer, int size) 
{
    time_t now = time(NULL);
    struct tm *t = localtime(&now);

    strftime(buffer, size, "%d-%m-%Y %H:%M:%S", t);
}

void Log(float temp, Logger* logger)
{
    char timestr[128];
    get_current_time(timestr, sizeof timestr);
    
    logger->sum += temp;
    logger->len++;
    if (time(NULL) >= logger->nextLog)
    {
        if (logger->lines > logger->maxLines)
        {
            fseek(logger->file, 0, SEEK_SET);
            logger->lines = 0;
        }

        fprintf(logger->file, "%-19s | %9.4f\n", timestr, logger->sum / logger->len);
        fflush(logger->file);

        logger->lines++;
        logger->len = 0; logger->sum = 0; logger->nextLog = time(NULL)+logger->wait;
    }
}

int main(int argc, char* argv[])
{
    logger = (Logger){.file=fopen("log.txt", "w+"), .wait=LOG1_FREQUENCY, .nextLog=time(NULL)+LOG1_FREQUENCY, .maxLines=MAX_LINES };
    hourLogger = (Logger){.file=fopen("log_hours.txt", "w+"), .wait=LOG2_FREQUENCY, .nextLog=time(NULL)+LOG2_FREQUENCY, .maxLines=MAX_LINES };
    daysLogger = (Logger){.file=fopen("log_days.txt", "w+"), .wait=LOG3_FREQUENCY, .nextLog=time(NULL)+LOG3_FREQUENCY, .maxLines=MAX_LINES };

    // fseek(logger.file, find_ring_pos(logger.file, logger.maxLines), SEEK_SET);
    // fseek(hourLogger.file, find_ring_pos(hourLogger.file, hourLogger.maxLines), SEEK_SET);
    // fseek(daysLogger.file, find_ring_pos(daysLogger.file, daysLogger.maxLines), SEEK_SET);

    if (argc != 2)
    {
        printf("Need a device file\n");
        return 0;
    }

    int fd = open(argv[1], O_RDONLY | O_NOCTTY);
    if (fd < 0)
    {
        perror("open");
        return 1;
    }
    struct termios t;
    tcgetattr(fd, &t);
    cfmakeraw(&t);
    tcsetattr(fd, TCSANOW, &t);
    // tcflush(fd, TCIOFLUSH);

    int len = 0;
    char str[128];
    while(1)
    {
        char buf[128];
        int n = read(fd, buf, sizeof buf);
        if (n == 0) continue;
        if (n < 0)
        {
            perror("read");
            return 1;
        }

        // printf("%s", buf);
        for(int i = 0; i < n; i++)
        {
            if (buf[i] == '\n')
            {
                str[len++] = '\0';
                printf("COM: %s\n", str);
                fflush(stdout);
                
                float temp;
                if (get_temp(str, &temp) == 0)
                {
                    Log(temp, &logger);
                    Log(temp, &hourLogger);
                    Log(temp, &daysLogger);
                }
                len = 0;
                continue;
            }

            str[len++] = buf[i];
        }
    }

    close(fd);
    fclose(logger.file); fclose(hourLogger.file); fclose(daysLogger.file);
    return 0;
}