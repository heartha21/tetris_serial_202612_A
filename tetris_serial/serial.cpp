#include<stdio.h>
#include <windows.h> 
#include <string.h>

#include"main.h"

#define _CRT_SECURE_NO_WARNINGS


static volatile BOOL g_running = TRUE;
HANDLE hSerial;
HANDLE hThread;


void serial_write(const char* data, int data_len)
{
    DWORD written = 0;

    WriteFile(hSerial, data, data_len, &written, NULL);
}


void serial_read(const char* read_data, int len)
{
    //printf("read_data = %s \n", read_data);

    //serial_read_func(read_data, len);

    if (read_data[0] == 'i')
    {
        //insert_line();
    }
}


DWORD WINAPI rx_thread(LPVOID param)
{
    HANDLE hSerial = (HANDLE)param;
    char buf[256];
    DWORD bytesRead = 0;

    while (g_running)
    {
        if (ReadFile(hSerial, buf, sizeof(buf) - 1, &bytesRead, NULL))
        {
            if (bytesRead > 0)
            {
                buf[bytesRead] = '\0';
                //printf("%s", buf);

                serial_read(buf, bytesRead);

                fflush(stdout);
            }
        }
        else
        {
            if (GetLastError() != ERROR_OPERATION_ABORTED)
            {
                break;
            }
        }

        Sleep(1);
    }
    return 0;
}

HANDLE open_serial(const wchar_t* portName, DWORD baudRate) {
    wchar_t fullPath[64];
    swprintf(fullPath, 64, L"\\\\.\\%s", portName);

    HANDLE hSerial = CreateFileW(fullPath, GENERIC_READ | GENERIC_WRITE, 0, NULL, OPEN_EXISTING, 0, NULL);
    if (hSerial == INVALID_HANDLE_VALUE)
    {
        return INVALID_HANDLE_VALUE;
    }

    DCB dcb = { 0 };
    dcb.DCBlength = sizeof(dcb);
    if (!GetCommState(hSerial, &dcb))
    {
        CloseHandle(hSerial);
        return INVALID_HANDLE_VALUE;
    }

    dcb.BaudRate = baudRate;
    dcb.ByteSize = 8;
    dcb.StopBits = ONESTOPBIT;
    dcb.Parity = NOPARITY;
    dcb.fDtrControl = DTR_CONTROL_ENABLE;
    dcb.fRtsControl = RTS_CONTROL_ENABLE;

    if (!SetCommState(hSerial, &dcb))
    {
        CloseHandle(hSerial);
        return INVALID_HANDLE_VALUE;
    }

    COMMTIMEOUTS timeouts = { 0 };
    timeouts.ReadIntervalTimeout = 1;
    timeouts.ReadTotalTimeoutConstant = 1;
    timeouts.ReadTotalTimeoutMultiplier = 1;
    timeouts.WriteTotalTimeoutConstant = 1;
    timeouts.WriteTotalTimeoutMultiplier = 1;

    //timeouts.ReadIntervalTimeout = 50;
    //timeouts.ReadTotalTimeoutConstant = 50;
    //timeouts.ReadTotalTimeoutMultiplier = 10;
    //timeouts.WriteTotalTimeoutConstant = 50;
    //timeouts.WriteTotalTimeoutMultiplier = 10;

    if (!SetCommTimeouts(hSerial, &timeouts))
    {
        CloseHandle(hSerial);
        return INVALID_HANDLE_VALUE;
    }

    //PurgeComm(hSerial, PURGE_RXCLEAR | PURGE_TXCLEAR);
    return hSerial;
}


void serial_func_init(const wchar_t* port)
{
    //const wchar_t* port = L"COM4";
    //DWORD baud = CBR_9600;
    DWORD baud = CBR_115200;

    hSerial = open_serial((wchar_t*)port, baud);
    if (hSerial == INVALID_HANDLE_VALUE)
    {
        printf("COM Port Open Error\n");
        return;
    }
    else
    {
        //printf("COM Port Open Succeeded !! \n");
    }

    //wprintf(L"%s (%lu bps)\n", port, baud);

    hThread = CreateThread(NULL, 0, rx_thread, hSerial, 0, NULL);
    if (!hThread)
    {
        CloseHandle(hSerial);
        return;
    }
}

void serial_func_close()
{
    g_running = FALSE;
    CancelIoEx(hSerial, NULL);
    WaitForSingleObject(hThread, 2000);
    CloseHandle(hThread);
    CloseHandle(hSerial);
}