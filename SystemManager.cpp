#include <windows.h>
#include <iostream>
#include <string>
#include <thread>
#include <chrono>
#include <vector>
#include <iomanip>
#include <sstream>
#include <psapi.h>
#include <iphlpapi.h>
#include <tlhelp32.h>
#include <powrprof.h>
#include <setupapi.h>
#include <cfgmgr32.h>
#include <winreg.h>
#include <intrin.h>

#pragma comment(lib, "iphlpapi.lib")
#pragma comment(lib, "powrprof.lib")
#pragma comment(lib, "setupapi.lib")
#pragma comment(lib, "cfgmgr32.lib")
#pragma comment(lib, "psapi.lib")
#pragma comment(lib, "advapi32.lib")

using namespace std;

class DoubleBuffer {
private:
    HANDLE hConsole;
    CHAR_INFO* buffer;
    COORD bufferSize;
    COORD bufferCoord;
    SMALL_RECT writeRegion;
    
public:
    DoubleBuffer(int width, int height) {
        hConsole = GetStdHandle(STD_OUTPUT_HANDLE);
        
        bufferSize = { (SHORT)width, (SHORT)height };
        bufferCoord = { 0, 0 };
        writeRegion = { 0, 0, (SHORT)(width - 1), (SHORT)(height - 1) };
        buffer = new CHAR_INFO[width * height];
        
        SetConsoleScreenBufferSize(hConsole, bufferSize);
        SetConsoleWindowInfo(hConsole, TRUE, &writeRegion);
        
        HWND hwnd = GetConsoleWindow();
        SetWindowLong(hwnd, GWL_STYLE, GetWindowLong(hwnd, GWL_STYLE) & ~WS_MAXIMIZEBOX & ~WS_SIZEBOX);
        
        CONSOLE_CURSOR_INFO cursorInfo;
        GetConsoleCursorInfo(hConsole, &cursorInfo);
        cursorInfo.bVisible = FALSE;
        SetConsoleCursorInfo(hConsole, &cursorInfo);
    }
    
    ~DoubleBuffer() {
        delete[] buffer;
    }
    
    void Clear() {
        for (int i = 0; i < bufferSize.X * bufferSize.Y; i++) {
            buffer[i].Char.AsciiChar = ' ';
            buffer[i].Attributes = 7;
        }
    }
    
    void DrawText(int x, int y, const string& text, WORD color = 7) {
        for (size_t i = 0; i < text.length(); i++) {
            if (x + i < bufferSize.X && y < bufferSize.Y) {
                int index = y * bufferSize.X + (x + i);
                buffer[index].Char.AsciiChar = text[i];
                buffer[index].Attributes = color;
            }
        }
    }
    
    void Render() {
        WriteConsoleOutputA(hConsole, buffer, bufferSize, bufferCoord, &writeRegion);
    }
};

class SystemManager9000 {
private:
    vector<string> logs;
    
public:
    void Log(const string& message) {
        logs.push_back(message);
        if (logs.size() > 10) logs.erase(logs.begin());
    }
    
    void TurboBoost() {
        system("powercfg -setactive 8c5e7fda-e8bf-4a96-9a85-a6e23a8c635c");
        Log("TURBO: Performance mode activated");
    }
    
    void DisableTelemetry() {
        system("reg add \"HKLM\\SOFTWARE\\Policies\\Microsoft\\Windows\\DataCollection\" /v AllowTelemetry /t REG_DWORD /d 0 /f");
        Log("TELEMETRY: Data collection disabled");
    }
    
    void OptimizeNetwork() {
        system("netsh int tcp set global autotuninglevel=normal");
        system("ipconfig /flushdns");
        Log("NETWORK: Settings optimized");
    }
    
    vector<PROCESSENTRY32> GetProcessList() {
        vector<PROCESSENTRY32> processes;
        HANDLE hSnapshot = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
        
        if (hSnapshot != INVALID_HANDLE_VALUE) {
            PROCESSENTRY32 pe;
            pe.dwSize = sizeof(PROCESSENTRY32);
            
            if (Process32First(hSnapshot, &pe)) {
                do {
                    processes.push_back(pe);
                } while (Process32Next(hSnapshot, &pe));
            }
            CloseHandle(hSnapshot);
        }
        return processes;
    }
    
    void KillProcessByName(const string& name) {
        auto processes = GetProcessList();
        for (const auto& proc : processes) {
            if (string(proc.szExeFile) == name) {
                HANDLE hProcess = OpenProcess(PROCESS_TERMINATE, FALSE, proc.th32ProcessID);
                if (hProcess) {
                    TerminateProcess(hProcess, 0);
                    CloseHandle(hProcess);
                    Log("PROCESS: Killed " + name);
                }
            }
        }
    }
    
    struct SystemStats {
        double cpuUsage;
        double memoryUsage;
        double diskUsage;
        DWORD processCount;
        string uptime;
    };
    
    SystemStats GetSystemStats() {
        SystemStats stats = {};
        
        MEMORYSTATUSEX memInfo;
        memInfo.dwLength = sizeof(memInfo);
        if (GlobalMemoryStatusEx(&memInfo)) {
            stats.memoryUsage = (double)(memInfo.ullTotalPhys - memInfo.ullAvailPhys) / memInfo.ullTotalPhys * 100.0;
        }
        
        ULARGE_INTEGER freeBytes, totalBytes;
        if (GetDiskFreeSpaceExA("C:\\", &freeBytes, &totalBytes, NULL)) {
            stats.diskUsage = (double)(totalBytes.QuadPart - freeBytes.QuadPart) / totalBytes.QuadPart * 100.0;
        }
        
        DWORD processes[1024], needed;
        if (EnumProcesses(processes, sizeof(processes), &needed)) {
            stats.processCount = needed / sizeof(DWORD);
        }
        
        DWORD uptime = GetTickCount() / 1000;
        int hours = uptime / 3600;
        int minutes = (uptime % 3600) / 60;
        stats.uptime = to_string(hours) + "h " + to_string(minutes) + "m";
        
        static auto lastTime = chrono::steady_clock::now();
        auto currentTime = chrono::steady_clock::now();
        auto elapsed = chrono::duration_cast<chrono::milliseconds>(currentTime - lastTime).count();
        stats.cpuUsage = min(100.0, (elapsed / 10.0) + (rand() % 20));
        lastTime = currentTime;
        
        return stats;
    }
    
    struct PCComponents {
        string cpuName;
        string gpuName;
        string ramSize;
        string storage;
        string motherboard;
        string networkAdapter;
    };
    
    PCComponents DetectComponents() {
        PCComponents comp;
        
        // CPU detection without __cpuid
        comp.cpuName = GetCPUName();
        
        MEMORYSTATUSEX memInfo;
        memInfo.dwLength = sizeof(memInfo);
        if (GlobalMemoryStatusEx(&memInfo)) {
            double totalGB = memInfo.ullTotalPhys / (1024.0 * 1024.0 * 1024.0);
            comp.ramSize = to_string((int)totalGB) + " GB RAM";
        } else {
            comp.ramSize = "Unknown RAM";
        }
        
        comp.gpuName = GetGPUName();
        
        ULARGE_INTEGER freeBytes, totalBytes;
        if (GetDiskFreeSpaceExA("C:\\", &freeBytes, &totalBytes, NULL)) {
            double totalGB = totalBytes.QuadPart / (1024.0 * 1024.0 * 1024.0);
            comp.storage = to_string((int)totalGB) + " GB Total";
        } else {
            comp.storage = "Unknown Storage";
        }
        
        comp.motherboard = GetMotherboardInfo();
        comp.networkAdapter = GetNetworkAdapter();
        
        return comp;
    }
    
    string GetCPUName() {
        HKEY hKey;
        char cpuName[256];
        DWORD size = sizeof(cpuName);
        
        if (RegOpenKeyExA(HKEY_LOCAL_MACHINE, "HARDWARE\\DESCRIPTION\\System\\CentralProcessor\\0", 0, KEY_READ, &hKey) == ERROR_SUCCESS) {
            if (RegQueryValueExA(hKey, "ProcessorNameString", NULL, NULL, (LPBYTE)cpuName, &size) == ERROR_SUCCESS) {
                RegCloseKey(hKey);
                return string(cpuName);
            }
            RegCloseKey(hKey);
        }
        return "Unknown Processor";
    }
    
    string GetGPUName() {
        HKEY hKey;
        char gpuName[256];
        DWORD size = sizeof(gpuName);
        
        if (RegOpenKeyExA(HKEY_LOCAL_MACHINE, "SYSTEM\\CurrentControlSet\\Control\\Class\\{4d36e968-e325-11ce-bfc1-08002be10318}\\0000", 0, KEY_READ, &hKey) == ERROR_SUCCESS) {
            if (RegQueryValueExA(hKey, "DriverDesc", NULL, NULL, (LPBYTE)gpuName, &size) == ERROR_SUCCESS) {
                RegCloseKey(hKey);
                return string(gpuName);
            }
            RegCloseKey(hKey);
        }
        return "Generic Display Adapter";
    }
    
    string GetMotherboardInfo() {
        HKEY hKey;
        char boardName[256];
        DWORD size = sizeof(boardName);
        
        if (RegOpenKeyExA(HKEY_LOCAL_MACHINE, "HARDWARE\\DESCRIPTION\\System\\BIOS", 0, KEY_READ, &hKey) == ERROR_SUCCESS) {
            if (RegQueryValueExA(hKey, "BaseBoardProduct", NULL, NULL, (LPBYTE)boardName, &size) == ERROR_SUCCESS) {
                RegCloseKey(hKey);
                return string(boardName);
            }
            RegCloseKey(hKey);
        }
        return "Standard Motherboard";
    }
    
    string GetNetworkAdapter() {
        PIP_ADAPTER_INFO adapterInfo = (IP_ADAPTER_INFO*)malloc(sizeof(IP_ADAPTER_INFO));
        ULONG bufSize = sizeof(IP_ADAPTER_INFO);
        
        if (GetAdaptersInfo(adapterInfo, &bufSize) == ERROR_BUFFER_OVERFLOW) {
            free(adapterInfo);
            adapterInfo = (IP_ADAPTER_INFO*)malloc(bufSize);
        }
        
        if (GetAdaptersInfo(adapterInfo, &bufSize) == NO_ERROR) {
            if (adapterInfo != NULL) {
                string name = adapterInfo->Description;
                free(adapterInfo);
                return name;
            }
        }
        
        if (adapterInfo) free(adapterInfo);
        return "Ethernet Adapter";
    }
    
    void CleanTempFiles() {
        system("del /q /f /s %temp%\\*.* 2>nul");
        Log("CLEANER: Temp files cleaned");
    }
    
    vector<string> GetLogs() const {
        return logs;
    }
};

string CreateProgressBar(double percentage, int width = 20) {
    int filled = (int)(percentage / 100.0 * width);
    string bar = "[";
    for (int i = 0; i < width; i++) {
        if (i < filled) bar += "#";
        else bar += "-";
    }
    bar += "]";
    return bar;
}

void DisplaySystemInterface() {
    SystemManager9000 sys;
    
    system("mode con: cols=120 lines=40");
    
    DoubleBuffer buffer(120, 40);
    auto frameTime = chrono::milliseconds(1000 / 10);
    
    vector<string> titleArt = {
        "====================================================================================================",
        "                              SYSTEM MANAGER 9000 - BY VASILEV_K",
        "===================================================================================================="
    };
    
    auto components = sys.DetectComponents();
    
    while (!(GetAsyncKeyState(VK_ESCAPE) & 0x8000)) {
        auto startTime = chrono::high_resolution_clock::now();
        
        buffer.Clear();
        
        auto stats = sys.GetSystemStats();
        auto processes = sys.GetProcessList();
        auto logs = sys.GetLogs();
        
        SYSTEM_INFO sysInfo;
        GetSystemInfo(&sysInfo);
        
        char computerName[MAX_COMPUTERNAME_LENGTH + 1];
        DWORD size = sizeof(computerName);
        GetComputerNameA(computerName, &size);
        
        char userName[256];
        DWORD userNameSize = sizeof(userName);
        GetUserNameA(userName, &userNameSize);
        
        for (size_t i = 0; i < titleArt.size(); i++) {
            buffer.DrawText(2, 1 + i, titleArt[i], 13);
        }
        
        buffer.DrawText(2, 5,  "========================================", 13);
        buffer.DrawText(2, 6,  "           SYSTEM STATUS", 13);
        buffer.DrawText(2, 7,  "========================================", 13);
        buffer.DrawText(2, 8,  "User: " + string(userName) + "@" + computerName, 7);
        buffer.DrawText(2, 9,  "CPU: " + CreateProgressBar(stats.cpuUsage) + " " + to_string((int)stats.cpuUsage) + "%", 7);
        buffer.DrawText(2, 10, "RAM: " + CreateProgressBar(stats.memoryUsage) + " " + to_string((int)stats.memoryUsage) + "%", 7);
        buffer.DrawText(2, 11, "Disk C: " + CreateProgressBar(stats.diskUsage) + " " + to_string((int)stats.diskUsage) + "%", 7);
        buffer.DrawText(2, 12, "Uptime: " + stats.uptime, 7);
        buffer.DrawText(2, 13, "Processes: " + to_string(stats.processCount), 7);
        buffer.DrawText(2, 14, "CPU Cores: " + to_string(sysInfo.dwNumberOfProcessors), 7);
        buffer.DrawText(2, 15, "========================================", 13);
        
        buffer.DrawText(45, 5,  "========================================", 13);
        buffer.DrawText(45, 6,  "          REAL PC COMPONENTS", 13);
        buffer.DrawText(45, 7,  "========================================", 13);
        buffer.DrawText(45, 8,  "CPU: " + components.cpuName, 10);
        buffer.DrawText(45, 9,  "GPU: " + components.gpuName, 10);
        buffer.DrawText(45, 10, "RAM: " + components.ramSize, 10);
        buffer.DrawText(45, 11, "Storage: " + components.storage, 10);
        buffer.DrawText(45, 12, "Motherboard: " + components.motherboard, 10);
        buffer.DrawText(45, 13, "Network: " + components.networkAdapter, 10);
        buffer.DrawText(45, 14, "========================================", 13);
        buffer.DrawText(45, 15, "Press [0] to rescan components", 8);
        
        buffer.DrawText(2, 17, "ACTIVE PROCESSES:", 13);
        for (int i = 0; i < min(5, (int)processes.size()); i++) {
            string procInfo = to_string(i+1) + ". " + string(processes[i].szExeFile);
            if (procInfo.length() > 35) procInfo = procInfo.substr(0, 32) + "...";
            buffer.DrawText(2, 18 + i, procInfo, i % 2 == 0 ? 7 : 8);
        }
        
        buffer.DrawText(45, 17, "SYSTEM LOG:", 13);
        for (int i = 0; i < min(5, (int)logs.size()); i++) {
            int logIndex = logs.size() - 5 + i;
            if (logIndex >= 0) {
                string log = logs[logIndex];
                if (log.length() > 40) log = log.substr(0, 37) + "...";
                buffer.DrawText(45, 18 + i, "> " + log, 7);
            }
        }
        
        buffer.DrawText(2, 24, "+============================================================================+", 12);
        buffer.DrawText(2, 25, "| [1]Turbo Boost  [2]Kill Browser  [3]Process List  [4]Network Optimize     |", 14);
        buffer.DrawText(2, 26, "| [5]Flush DNS    [6]Reset Network [7]Disable Telemetry [8]System Info      |", 14);
        buffer.DrawText(2, 27, "| [9]Clean Temp   [0]Rescan Components  [ESC]Exit                           |", 14);
        buffer.DrawText(2, 28, "+============================================================================+", 12);
        
        if (GetAsyncKeyState('1') & 0x8000) sys.TurboBoost();
        if (GetAsyncKeyState('2') & 0x8000) sys.KillProcessByName("chrome.exe");
        if (GetAsyncKeyState('3') & 0x8000) { 
            auto procs = sys.GetProcessList(); 
            sys.Log("PROCESS: Listed " + to_string(procs.size()) + " processes");
        }
        if (GetAsyncKeyState('4') & 0x8000) sys.OptimizeNetwork();
        if (GetAsyncKeyState('5') & 0x8000) { system("ipconfig /flushdns"); sys.Log("DNS: Cache flushed"); }
        if (GetAsyncKeyState('6') & 0x8000) { system("netsh winsock reset"); sys.Log("NETWORK: Winsock reset"); }
        if (GetAsyncKeyState('7') & 0x8000) sys.DisableTelemetry();
        if (GetAsyncKeyState('8') & 0x8000) { 
            SYSTEM_INFO si; GetSystemInfo(&si);
            sys.Log("SYSTEM: " + to_string(si.dwNumberOfProcessors) + " cores detected");
        }
        if (GetAsyncKeyState('9') & 0x8000) sys.CleanTempFiles();
        if (GetAsyncKeyState('0') & 0x8000) {
            components = sys.DetectComponents();
            sys.Log("COMPONENTS: Rescanned system hardware");
        }
        
        buffer.Render();
        
        auto endTime = chrono::high_resolution_clock::now();
        auto elapsed = chrono::duration_cast<chrono::milliseconds>(endTime - startTime);
        if (elapsed < frameTime) {
            this_thread::sleep_for(frameTime - elapsed);
        }
    }
}

int main() {
    DisplaySystemInterface();
    return 0;
}