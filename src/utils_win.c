#pragma once
#include <windows.h>
#include <stdio.h>
#include "utils.h"


int GetDevice(char* filepath, HANDLE* hSerial)
{
    if (hSerial == NULL)
    {
        printf("No handle to write into");
        return 1;
    }

    *hSerial = CreateFileA(
        filepath,
        GENERIC_READ | GENERIC_WRITE,
        0,
        NULL,
        OPEN_EXISTING, 
        0,
        NULL
    );
    // printf("Opened %s, handle=%p\n", filepath, (void*)*hSerial);

    if (*hSerial == INVALID_HANDLE_VALUE) {
        printf("Error opening COM port: %d\n", GetLastError());
        return 1;
    }

    DCB dcbSerialParams = { 0 };
    dcbSerialParams.DCBlength = sizeof(dcbSerialParams);
    GetCommState(*hSerial, &dcbSerialParams);

    dcbSerialParams.BaudRate = CBR_9600;   // 9600 baud
    dcbSerialParams.ByteSize = 8;          // 8 data bits
    dcbSerialParams.StopBits = ONESTOPBIT; // 1 stop bit
    dcbSerialParams.Parity   = NOPARITY;   // No parity
    SetCommState(*hSerial, &dcbSerialParams);

    COMMTIMEOUTS timeouts = { 0 };
    timeouts.ReadIntervalTimeout = 10;
    timeouts.ReadTotalTimeoutConstant = 5001;
    timeouts.ReadTotalTimeoutMultiplier = 1;
    SetCommTimeouts(*hSerial, &timeouts);

    return 0;
}

int Write(HANDLE* file, char* data)
{
    UINT totalWritten = 0;
    while (totalWritten < strlen(data)*sizeof(char))
    {
        DWORD written;
        if (!WriteFile(*file, data+totalWritten, strlen(data)-totalWritten, &written, NULL))
        {
            printf("Error writing to file: %d", GetLastError());
            return 1;
        }
        totalWritten += (UINT)written;

        if (written == 0)
        {
            printf("Write timeout\n");
            return 2;
        }
    }

    return 0;
}

int Read(HANDLE* file, char* buf, int size)
{
    DWORD bytesRead = 0;
    // printf("Reading with handle=%p\n", (void*)*file);

    if (!ReadFile(*file, buf, size - 1, &bytesRead, NULL)) {
        printf("Read error: %lu\n", GetLastError());
        return -1;
    }

    buf[bytesRead] = '\0';
    return (int)bytesRead;
}

void Close(HANDLE* file)
{
    CloseHandle(*file);
}