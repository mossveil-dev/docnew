#include <windows.h>
#include <shlobj.h>
#include <iostream>
#include <string>
#include <filesystem>

namespace fs = std::filesystem;

std::wstring getInstallDir() {
    wchar_t* userProfile = nullptr;
    size_t len = 0;
    _wdupenv_s(&userProfile, &len, L"USERPROFILE");
    std::wstring dir = std::wstring(userProfile) + L"\\.docnew\\bin";
    free(userProfile);
    return dir;
}

bool addToUserPath(const std::wstring& newDir) {
    HKEY hKey;
    if (RegOpenKeyExW(HKEY_CURRENT_USER, L"Environment", 0, KEY_READ | KEY_WRITE, &hKey) != ERROR_SUCCESS) {
        return false;
    }

    wchar_t buffer[32767];
    DWORD bufferSize = sizeof(buffer);
    DWORD type = REG_EXPAND_SZ;
    std::wstring currentPath;

    if (RegQueryValueExW(hKey, L"Path", nullptr, &type, reinterpret_cast<BYTE*>(buffer), &bufferSize) == ERROR_SUCCESS) {
        currentPath = buffer;
    }

    if (currentPath.find(newDir) != std::wstring::npos) {
        RegCloseKey(hKey);
        return true; // already in PATH
    }

    std::wstring updatedPath = currentPath.empty() ? newDir : currentPath + L";" + newDir;

    LONG result = RegSetValueExW(
        hKey, L"Path", 0, REG_EXPAND_SZ,
        reinterpret_cast<const BYTE*>(updatedPath.c_str()),
        static_cast<DWORD>((updatedPath.size() + 1) * sizeof(wchar_t))
    );

    RegCloseKey(hKey);

    SendMessageTimeoutW(HWND_BROADCAST, WM_SETTINGCHANGE, 0,
                         reinterpret_cast<LPARAM>(L"Environment"),
                         SMTO_ABORTIFHUNG, 5000, nullptr);

    return result == ERROR_SUCCESS;
}

int main() {
    std::wcout << L"docnew-init\n";
    std::wcout << L"===========\n\n";

    wchar_t exePath[MAX_PATH];
    GetModuleFileNameW(nullptr, exePath, MAX_PATH);
    fs::path installerDir = fs::path(exePath).parent_path();
    fs::path sourceExe = installerDir / L"docnew.exe";

    if (!fs::exists(sourceExe)) {
        std::wcerr << L"Error: docnew.exe not found next to the installer.\n";
        std::wcerr << L"Make sure docnew-init.exe and docnew.exe are in the same folder.\n";
        std::wcout << L"\nPress Enter to exit...";
        std::wcin.get();
        return 1;
    }

    std::wstring installDir = getInstallDir();
    fs::create_directories(installDir);

    fs::path destExe = fs::path(installDir) / L"docnew.exe";
    try {
        fs::copy_file(sourceExe, destExe, fs::copy_options::overwrite_existing);
    } catch (const std::exception& e) {
        std::cerr << "Error copying file: " << e.what() << "\n";
        std::wcout << L"\nPress Enter to exit...";
        std::wcin.get();
        return 1;
    }

    std::wcout << L"Copied docnew.exe to " << installDir << L"\n";

    if (addToUserPath(installDir)) {
        std::wcout << L"Added to PATH successfully.\n";
    } else {
        std::wcerr << L"Warning: failed to update PATH automatically.\n";
        std::wcout << L"You can add this folder to PATH manually:\n  " << installDir << L"\n";
    }

    std::wcout << L"\ndocnew installed successfully!\n";
    std::wcout << L"Restart your terminal, then run 'docnew --help' to get started.\n";
    std::wcout << L"\nPress Enter to exit...";
    std::wcin.get();

    return 0;
}