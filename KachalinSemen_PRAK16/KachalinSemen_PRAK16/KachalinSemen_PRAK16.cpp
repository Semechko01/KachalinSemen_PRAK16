
#include <iostream>
#include <string>
#include <fstream>
#include <Windows.h>
#include <conio.h>




HANDLE EventStart;
HANDLE EventEnd;
HANDLE EventEndAllThisPosibily;
HANDLE THREADHANDLE;
bool runarena = false;

DWORD WINAPI UPDATEARENASTATUS(LPVOID gg)
{
    while (true)
    {
        if (WaitForSingleObject(EventEndAllThisPosibily, 100) == WAIT_TIMEOUT)
        {
            SetEvent(EventEndAllThisPosibily);
            runarena = false;
            
        } 
    }
    return 0;
}

int main()
{
    setlocale(LC_ALL,"Russian");
    EventStart = CreateEvent(NULL, TRUE, FALSE, L"Local\\startarenaA");
    if (EventStart == NULL)
    {
        std::cout << "Ошибка: " << GetLastError();
        _getch();
        return 0;
    }
    EventEnd = CreateEvent(NULL, FALSE, FALSE, L"Local\\endarenaA");
    if (EventEnd == NULL)
    {
        std::cout << "Ошибка: " << GetLastError();
        _getch();
        return 0;
    }
    EventEndAllThisPosibily = CreateEvent(NULL, TRUE, TRUE, L"Local\\endallarenaA");
    if (EventEndAllThisPosibily == NULL)
    {
        std::cout << "Ошибка: " << GetLastError();
        _getch();
        return 0;
    }
    THREADHANDLE = CreateThread(0,NULL, UPDATEARENASTATUS,NULL,NULL,0);
    if (THREADHANDLE == NULL)
    {
        std::cout << "Ошибка: " << GetLastError();
        _getch();
        return 0;
    }
    while (true)
    {
        int otvet = 0;
        system("cls");
        std::cout << "--- Управление рейдом ---\n";
        std::cout << "1. Старт сражения\n";
        std::cout << "2. Пауза\n";
        std::cout << "3. Продолжение\n";
        std::cout << "(Любое другое число). Досрочное завершение сражения\n";
        std::cout << "Ваш выбор: \n";
        std::cin >> otvet;
        if (otvet == 1)
        {
            if (runarena)
            {
                continue;
            }
            if (WaitForSingleObject(EventStart, 200) == WAIT_TIMEOUT)
            {
                SetEvent(EventStart);
            }
            runarena = true;
            SetEvent(EventStart);
            STARTUPINFO si;
            PROCESS_INFORMATION app;

            ZeroMemory(&si, sizeof(STARTUPINFO));
            si.cb = sizeof(STARTUPINFO);
            wchar_t apptask[] = L"C:\\Users\\st310-04\\3D Objects\\KachalinSemen_PRAK16\\x64\\Debug\\Arena.exe";
            if (!CreateProcess(apptask, NULL, NULL, NULL, FALSE, CREATE_NEW_CONSOLE, NULL, NULL, &si, &app))
            {
                std::cout << "\nПроцесс не создался Ошибка:" << GetLastError();
                _getch();
                continue;
            }
            
        }
        else if (otvet == 2)
        {
            if (WaitForSingleObject(EventStart, 200) == WAIT_OBJECT_0)
            {
                ResetEvent(EventStart);
            }
            else
            {
                system("cls");
                std::cout << "Арена либо не запущенна либо уже на паузе";
                _getch();
            }
        }
        else if (otvet == 3)
        {
            if (WaitForSingleObject(EventStart, 200) == WAIT_TIMEOUT)
            {
                SetEvent(EventStart);
            }
            else
            {
                system("cls");
                std::cout << "Арена либо не запущенна либо уже идет";
                _getch();
            }
        }
        else
        {
            if (WaitForSingleObject(EventEnd, 200) == WAIT_TIMEOUT)
            {
                SetEvent(EventEnd);
                Sleep(2000);
                ResetEvent(EventEnd);
                if (WaitForSingleObject(EventStart, 200) == WAIT_OBJECT_0)
                {
                    ResetEvent(EventStart);
                }
            }
        }
    }
    CloseHandle(EventEndAllThisPosibily);
    CloseHandle(EventEnd);
    CloseHandle(EventStart);
    CloseHandle(THREADHANDLE);
    return 0;
}


