#include <windows.h>
#include <iostream>
#include <cstdlib>
#include <ctime>
using namespace std;

const char *MAPPING_NAME = "Global\\MyCounterMappingCPP";
const char *SEM_NAME     = "Global\\MyCounterSemaphoreCPP";

int main(int argc, char** argv)
{
    if (argc < 2) {
        cout << "Usage: " << argv[0] << " run | clean\n";
        return 1;
    }

    if (strcmp(argv[1], "clean") == 0) {
        cout << "In Windows obiectele kernel sunt sterse automat cand nu mai sunt procese active.\n";
        cout << "Ne asiguram ca toate procesele run sunt inchise.\n";
        return 0;
    }

    // Crearea memoriei partajate
    HANDLE hMap = CreateFileMappingA(
        INVALID_HANDLE_VALUE,
        NULL,
        PAGE_READWRITE,
        0,
        sizeof(int),
        MAPPING_NAME
    );

    if (!hMap) {
        cout << "CreateFileMapping failed: " << GetLastError() << "\n";
        return 1;
    }

    int* pCounter = (int*)MapViewOfFile(
        hMap,
        FILE_MAP_ALL_ACCESS,
        0, 0,
        sizeof(int)
    );

    if (!pCounter) {
        cout << "MapViewOfFile failed: " << GetLastError() << "\n";
        CloseHandle(hMap);
        return 1;
    }

    // Crearea semaforului
    HANDLE hSem = CreateSemaphoreA(
        NULL,
        1,
        1,
        SEM_NAME
    );

    if (!hSem) {
        cout << "CreateSemaphore failed: " << GetLastError() << "\n";
        UnmapViewOfFile(pCounter);
        CloseHandle(hMap);
        return 1;
    }

    // Initializare
    WaitForSingleObject(hSem, INFINITE);
    if (*pCounter <= 0)
        *pCounter = 0;
    ReleaseSemaphore(hSem, 1, NULL);

    srand((unsigned)(time(NULL) ^ GetCurrentProcessId()));

    // Buclele procesului
    while (true) {
        WaitForSingleObject(hSem, INFINITE);

        int val = *pCounter;
        if (val >= 1000) {
            ReleaseSemaphore(hSem, 1, NULL);
            break;
        }

        int coin = (rand() % 2) + 1;
        int increments = 0;

        while (coin == 2 && val < 1000) {
            val++;
            *pCounter = val;
            increments++;

            cout << "[pid " << GetCurrentProcessId() << "] wrote " << val << " (inc=" << increments << ")\n";

            Sleep(1);
            coin = (rand() % 2) + 1;
        }

        ReleaseSemaphore(hSem, 1, NULL);

        if (val >= 1000)
            break;

        Sleep(5);
    }

    WaitForSingleObject(hSem, INFINITE);
    int final = *pCounter;
    ReleaseSemaphore(hSem, 1, NULL);

    cout << "[pid " << GetCurrentProcessId() << "] final counter = " << final << ", exiting.\n";

    UnmapViewOfFile(pCounter);
    CloseHandle(hMap);
    CloseHandle(hSem);

    return 0;
}
