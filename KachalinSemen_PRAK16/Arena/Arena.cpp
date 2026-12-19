

#include <iostream>
#include <string>
#include <fstream>
#include <Windows.h>
#include <conio.h>

struct Boss {
    long long health = 2200000;
    int resist = 44;
    int damage = 73843;
    int specialDamage = 150000;
    int attackCooldown = 5;
    int specialCooldown = 10;
};
struct Player {
    int in_game = false;
    long long health = 1000000;
    int damage = 12000;
    int specialDamage = 30000;
    int attackCooldown = 2;
    int specialCooldown = 5;
    int defense = 20;
    int dodgeChance = 15;
    char name[64];
    int allDamage = 0;
};
struct PlayerHandles {
    HANDLE PlayerThreadHandleAttack;
    HANDLE PlayerThreadHandleSpecialAttack;
};
int AlivePlayer = 0;
PlayerHandles PlayerThreadHandle[10];
CRITICAL_SECTION cs;
CRITICAL_SECTION Bosscs;
Player ListPlayerInGame[10];
Boss boss = Boss();
HANDLE bossHandle;
HANDLE bossHandleSpecial;

HANDLE EventStart;
HANDLE EventEnd;
HANDLE EventEndAll;
HANDLE endallarena;
std::string win = "Матч не завершен";
bool ArenaRun = false;


void updatedata()
{
    std::ofstream file("players.bin", std::ios::binary);
    file.write(reinterpret_cast<const char*>(&boss), sizeof(Boss));
    file.write(reinterpret_cast<const char*>(&PlayerThreadHandle), sizeof(PlayerThreadHandle));
    std::string winns = "Результаты матча: " + win;
    file.write(reinterpret_cast<const char*>(&winns), sizeof(winns));
    file.close();
}


DWORD WINAPI PlayerFunction(LPVOID id)
{
    int its = (int)id;
    srand(GetCurrentThreadId());

    while (true)
    {
        Sleep(ListPlayerInGame[its].attackCooldown * 100);

        EnterCriticalSection(&cs);
        WaitForSingleObject(EventStart, INFINITE);

        if (ListPlayerInGame[its].health > 0)
        {
            int effectiveDamage = ListPlayerInGame[its].damage * (100 - boss.resist) / 100;
            boss.health -= effectiveDamage;
            ListPlayerInGame[its].allDamage += effectiveDamage;
            std::cout << ListPlayerInGame[its].name << " | " << "Время: " << std::to_string(GetTickCount64()) <<  " | " << "Нанес боссу базовый урон: " << std::to_string(effectiveDamage) << "\n";
        }
        Sleep(rand() % 1001);
        WaitForSingleObject(EventStart, INFINITE);
        LeaveCriticalSection(&cs);
        if (boss.health <= 0)
        {
            win = " Босс побежден! ";
            SetEvent(EventEnd);
            LeaveCriticalSection(&Bosscs);
            return 0;
        }
    }
    return 0;
}
DWORD WINAPI PlayerFunctionSpecial(LPVOID id)
{
    int its = (int)id;
    srand(GetCurrentThreadId());

    while (true)
    {
        Sleep(ListPlayerInGame[its].specialCooldown * 100);
        EnterCriticalSection(&cs);
        WaitForSingleObject(EventStart, INFINITE);
        if (ListPlayerInGame[its].health > 0)
        {
            int effectiveDamage = ListPlayerInGame[its].specialDamage * (100 - boss.resist) / 100;
            boss.health -= effectiveDamage;
            ListPlayerInGame[its].allDamage += effectiveDamage;
            std::cout << ListPlayerInGame[its].name << " | " << "Время: " << std::to_string(GetTickCount64()) << " | " << "Нанес боссу специальный урон: " << std::to_string(effectiveDamage) << "\n";

            
        }
        Sleep(rand() % 1001);
        WaitForSingleObject(EventStart, INFINITE);
        LeaveCriticalSection(&cs);
        if (boss.health <= 0)
        {
            win = " Босс побежден! ";
            SetEvent(EventEnd);
            LeaveCriticalSection(&Bosscs);
            return 0;
        }
    }
    return 0;
}
DWORD WINAPI BossFunction(LPVOID id)
{
    srand(GetCurrentThreadId());

    while (true)
    {
        Sleep(boss.attackCooldown * 100);
        EnterCriticalSection(&Bosscs);
        
        while (true)
        {
            WaitForSingleObject(EventStart, INFINITE);
            if (boss.health <= 0)
                SetEvent(EventEnd);
            int gg = rand() % AlivePlayer;
            if (ListPlayerInGame[gg].health <= 0)
                continue;
            if(rand() % 101 <= ListPlayerInGame[gg].dodgeChance)
                continue;
            int damage = boss.damage - (boss.damage * 0.01) * ListPlayerInGame[gg].defense;
            if (ListPlayerInGame[gg].health < damage)
            {
                ListPlayerInGame[gg].health = 0;
                std::cout  << "Boss | " << "Время: " << std::to_string(GetTickCount64()) << " | " << "Убил игрока " << ListPlayerInGame[gg].name << " : урон " << std::to_string(damage) << "\n";
            }
            else
            {
                ListPlayerInGame[gg].health -= damage;
                std::cout << "Boss | " << "Время: " << std::to_string(GetTickCount64()) << " | " << "Босс нанес урон " << ListPlayerInGame[gg].name << " : урон " << std::to_string(damage) << "\n";
            }

            bool k = false;
            for (int i = 0;i < AlivePlayer;i++)
            {
                if (ListPlayerInGame[i].health > 0)
                {
                    k = true;
                }
            }
           

            if (!k)
            {
                win = " Все игроки мертвы! ";
                SetEvent(EventEnd);
                LeaveCriticalSection(&Bosscs);
                return 0;
            }

            break;
        }

        Sleep(rand() % 1001);
        WaitForSingleObject(EventStart, INFINITE);
        LeaveCriticalSection(&Bosscs);
    }


    return 0;
}
DWORD WINAPI BossFunctionSpecial(LPVOID id)
{
    srand(GetCurrentThreadId());

    while (true)
    {
        Sleep(boss.specialCooldown * 100);

        EnterCriticalSection(&Bosscs);
        WaitForSingleObject(EventStart, INFINITE);


        if(boss.health <= 0)
            SetEvent(EventEnd);

        int gg = boss.specialDamage * (1 - 0.05 * (AlivePlayer - 1));
        if (AlivePlayer == 1)
            gg = boss.specialDamage;

        for (int i = 0;i < AlivePlayer;i++)
        {
            if (ListPlayerInGame[i].health <= 0)
                continue;
            if (rand() % 101 <= ListPlayerInGame[i].dodgeChance)
                continue;
            int damage = gg - (gg * 0.01) * ListPlayerInGame[i].defense;
            if (ListPlayerInGame[i].health < damage)
            {
                ListPlayerInGame[i].health = 0;
                std::cout << "Boss | " << "Время: " << std::to_string(GetTickCount64()) << " | " << "Убил игрока " << ListPlayerInGame[i].name << " : урон " << std::to_string(damage) << "\n";

            }
            else
            {
                ListPlayerInGame[i].health -= damage;
                std::cout << "Boss | " << "Время: " << std::to_string(GetTickCount64()) << " | " << "Нанес спец урон " << ListPlayerInGame[i].name << " : урон " << std::to_string(damage) << "\n";

            }
        }
        bool k = false;
        for (int i = 0;i < AlivePlayer;i++)
        {
            if (ListPlayerInGame[i].health > 0)
            {
                k = true;
            }
        }

        if (!k)
        {
            win = " Все игроки мертвы! ";
            SetEvent(EventEnd);
            LeaveCriticalSection(&Bosscs);
            return 0;
        }
        Sleep(rand() % 1001);
        WaitForSingleObject(EventStart, INFINITE);
        LeaveCriticalSection(&Bosscs);
    }


    return 0;
}
std::string PrintAllInfoMatch()
{
    std::string helo = "\n";
    int idss[3] = { -1,-1,-1 };
    for (int zi = 0;zi < 3;zi++)
    {
        if (zi >= AlivePlayer)
            break;
        std::string s;
        int max_damage = 0;
        
        for (int i = 0;i < AlivePlayer;i++)
        {
            bool br = false;
            for (int g = 0;g < 3;g++)
            {
                if (idss[g] == i)
                {
                    br = true;
                    break;
                }
            }
            if (br)
                continue;
            std::string name = ListPlayerInGame[i].name;
            if (ListPlayerInGame[i].allDamage > max_damage)
            {
                s = "\n" + std::to_string(zi + 1) + " | " + name + " | " + std::to_string(ListPlayerInGame[i].health) + " | Весь Урон: " + std::to_string(ListPlayerInGame[i].allDamage);
                max_damage = ListPlayerInGame[i].allDamage;
                idss[zi] = i;
            }
        }

        helo += s;
    }
    helo += "\n";
    helo += "Boss | " + std::to_string(boss.health);
    return helo;
}
DWORD WINAPI EndAllArena(LPVOID num)
{
    WaitForSingleObject(EventEnd, INFINITE);
    ResetEvent(EventEndAll);
    
    for (int i = 0;i < AlivePlayer;i++)
    {
        TerminateThread(PlayerThreadHandle[i].PlayerThreadHandleAttack, INFINITE);
        TerminateThread(PlayerThreadHandle[i].PlayerThreadHandleSpecialAttack, INFINITE);
    }
    TerminateThread(bossHandle, INFINITE);
    TerminateThread(bossHandleSpecial, INFINITE);

    std::cout << win << "\n";
    std::cout << PrintAllInfoMatch();
    _getch();
   
    ArenaRun = false;
   
    return 0;
}
int main()
{
    setlocale(LC_ALL, "Russian");
    InitializeCriticalSection(&cs);
    InitializeCriticalSection(&Bosscs);
    EventStart = CreateEvent(NULL,TRUE,FALSE,L"Local\\startarenaA");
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
    EventEndAll = CreateEvent(NULL, TRUE, TRUE, L"Local\\endallarenaA");
    if (EventEndAll == NULL)
    {
        std::cout << "Ошибка: " << GetLastError();
        _getch();
        return 0;
    }
    endallarena = CreateThread(0, NULL, EndAllArena, NULL, NULL, 0);
    if (endallarena == NULL)
    {
        std::cout << "Ошибка: " << GetLastError();
        _getch();
        return 0;
    }
    while (true)
    {
        WaitForSingleObject(EventStart, INFINITE);
        std::cout << "Количество игроков: ";
        std::cin >> AlivePlayer;
        if (AlivePlayer < 1 || AlivePlayer > 10)
        {
            std::cout << "\n!! от 1 до 10 !!";
            _getch();
            continue;
        }
        
        for (int i = 0;i < AlivePlayer;i++)
        {
            ListPlayerInGame[i] = Player();
            ListPlayerInGame[i].in_game = true;
            std::string g = "NewPlayer_" + std::to_string(i);
            strcpy_s(ListPlayerInGame[i].name, g.c_str());
            PlayerThreadHandle[i].PlayerThreadHandleAttack = CreateThread(0, NULL, PlayerFunction, (void*)i, NULL, 0);
            if (PlayerThreadHandle[i].PlayerThreadHandleAttack == NULL)
            {
                std::cout << "Ошибка: " << GetLastError();
                _getch();
            }
            PlayerThreadHandle[i].PlayerThreadHandleSpecialAttack = CreateThread(0, NULL, PlayerFunctionSpecial, (void*)i, NULL, 0);
            if (PlayerThreadHandle[i].PlayerThreadHandleSpecialAttack == NULL)
            {
                std::cout << "Ошибка: " << GetLastError();
                _getch();
            }
        }
        bossHandle = CreateThread(0, NULL, BossFunction, NULL, NULL, 0);
        if (bossHandle == NULL)
        {
            std::cout << "Ошибка: " << GetLastError();
            _getch();
        }
        bossHandleSpecial = CreateThread(0, NULL, BossFunctionSpecial, NULL, NULL, 0);
        if (bossHandleSpecial == NULL)
        {
            std::cout << "Ошибка: " << GetLastError();
            _getch();
        }

        ArenaRun = true;

        while (ArenaRun)
        {
            Sleep(1000);
        }
        break;

    }
    DeleteCriticalSection(&cs);
    DeleteCriticalSection(&Bosscs);

    for (int i = 0;i < AlivePlayer;i++)
    {
        CloseHandle(PlayerThreadHandle[i].PlayerThreadHandleAttack);
        CloseHandle(PlayerThreadHandle[i].PlayerThreadHandleSpecialAttack);
    }
    CloseHandle(bossHandle);
    CloseHandle(bossHandleSpecial);
    CloseHandle(EventStart);
    CloseHandle(endallarena);
    CloseHandle(EventEnd);
    CloseHandle(EventEndAll);
    return 0;
    
}


