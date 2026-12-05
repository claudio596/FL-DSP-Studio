#include "app_state.hpp"
#include <filesystem>
#include <thread>
#include <cstdlib>

#ifdef _WIN32
#include <windows.h>
#include <shlobj.h>
#endif

namespace fs = std::filesystem;

#ifdef _WIN32
static int runSilentCmdW(const std::wstring& cmdline) {
    STARTUPINFOW si = {0};
    si.cb = sizeof(si);
    si.dwFlags = STARTF_USESHOWWINDOW;
    si.wShowWindow = SW_HIDE;

    PROCESS_INFORMATION pi = {0};
    std::wstring cmd = cmdline;
    if (!CreateProcessW(nullptr, &cmd[0], nullptr, nullptr, FALSE, CREATE_NO_WINDOW, nullptr, nullptr, &si, &pi)) {
        return -1;
    }
    WaitForSingleObject(pi.hProcess, INFINITE);
    DWORD code = 1;
    GetExitCodeProcess(pi.hProcess, &code);
    CloseHandle(pi.hProcess);
    CloseHandle(pi.hThread);
    return static_cast<int>(code);
}
#endif

bool checkDemucsAvailable() {
#ifdef _WIN32
    if (runSilentCmdW(L"cmd.exe /c where demucs >nul 2>&1") == 0) return true;
    wchar_t local_app[MAX_PATH] = {0};
    if (SUCCEEDED(SHGetFolderPathW(nullptr, CSIDL_LOCAL_APPDATA, nullptr, 0, local_app))) {
        fs::path py_demucs = fs::path(local_app) / L"Programs" / L"Python" / L"Python311" / L"Scripts" / L"demucs.exe";
        if (fs::exists(py_demucs)) return true;
    }
    return false;
#else
    return std::system("which demucs >/dev/null 2>&1") == 0;
#endif
}

void createWindowsDesktopShortcut() {
#ifdef _WIN32
    wchar_t exe_path[MAX_PATH] = {0};
    GetModuleFileNameW(nullptr, exe_path, MAX_PATH);
    fs::path dst_exe(exe_path);
    fs::path install_dir = dst_exe.parent_path();

    // Crea collegamento sul Desktop con nome pulito "FL-DSP Studio" (senza .exe) e icona
    std::wstring ps_cmd =
        L"powershell.exe -NoProfile -WindowStyle Hidden -Command \""
        L"$ws = New-Object -ComObject WScript.Shell; "
        L"$s = $ws.CreateShortcut([Environment]::GetFolderPath('Desktop') + '\\FL-DSP Studio.lnk'); "
        L"$s.TargetPath = '" + dst_exe.wstring() + L"'; "
        L"$s.WorkingDirectory = '" + install_dir.wstring() + L"'; "
        L"$s.IconLocation = '" + dst_exe.wstring() + L",0'; "
        L"$s.Save()\"";
    runSilentCmdW(ps_cmd);
#endif
}

void triggerInstallDemucsAI(AppState& state) {
    if (state.is_loading.load()) return;

    state.loading_message = "Installazione automatica Motore Demucs AI (~2 GB) in corso... Attendere...";
    state.is_loading.store(true);

    std::thread([&state]() {
#ifdef _WIN32
        if (runSilentCmdW(L"cmd.exe /c where python >nul 2>&1") != 0) {
            state.loading_message = "Installazione Python 3.11 in corso (1/2)...";
            runSilentCmdW(L"winget install --id Python.Python.3.11 -e --source winget --accept-package-agreements --accept-source-agreements");
        }
        state.loading_message = "Download e configurazione rete neurale Demucs AI (2/2)...";
        int res = runSilentCmdW(L"cmd.exe /c pip install demucs torchcodec soundfile");
        if (res != 0) {
            wchar_t local_app[MAX_PATH] = {0};
            SHGetFolderPathW(nullptr, CSIDL_LOCAL_APPDATA, nullptr, 0, local_app);
            std::wstring py_pip = L"\"" + std::wstring(local_app) + L"\\Programs\\Python\\Python311\\Scripts\\pip.exe\" install demucs torchcodec soundfile";
            res = runSilentCmdW(py_pip);
        }
        state.demucs_installed = (res == 0) || checkDemucsAvailable();
#else
        int res = std::system("pip install demucs torchcodec soundfile");
        state.demucs_installed = (res == 0) || checkDemucsAvailable();
#endif
        state.is_loading.store(false);
    }).detach();
}
