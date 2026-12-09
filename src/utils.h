#define ulong unsigned long
#ifdef _WIN32
    #define FILEDEVICE HANDLE
#elif defined(__linux__)
    #define FILEDEVICE int
#endif

int GetDevice(char* filename, FILEDEVICE* out);
int Write(FILEDEVICE* file, char* data);
int Read(FILEDEVICE* file, char* buf, int size);
void Close(FILEDEVICE* file);