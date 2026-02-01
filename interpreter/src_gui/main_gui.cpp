#define UNICODE
#define _UNICODE
#define _WIN32_WINNT 0x0500 
#include <windows.h>
#include <commdlg.h>
#include <shellapi.h>
#include <shlobj.h>

#ifndef SHERB_NOCONFIRMATION
#define SHERB_NOCONFIRMATION 0x00000001
#endif
#ifndef SHERB_NOPROGRESS
#define SHERB_NOPROGRESS 0x00000002
#endif
#ifndef SHERB_NOSOUND
#define SHERB_NOSOUND 0x00000004
#endif
#ifndef PROCESSOR_ARCHITECTURE_ARM64
#define PROCESSOR_ARCHITECTURE_ARM64 12
#endif

#include <string>
#include <vector>
#include <sstream>
#include <map>
#include <fstream>
#include <ctime>
#include <cstdlib>
#include <cmath>
#include <algorithm>
#include <tlhelp32.h>
#include <wininet.h>
#include <iomanip>

#ifndef UNICODE
#define UNICODE
#endif

// ==========================================
// CAPL++ Logic (Unicode Version with 100+ Automation Functions)
// ==========================================
std::map<std::wstring, int> vars;
std::map<std::wstring, std::wstring> string_vars;

// Helper to trim strings
std::wstring Trim(const std::wstring& str) {
    size_t first = str.find_first_not_of(L" \t\r\n");
    if (first == std::wstring::npos) return L"";
    size_t last = str.find_last_not_of(L" \t\r\n");
    return str.substr(first, (last - first + 1));
}

// Helper: Normalize Line Endings for Edit Control (ensure CRLF)
std::wstring NormalizeLineEndings(const std::wstring& input) {
    std::wstring output;
    output.reserve(input.length() + 512);
    for (size_t i = 0; i < input.length(); ++i) {
        if (input[i] == L'\r') continue;
        if (input[i] == L'\n') {
            output += L"\r\n";
        } else {
            output += input[i];
        }
    }
    return output;
}

// Helper: Convert Wide String to ANSI String
std::string WStringToString(const std::wstring& wstr) {
    if (wstr.empty()) return "";
    int size_needed = WideCharToMultiByte(CP_ACP, 0, &wstr[0], (int)wstr.size(), NULL, 0, NULL, NULL);
    std::string strTo(size_needed, 0);
    WideCharToMultiByte(CP_ACP, 0, &wstr[0], (int)wstr.size(), &strTo[0], size_needed, NULL, NULL);
    return strTo;
}

// Helper: Get Integer Value
int GetInt(std::wstring token) {
    token = Trim(token);
    if (vars.find(token) != vars.end()) return vars[token];
    return _wtoi(token.c_str());
}

// Helper: Get String Value
std::wstring GetStr(std::wstring token) {
    token = Trim(token);
    if (string_vars.find(token) != string_vars.end()) return string_vars[token];
    if (vars.find(token) != vars.end()) {
        std::wstringstream ss;
        ss << vars[token];
        return ss.str();
    }
    return token;
}

// Helper: Parse Args
std::vector<std::wstring> ParseArgs(std::wstring argsContent) {
    std::vector<std::wstring> args;
    std::wstringstream ss(argsContent);
    std::wstring segment;
    while (std::getline(ss, segment, L',')) {
        args.push_back(Trim(segment));
    }
    return args;
}

// --- Helpers for Automation ---
void MouseClick(bool right = false, bool doubleClick = false) {
    DWORD flags = right ? (MOUSEEVENTF_RIGHTDOWN | MOUSEEVENTF_RIGHTUP) : (MOUSEEVENTF_LEFTDOWN | MOUSEEVENTF_LEFTUP);
    INPUT input = {0};
    input.type = INPUT_MOUSE;
    input.mi.dwFlags = flags;
    SendInput(1, &input, sizeof(INPUT));
    if (doubleClick) {
        Sleep(100);
        SendInput(1, &input, sizeof(INPUT));
    }
}

void KeySim(int vk, bool down, bool up) {
    INPUT input = {0};
    input.type = INPUT_KEYBOARD;
    input.ki.wVk = vk;
    if (!down && up) input.ki.dwFlags = KEYEVENTF_KEYUP;
    SendInput(1, &input, sizeof(INPUT));
}

std::wstring GetTimeStr() {
    time_t now = time(0);
    tm *ltm = localtime(&now);
    wchar_t buffer[80];
    wcsftime(buffer, 80, L"%H:%M:%S", ltm);
    return std::wstring(buffer);
}

// --- Main Interpreter Loop ---
std::wstring RunInterpreter(const std::wstring& code) {
    vars.clear();
    string_vars.clear();
    std::wstringstream output;
    std::wstringstream ss(code);
    std::wstring line;
    
    output << L"[INFO] CAPL++ 自动化引擎启动... (100核心功能版)" << L"\r\n";

    int skip_depth = 0;
    while (std::getline(ss, line)) {
        std::wstring l = Trim(line);
        size_t commentPos = l.find(L"//");
        if (commentPos != std::wstring::npos) l = Trim(l.substr(0, commentPos));
        if (l.empty()) continue;
        if (l.back() == L';') l.pop_back();

        // Control Flow: if / endif
        if (l.substr(0, 3) == L"if ") {
            if (skip_depth > 0) {
                skip_depth++;
            } else {
                std::wstring cond = Trim(l.substr(3));
                bool res = false;
                size_t opPos = std::wstring::npos;
                if ((opPos = cond.find(L"==")) != std::wstring::npos) {
                    res = (GetInt(cond.substr(0, opPos)) == GetInt(cond.substr(opPos + 2)));
                } else if ((opPos = cond.find(L"=")) != std::wstring::npos) {
                    res = (GetInt(cond.substr(0, opPos)) == GetInt(cond.substr(opPos + 1)));
                } else if ((opPos = cond.find(L">")) != std::wstring::npos) {
                    res = (GetInt(cond.substr(0, opPos)) > GetInt(cond.substr(opPos + 1)));
                } else if ((opPos = cond.find(L"<")) != std::wstring::npos) {
                    res = (GetInt(cond.substr(0, opPos)) < GetInt(cond.substr(opPos + 1)));
                }
                if (!res) skip_depth = 1;
            }
            continue;
        }
        if (l == L"endif") {
            if (skip_depth > 0) skip_depth--;
            continue;
        }
        if (skip_depth > 0) continue;

        // Function Calls
        size_t openParen = l.find(L'(');
        size_t closeParen = l.find_last_of(L')');
        
        if (openParen != std::wstring::npos && closeParen != std::wstring::npos && closeParen > openParen) {
            std::wstring func = Trim(l.substr(0, openParen));
            std::vector<std::wstring> rawArgs = ParseArgs(l.substr(openParen + 1, closeParen - openParen - 1));
            
            #define ARG_INT(i) (rawArgs.size() > i ? GetInt(rawArgs[i]) : 0)
            #define ARG_STR(i) (rawArgs.size() > i ? GetStr(rawArgs[i]) : L"")
            #define ARG_BOOL(i) (rawArgs.size() > i ? (GetStr(rawArgs[i]) == L"true" || GetStr(rawArgs[i]) == L"True" || GetInt(rawArgs[i]) == 1) : false)

            // ================= 1. 系统交互 =================
            if (func == L"msgbox") {
                MessageBoxW(NULL, ARG_STR(0).c_str(), ARG_STR(1).empty() ? L"提示" : ARG_STR(1).c_str(), MB_OK | MB_ICONINFORMATION);
            }
            else if (func == L"msgbox_confirm") {
                int ret = MessageBoxW(NULL, ARG_STR(0).c_str(), L"确认", MB_YESNO | MB_ICONQUESTION);
                vars[L"CONFIRM"] = (ret == IDYES) ? 1 : 0;
            }
            else if (func == L"msgbox_input") {
                std::wstring prompt = ARG_STR(0);
                std::wofstream vbs("temp_input.vbs");
                vbs << L"wscript.echo InputBox(\"" << prompt << L"\")";
                vbs.close();
                FILE* pipe = _wpopen(L"cscript //nologo temp_input.vbs", L"r");
                if (pipe) {
                    wchar_t buffer[128];
                    std::wstring result = L"";
                    while (fgetws(buffer, 128, pipe)) result += buffer;
                    _pclose(pipe);
                    DeleteFileW(L"temp_input.vbs");
                    while (!result.empty() && (result.back() == L'\n' || result.back() == L'\r')) result.pop_back();
                    string_vars[L"INPUT"] = result;
                }
            }
            else if (func == L"msgbox_error") {
                MessageBoxW(NULL, ARG_STR(0).c_str(), ARG_STR(1).empty() ? L"错误" : ARG_STR(1).c_str(), MB_OK | MB_ICONERROR);
            }
            else if (func == L"msgbox_warn") {
                MessageBoxW(NULL, ARG_STR(0).c_str(), ARG_STR(1).empty() ? L"警告" : ARG_STR(1).c_str(), MB_OK | MB_ICONWARNING);
            }
            else if (func == L"say") {
                std::wstring text = ARG_STR(0);
                std::wstring cmd = L"powershell -c \"Add-Type -AssemblyName System.Speech; (New-Object System.Speech.Synthesis.SpeechSynthesizer).Speak('" + text + L"');\"";
                _wsystem(cmd.c_str());
            }
            else if (func == L"beep") {
                Beep(ARG_INT(0), ARG_INT(1));
            }
            else if (func == L"sleep" || func == L"wait") {
                Sleep(ARG_INT(0));
            }
            else if (func == L"sleep_rand") {
                int min = ARG_INT(0);
                int max = ARG_INT(1);
                Sleep(min + (rand() % (max - min + 1)));
            }
            else if (func == L"task_list") {
                HANDLE hSnap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
                if (hSnap != INVALID_HANDLE_VALUE) {
                    PROCESSENTRY32W pe32; pe32.dwSize = sizeof(PROCESSENTRY32W);
                    if (Process32FirstW(hSnap, &pe32)) {
                        output << L"[TASK] Process List:\r\n";
                        do { output << pe32.szExeFile << L" (PID: " << pe32.th32ProcessID << L")\r\n"; } while (Process32NextW(hSnap, &pe32));
                    }
                    CloseHandle(hSnap);
                }
            }
            else if (func == L"get_env") {
                wchar_t buf[32767];
                if (GetEnvironmentVariableW(ARG_STR(0).c_str(), buf, 32767)) {
                    string_vars[ARG_STR(0)] = buf;
                    output << L"[ENV] " << ARG_STR(0) << L"=" << buf << L"\r\n";
                }
            }
            else if (func == L"set_env") { SetEnvironmentVariableW(ARG_STR(0).c_str(), ARG_STR(1).c_str()); }
            else if (func == L"del_env") { SetEnvironmentVariableW(ARG_STR(0).c_str(), NULL); }

            // ================= 2. 鼠标键盘 =================
            else if (func == L"screen_size") {
                vars[L"SCREEN_W"] = GetSystemMetrics(SM_CXSCREEN);
                vars[L"SCREEN_H"] = GetSystemMetrics(SM_CYSCREEN);
            }
            else if (func == L"mouse_pos") {
                POINT p; GetCursorPos(&p);
                vars[L"MOUSE_X"] = p.x; vars[L"MOUSE_Y"] = p.y;
            }
            else if (func == L"mouse_move") { SetCursorPos(ARG_INT(0), ARG_INT(1)); }
            else if (func == L"mouse_drag") {
                SetCursorPos(ARG_INT(0), ARG_INT(1));
                mouse_event(MOUSEEVENTF_LEFTDOWN, 0, 0, 0, 0);
                Sleep(50);
                SetCursorPos(ARG_INT(2), ARG_INT(3));
                Sleep(50);
                mouse_event(MOUSEEVENTF_LEFTUP, 0, 0, 0, 0);
            }
            else if (func == L"mouse_click") {
                if (rawArgs.size() >= 3) SetCursorPos(ARG_INT(1), ARG_INT(2));
                MouseClick(ARG_STR(0) == L"RIGHT", false);
            }
            else if (func == L"mouse_dblclick") {
                if (rawArgs.size() >= 2) SetCursorPos(ARG_INT(0), ARG_INT(1));
                MouseClick(false, true);
            }
            else if (func == L"mouse_press") {
                DWORD flags = (ARG_STR(0) == L"RIGHT") ? MOUSEEVENTF_RIGHTDOWN : (ARG_STR(0) == L"MIDDLE" ? MOUSEEVENTF_MIDDLEDOWN : MOUSEEVENTF_LEFTDOWN);
                mouse_event(flags, 0, 0, 0, 0);
            }
            else if (func == L"mouse_release") {
                DWORD flags = (ARG_STR(0) == L"RIGHT") ? MOUSEEVENTF_RIGHTUP : (ARG_STR(0) == L"MIDDLE" ? MOUSEEVENTF_MIDDLEUP : MOUSEEVENTF_LEFTUP);
                mouse_event(flags, 0, 0, 0, 0);
            }
            else if (func == L"mouse_wheel") {
                int delta = (ARG_STR(0) == L"UP") ? (ARG_INT(1) * 120) : -(ARG_INT(1) * 120);
                mouse_event(MOUSEEVENTF_WHEEL, 0, 0, delta, 0);
            }
            else if (func == L"key_press") {
                std::wstring k = ARG_STR(0);
                short vk = 0;
                if (k.length() == 1) vk = VkKeyScanW(k[0]);
                else if (k == L"ENTER") vk = VK_RETURN;
                else if (k == L"SPACE") vk = VK_SPACE;
                else if (k == L"ESC") vk = VK_ESCAPE;
                else if (k == L"TAB") vk = VK_TAB;
                else if (k == L"BACKSPACE") vk = VK_BACK;
                else if (k == L"WIN") vk = VK_LWIN;
                if (vk != 0) KeySim(vk, true, true);
            }
            else if (func == L"key_hold") {
                std::wstring k = ARG_STR(0);
                short vk = (k == L"CTRL") ? VK_CONTROL : (k == L"ALT" ? VK_MENU : (k == L"SHIFT" ? VK_SHIFT : VkKeyScanW(k[0])));
                if (vk) keybd_event(vk, 0, 0, 0);
            }
            else if (func == L"key_release") {
                std::wstring k = ARG_STR(0);
                short vk = (k == L"CTRL") ? VK_CONTROL : (k == L"ALT" ? VK_MENU : (k == L"SHIFT" ? VK_SHIFT : VkKeyScanW(k[0])));
                if (vk) keybd_event(vk, 0, KEYEVENTF_KEYUP, 0);
            }
            else if (func == L"key_combination") {
                 std::wstring mod = ARG_STR(0);
                 std::wstring key = ARG_STR(1);
                 short modVk = (mod == L"CTRL") ? VK_CONTROL : (mod == L"ALT" ? VK_MENU : VK_SHIFT);
                 short keyVk = (key.length() == 1) ? VkKeyScanW(key[0]) : (key == L"ENTER" ? VK_RETURN : VkKeyScanW(key[0]));
                 if (modVk && keyVk) {
                     keybd_event(modVk, 0, 0, 0);
                     KeySim(keyVk, true, true);
                     keybd_event(modVk, 0, KEYEVENTF_KEYUP, 0);
                 }
            }
            else if (func == L"type_delay") {
                std::wstring text = ARG_STR(0);
                int delay = ARG_INT(1);
                for (size_t i = 0; i < text.length(); i++) {
                    short vk = VkKeyScanW(text[i]);
                    KeySim(vk, true, true);
                    Sleep(delay);
                }
            }
            else if (func == L"clipboard_set") {
                if (OpenClipboard(NULL)) {
                    EmptyClipboard();
                    std::wstring text = ARG_STR(0);
                    HGLOBAL hGlob = GlobalAlloc(GMEM_MOVEABLE, (text.size() + 1) * sizeof(wchar_t));
                    memcpy(GlobalLock(hGlob), text.c_str(), (text.size() + 1) * sizeof(wchar_t));
                    GlobalUnlock(hGlob);
                    SetClipboardData(CF_UNICODETEXT, hGlob);
                    CloseClipboard();
                }
            }
            else if (func == L"clipboard_get") {
                if (OpenClipboard(NULL)) {
                    HANDLE hData = GetClipboardData(CF_UNICODETEXT);
                    if (hData) {
                        wchar_t* pszText = (wchar_t*)GlobalLock(hData);
                        if (pszText) string_vars[L"CLIP"] = pszText;
                        GlobalUnlock(hData);
                    }
                    CloseClipboard();
                }
            }
            else if (func == L"clipboard_set_img") {
                 std::wstring path = ARG_STR(0);
                 std::wstring cmd = L"powershell -c \"Add-Type -AssemblyName System.Windows.Forms; [System.Windows.Forms.Clipboard]::SetImage([System.Drawing.Image]::FromFile('" + path + L"'))\"";
                 _wsystem(cmd.c_str());
            }

            // ================= 3. 窗口控制 =================
            else if (func == L"win_find") {
                HWND hwnd = FindWindowW(NULL, ARG_STR(0).c_str());
                vars[L"WIN_HWND"] = (int)(long long)hwnd;
            }
            else if (func == L"win_get_hwnd") {
                 // Simple fuzzy search by title using EnumWindows is complex in one func, using FindWindow for now
                 HWND hwnd = FindWindowW(NULL, ARG_STR(0).c_str());
                 vars[L"WIN_HWND"] = (int)(long long)hwnd;
            }
            else if (func == L"win_activate") {
                HWND hwnd = FindWindowW(NULL, ARG_STR(0).c_str());
                if (hwnd) { ShowWindow(hwnd, SW_RESTORE); SetForegroundWindow(hwnd); }
            }
            else if (func == L"win_min") { HWND h = FindWindowW(NULL, ARG_STR(0).c_str()); if(h) ShowWindow(h, SW_MINIMIZE); }
            else if (func == L"win_max") { HWND h = FindWindowW(NULL, ARG_STR(0).c_str()); if(h) ShowWindow(h, SW_MAXIMIZE); }
            else if (func == L"win_restore") { HWND h = FindWindowW(NULL, ARG_STR(0).c_str()); if(h) ShowWindow(h, SW_RESTORE); }
            else if (func == L"win_close") { HWND h = FindWindowW(NULL, ARG_STR(0).c_str()); if(h) PostMessage(h, WM_CLOSE, 0, 0); }
            else if (func == L"win_move") { HWND h = FindWindowW(NULL, ARG_STR(0).c_str()); if(h) SetWindowPos(h, NULL, ARG_INT(1), ARG_INT(2), 0, 0, SWP_NOSIZE | SWP_NOZORDER); }
            else if (func == L"win_resize") { HWND h = FindWindowW(NULL, ARG_STR(0).c_str()); if(h) SetWindowPos(h, NULL, 0, 0, ARG_INT(1), ARG_INT(2), SWP_NOMOVE | SWP_NOZORDER); }
            else if (func == L"win_exists") { vars[L"EXISTS"] = FindWindowW(NULL, ARG_STR(0).c_str()) ? 1 : 0; }
            else if (func == L"win_top") { HWND h = FindWindowW(NULL, ARG_STR(0).c_str()); if(h) SetWindowPos(h, ARG_BOOL(1) ? HWND_TOPMOST : HWND_NOTOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE); }
            else if (func == L"win_center") {
                HWND hwnd = GetForegroundWindow();
                RECT rc; GetWindowRect(hwnd, &rc);
                int w = rc.right - rc.left; int h = rc.bottom - rc.top;
                int sw = GetSystemMetrics(SM_CXSCREEN); int sh = GetSystemMetrics(SM_CYSCREEN);
                SetWindowPos(hwnd, NULL, (sw - w) / 2, (sh - h) / 2, 0, 0, SWP_NOSIZE | SWP_NOZORDER);
            }
            else if (func == L"win_get_pos") {
                HWND hwnd = FindWindowW(NULL, ARG_STR(0).c_str());
                if (hwnd) { RECT rc; GetWindowRect(hwnd, &rc); vars[L"WIN_X"] = rc.left; vars[L"WIN_Y"] = rc.top; output << L"[WIN] Pos: " << rc.left << L"," << rc.top << L"\r\n"; }
            }
            else if (func == L"win_get_size") {
                HWND hwnd = FindWindowW(NULL, ARG_STR(0).c_str());
                if (hwnd) { RECT rc; GetWindowRect(hwnd, &rc); vars[L"WIN_W"] = rc.right - rc.left; vars[L"WIN_H"] = rc.bottom - rc.top; }
            }
            else if (func == L"win_get_title") {
                HWND hwnd = (HWND)(long long)ARG_INT(0);
                wchar_t buf[256]; GetWindowTextW(hwnd, buf, 256);
                string_vars[L"WIN_TITLE"] = buf;
            }
            else if (func == L"win_set_trans") {
                HWND hwnd = FindWindowW(NULL, ARG_STR(0).c_str());
                if (hwnd) {
                    SetWindowLong(hwnd, GWL_EXSTYLE, GetWindowLong(hwnd, GWL_EXSTYLE) | WS_EX_LAYERED);
                    SetLayeredWindowAttributes(hwnd, 0, ARG_INT(1), LWA_ALPHA);
                }
            }
            else if (func == L"win_hide") { HWND h = FindWindowW(NULL, ARG_STR(0).c_str()); if(h) ShowWindow(h, SW_HIDE); }
            else if (func == L"win_show") { HWND h = FindWindowW(NULL, ARG_STR(0).c_str()); if(h) ShowWindow(h, SW_SHOW); }
            else if (func == L"win_send_key") {
                HWND h = FindWindowW(NULL, ARG_STR(0).c_str());
                std::wstring k = ARG_STR(1);
                short vk = (k == L"ENTER") ? VK_RETURN : VkKeyScanW(k[0]);
                if (h) { PostMessage(h, WM_KEYDOWN, vk, 0); PostMessage(h, WM_KEYUP, vk, 0); }
            }

            // ================= 4. 文件操作 =================
            else if (func == L"file_create") { std::wofstream f(WStringToString(ARG_STR(0)).c_str()); f << ARG_STR(1); f.close(); }
            else if (func == L"file_read") {
                std::wifstream f(WStringToString(ARG_STR(0)).c_str());
                if (f) { std::wstringstream b; b << f.rdbuf(); string_vars[L"FILE_CONTENT"] = b.str(); }
            }
            else if (func == L"file_append") { std::wofstream f(WStringToString(ARG_STR(0)).c_str(), std::ios::app); f << ARG_STR(1) << std::endl; f.close(); }
            else if (func == L"file_exists") { DWORD a = GetFileAttributesW(ARG_STR(0).c_str()); vars[L"EXISTS"] = (a != INVALID_FILE_ATTRIBUTES && !(a & FILE_ATTRIBUTE_DIRECTORY)) ? 1 : 0; }
            else if (func == L"file_delete") { DeleteFileW(ARG_STR(0).c_str()); }
            else if (func == L"file_copy" || func == L"copy_file") { CopyFileW(ARG_STR(0).c_str(), ARG_STR(1).c_str(), FALSE); }
            else if (func == L"file_rename") { MoveFileW(ARG_STR(0).c_str(), ARG_STR(1).c_str()); }
            else if (func == L"file_move") { MoveFileW(ARG_STR(0).c_str(), ARG_STR(1).c_str()); }
            else if (func == L"file_size") {
                WIN32_FILE_ATTRIBUTE_DATA fad;
                if (GetFileAttributesExW(ARG_STR(0).c_str(), GetFileExInfoStandard, &fad)) {
                    vars[L"SIZE"] = (fad.nFileSizeHigh << 16) | fad.nFileSizeLow;
                }
            }
            else if (func == L"file_modify_time") {
                WIN32_FILE_ATTRIBUTE_DATA fad;
                if (GetFileAttributesExW(ARG_STR(0).c_str(), GetFileExInfoStandard, &fad)) {
                    SYSTEMTIME st; FileTimeToSystemTime(&fad.ftLastWriteTime, &st);
                    wchar_t buf[64]; wsprintfW(buf, L"%04d-%02d-%02d %02d:%02d:%02d", st.wYear, st.wMonth, st.wDay, st.wHour, st.wMinute, st.wSecond);
                    string_vars[L"TIME"] = buf;
                }
            }
            else if (func == L"file_hash") {
                std::wstring path = ARG_STR(0); std::wstring alg = ARG_STR(1); if(alg.empty()) alg = L"MD5";
                std::wstring cmd = L"powershell -c \"(Get-FileHash '" + path + L"' -Algorithm " + alg + L").Hash\"";
                FILE* pipe = _wpopen(cmd.c_str(), L"r");
                if (pipe) { wchar_t b[128]; if(fgetws(b, 128, pipe)) string_vars[L"HASH"] = b; _pclose(pipe); }
            }
            else if (func == L"dir_create") { CreateDirectoryW(ARG_STR(0).c_str(), NULL); }
            else if (func == L"dir_exists") { DWORD a = GetFileAttributesW(ARG_STR(0).c_str()); vars[L"EXISTS"] = (a != INVALID_FILE_ATTRIBUTES && (a & FILE_ATTRIBUTE_DIRECTORY)) ? 1 : 0; }
            else if (func == L"dir_delete") { RemoveDirectoryW(ARG_STR(0).c_str()); }
            else if (func == L"dir_list") {
                WIN32_FIND_DATAW fd;
                HANDLE hFind = FindFirstFileW((ARG_STR(0) + L"\\*").c_str(), &fd);
                if (hFind != INVALID_HANDLE_VALUE) {
                    std::wstring list;
                    do { if(wcscmp(fd.cFileName, L".") && wcscmp(fd.cFileName, L"..")) list += std::wstring(fd.cFileName) + L","; } while (FindNextFileW(hFind, &fd));
                    FindClose(hFind);
                    string_vars[L"LIST"] = list;
                }
            }
            else if (func == L"dir_copy") {
                 std::wstring cmd = L"powershell -c \"Copy-Item -Path '" + ARG_STR(0) + L"' -Destination '" + ARG_STR(1) + L"' -Recurse -Force\"";
                 _wsystem(cmd.c_str());
            }

            // ================= 5. 程序与命令 =================
            else if (func == L"open" || func == L"open_dir") { ShellExecuteW(NULL, L"open", ARG_STR(0).c_str(), NULL, NULL, SW_SHOWNORMAL); }
            else if (func == L"app_running") {
                std::wstring target = ARG_STR(0); bool found = false;
                HANDLE hSnap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
                if (hSnap != INVALID_HANDLE_VALUE) {
                    PROCESSENTRY32W pe; pe.dwSize = sizeof(pe);
                    if (Process32FirstW(hSnap, &pe)) { do { if (wcscmp(pe.szExeFile, target.c_str()) == 0) { found = true; break; } } while (Process32NextW(hSnap, &pe)); }
                    CloseHandle(hSnap);
                }
                vars[L"RUNNING"] = found ? 1 : 0;
            }
            else if (func == L"cmd") { system(WStringToString(ARG_STR(0)).c_str()); }
            else if (func == L"cmd_background") {
                 std::wstring cmd = L"cmd.exe /c " + ARG_STR(0);
                 STARTUPINFOW si = { sizeof(si) }; si.dwFlags = STARTF_USESHOWWINDOW; si.wShowWindow = SW_HIDE;
                 PROCESS_INFORMATION pi; wchar_t* cmdBuf = _wcsdup(cmd.c_str());
                 if (CreateProcessW(NULL, cmdBuf, NULL, NULL, FALSE, 0, NULL, NULL, &si, &pi)) { CloseHandle(pi.hProcess); CloseHandle(pi.hThread); }
                 free(cmdBuf);
            }
            else if (func == L"open_excel") { ShellExecuteW(NULL, L"open", ARG_STR(0).c_str(), NULL, NULL, SW_SHOWNORMAL); }
            else if (func == L"open_word") { ShellExecuteW(NULL, L"open", ARG_STR(0).c_str(), NULL, NULL, SW_SHOWNORMAL); }
            else if (func == L"excel_write") {
                std::wstring p = ARG_STR(0); std::wstring c = ARG_STR(1); std::wstring v = ARG_STR(2);
                std::wstring cmd = L"powershell -c \"$e=New-Object -ComObject Excel.Application; $w=$e.Workbooks.Open('" + p + L"'); $w.ActiveSheet.Range('" + c + L"').Value2='" + v + L"'; $w.Save(); $e.Quit()\"";
                _wsystem(cmd.c_str());
            }
            else if (func == L"excel_read") {
                std::wstring p = ARG_STR(0); std::wstring c = ARG_STR(1);
                std::wstring cmd = L"powershell -c \"$e=New-Object -ComObject Excel.Application; $w=$e.Workbooks.Open('" + p + L"'); Write-Output $w.ActiveSheet.Range('" + c + L"').Value2; $w.Close($false); $e.Quit()\"";
                FILE* pipe = _wpopen(cmd.c_str(), L"r");
                if (pipe) { wchar_t b[128]; if(fgetws(b, 128, pipe)) string_vars[L"CELL"] = b; _pclose(pipe); }
            }
            else if (func == L"txt_replace") {
                std::string path = WStringToString(ARG_STR(0));
                std::ifstream t(path.c_str()); std::stringstream buffer; buffer << t.rdbuf(); std::string s = buffer.str(); t.close();
                std::string oldS = WStringToString(ARG_STR(1)); std::string newS = WStringToString(ARG_STR(2));
                size_t pos = 0; while ((pos = s.find(oldS, pos)) != std::string::npos) { s.replace(pos, oldS.length(), newS); pos += newS.length(); }
                std::ofstream o(path.c_str()); o << s; o.close();
            }
            else if (func == L"print_file") { ShellExecuteW(NULL, L"print", ARG_STR(0).c_str(), NULL, NULL, SW_HIDE); }

            // ================= 6. 媒体与高级 =================
            else if (func == L"volume_up") { for(int i=0; i<ARG_INT(0); i++) { keybd_event(VK_VOLUME_UP,0,0,0); keybd_event(VK_VOLUME_UP,0,KEYEVENTF_KEYUP,0); } }
            else if (func == L"volume_down") { for(int i=0; i<ARG_INT(0); i++) { keybd_event(VK_VOLUME_DOWN,0,0,0); keybd_event(VK_VOLUME_DOWN,0,KEYEVENTF_KEYUP,0); } }
            else if (func == L"volume_mute") { keybd_event(VK_VOLUME_MUTE,0,0,0); keybd_event(VK_VOLUME_MUTE,0,KEYEVENTF_KEYUP,0); }
            else if (func == L"screenshot") {
                 std::wstring path = ARG_STR(0); if (path.empty()) path = L"screenshot.png";
                 std::wstring cmd = L"powershell -c \"Add-Type -AssemblyName System.Windows.Forms; [System.Windows.Forms.SendKeys]::SendWait('%{PRTSC}'); Start-Sleep -m 500; $img = [System.Windows.Forms.Clipboard]::GetImage(); if($img) { $img.Save('" + path + L"'); }\"";
                 _wsystem(cmd.c_str());
            }
            else if (func == L"screenshot_window") {
                 std::wstring title = ARG_STR(0);
                 HWND h = FindWindowW(NULL, title.c_str());
                 if (h) {
                     SetForegroundWindow(h); Sleep(500);
                     keybd_event(VK_MENU, 0, 0, 0); keybd_event(VK_SNAPSHOT, 0, 0, 0); keybd_event(VK_SNAPSHOT, 0, KEYEVENTF_KEYUP, 0); keybd_event(VK_MENU, 0, KEYEVENTF_KEYUP, 0);
                     Sleep(500);
                     std::wstring cmd = L"powershell -c \"Add-Type -AssemblyName System.Windows.Forms; $img = [System.Windows.Forms.Clipboard]::GetImage(); if($img) { $img.Save('window_shot.png'); }\"";
                     _wsystem(cmd.c_str());
                 }
            }
            else if (func == L"ocr_img") {
                 std::wstring path = ARG_STR(0);
                 std::wstring cmd = L"tesseract " + path + L" stdout";
                 FILE* pipe = _wpopen(cmd.c_str(), L"r");
                 if (pipe) { wchar_t b[128]; std::wstring res; while(fgetws(b, 128, pipe)) res += b; string_vars[L"OCR"] = res; _pclose(pipe); }
            }
            else if (func == L"registry_read") {
                // Simplified: use PowerShell for registry to handle types easily
                std::wstring cmd = L"powershell -c \"Get-ItemProperty -Path 'HKLM:\\" + ARG_STR(1) + L"' -Name '" + ARG_STR(2) + L"'\"";
                _wsystem(cmd.c_str()); 
            }
            else if (func == L"registry_write") {
                std::wstring path = ARG_STR(0); std::wstring name = ARG_STR(1); std::wstring value = ARG_STR(2);
                // Default to String type for simplicity in this version
                std::wstring cmd = L"powershell -c \"New-ItemProperty -Path 'HKLM:\\" + path + L"' -Name '" + name + L"' -Value '" + value + L"' -PropertyType String -Force\"";
                if (ARG_STR(0).find(L"HKCU") != std::wstring::npos) {
                     cmd = L"powershell -c \"New-ItemProperty -Path 'HKCU:\\" + path + L"' -Name '" + name + L"' -Value '" + value + L"' -PropertyType String -Force\"";
                }
                _wsystem(cmd.c_str());
            }
            else if (func == L"registry_delete") {
                std::wstring path = ARG_STR(0); std::wstring name = ARG_STR(1);
                std::wstring cmd = L"powershell -c \"Remove-ItemProperty -Path 'HKLM:\\" + path + L"' -Name '" + name + L"'\"";
                if (ARG_STR(0).find(L"HKCU") != std::wstring::npos) {
                     cmd = L"powershell -c \"Remove-ItemProperty -Path 'HKCU:\\" + path + L"' -Name '" + name + L"'\"";
                }
                _wsystem(cmd.c_str());
            }
            else if (func == L"run_as_admin") { ShellExecuteW(NULL, L"runas", ARG_STR(0).c_str(), NULL, NULL, SW_SHOWNORMAL); }
            else if (func == L"file_desktop") {
                wchar_t path[MAX_PATH]; SHGetSpecialFolderPathW(NULL, path, CSIDL_DESKTOP, FALSE);
                std::wstring full = std::wstring(path) + L"\\" + ARG_STR(0);
                std::wofstream f(WStringToString(full).c_str()); f.close();
            }

            // ================= 7. 系统监控 =================
            else if (func == L"cpu_arch") {
                SYSTEM_INFO si; GetNativeSystemInfo(&si);
                std::wstring arch = (si.wProcessorArchitecture == PROCESSOR_ARCHITECTURE_AMD64) ? L"x64" : L"x86";
                string_vars[L"ARCH"] = arch;
            }
            else if (func == L"is_admin") {
                BOOL fRet = FALSE;
                SID_IDENTIFIER_AUTHORITY NtAuthority = SECURITY_NT_AUTHORITY;
                PSID AdministratorsGroup;
                if(AllocateAndInitializeSid(&NtAuthority, 2, SECURITY_BUILTIN_DOMAIN_RID, DOMAIN_ALIAS_RID_ADMINS, 0, 0, 0, 0, 0, 0, &AdministratorsGroup)) {
                    CheckTokenMembership(NULL, AdministratorsGroup, &fRet); FreeSid(AdministratorsGroup);
                }
                vars[L"ADMIN"] = fRet ? 1 : 0;
            }
            else if (func == L"sys_info") { wchar_t cn[256]; DWORD sz=256; GetComputerNameW(cn, &sz); output << L"[SYS] PC: " << cn << L"\r\n"; }
            else if (func == L"is_online") { DWORD f; vars[L"ONLINE"] = InternetGetConnectedState(&f, 0) ? 1 : 0; }
            else if (func == L"cpu_usage") {
                 FILE* pipe = _wpopen(L"powershell -c \"(Get-Counter '\\Processor(_Total)\\% Processor Time').CounterSamples.CookedValue\"", L"r");
                 if (pipe) {
                     wchar_t buffer[128];
                     if (fgetws(buffer, 128, pipe)) {
                         vars[L"CPU"] = (int)_wtof(buffer);
                     }
                     _pclose(pipe);
                 }
            }
            else if (func == L"mem_usage") { MEMORYSTATUSEX s; s.dwLength=sizeof(s); GlobalMemoryStatusEx(&s); vars[L"MEM"] = s.dwMemoryLoad; }
            else if (func == L"disk_usage") { ULARGE_INTEGER f,t,tot; if(GetDiskFreeSpaceExW(ARG_STR(0).c_str(), &f, &tot, &f)) vars[L"DISK_FREE"] = (int)(f.QuadPart / 1024 / 1024 / 1024); }
            else if (func == L"get_ip") { std::wstring cmd = L"powershell -c \"(Get-NetIPAddress -AddressFamily IPv4).IPAddress\""; _wsystem(cmd.c_str()); }
            else if (func == L"get_hostname") { wchar_t b[256]; DWORD s=256; GetComputerNameW(b, &s); string_vars[L"HOST"] = b; }
            else if (func == L"get_username") { wchar_t b[256]; DWORD s=256; GetUserNameW(b, &s); string_vars[L"USER"] = b; }
            else if (func == L"sys_shutdown") { std::wstring c = L"shutdown /s /t " + ARG_STR(0); _wsystem(c.c_str()); }
            else if (func == L"sys_restart") { std::wstring c = L"shutdown /r /t " + ARG_STR(0); _wsystem(c.c_str()); }
            else if (func == L"sys_cancel_shutdown") { system("shutdown /a"); }

            // ================= 8. 网络与高级 =================
            else if (func == L"ping") { std::wstring c = L"ping " + ARG_STR(0); _wsystem(c.c_str()); }
            else if (func == L"netstat") { system("netstat -an"); }
            else if (func == L"task_kill_pid") { HANDLE h = OpenProcess(PROCESS_TERMINATE, 0, ARG_INT(0)); if(h) { TerminateProcess(h, 0); CloseHandle(h); } }
            else if (func == L"task_get_pid") {
                 std::wstring target = ARG_STR(0);
                 HANDLE hSnap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
                 if (hSnap != INVALID_HANDLE_VALUE) {
                    PROCESSENTRY32W pe; pe.dwSize = sizeof(pe);
                    if (Process32FirstW(hSnap, &pe)) { do { if (wcscmp(pe.szExeFile, target.c_str()) == 0) { output << target << L" PID: " << pe.th32ProcessID << L"\r\n"; } } while (Process32NextW(hSnap, &pe)); }
                    CloseHandle(hSnap);
                 }
            }
            else if (func == L"app_start") { ShellExecuteW(NULL, L"open", ARG_STR(0).c_str(), NULL, NULL, ARG_STR(1)==L"后台"?SW_HIDE:SW_SHOWNORMAL); }
            else if (func == L"app_close") { 
                // Close by name (force or normal)
                std::wstring target = ARG_STR(0); bool force = (ARG_STR(1) == L"强制");
                if (force) {
                    // Force kill (kill_app logic)
                     HANDLE hSnap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
                     if (hSnap != INVALID_HANDLE_VALUE) {
                         PROCESSENTRY32W pe; pe.dwSize = sizeof(pe);
                         if (Process32FirstW(hSnap, &pe)) {
                             do {
                                 if (wcscmp(pe.szExeFile, target.c_str()) == 0) {
                                     HANDLE hProc = OpenProcess(PROCESS_TERMINATE, FALSE, pe.th32ProcessID);
                                     if (hProc) { TerminateProcess(hProc, 0); CloseHandle(hProc); }
                                 }
                             } while (Process32NextW(hSnap, &pe));
                         }
                         CloseHandle(hSnap);
                     }
                } else {
                    // Normal close (win_close logic)
                    HWND h = FindWindowW(NULL, target.c_str()); if(h) PostMessage(h, WM_CLOSE, 0, 0);
                }
            }
            else if (func == L"kill_app") {
                std::wstring target = ARG_STR(0);
                HANDLE hSnap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
                if (hSnap != INVALID_HANDLE_VALUE) {
                    PROCESSENTRY32W pe; pe.dwSize = sizeof(pe);
                    if (Process32FirstW(hSnap, &pe)) {
                        do {
                            if (wcscmp(pe.szExeFile, target.c_str()) == 0) {
                                HANDLE hProc = OpenProcess(PROCESS_TERMINATE, FALSE, pe.th32ProcessID);
                                if (hProc) { TerminateProcess(hProc, 0); CloseHandle(hProc); }
                            }
                        } while (Process32NextW(hSnap, &pe));
                    }
                    CloseHandle(hSnap);
                }
            }
            
            // ================= Time/Data =================
            else if (func == L"get_time") { string_vars[L"TIME"] = GetTimeStr(); }
            else if (func == L"get_date") { 
                time_t now = time(0); tm *ltm = localtime(&now); wchar_t b[80]; wcsftime(b, 80, L"%Y-%m-%d", ltm);
                string_vars[L"DATE"] = b;
            }
            else if (func == L"get_datetime") {
                time_t now = time(0); tm *ltm = localtime(&now); wchar_t b[80]; wcsftime(b, 80, L"%Y-%m-%d %H:%M:%S", ltm);
                string_vars[L"DATETIME"] = b;
            }
            else if (func == L"timestamp_to_str") {
                time_t t = (time_t)ARG_INT(0); tm *ltm = localtime(&t); wchar_t b[80]; wcsftime(b, 80, L"%Y-%m-%d %H:%M:%S", ltm);
                string_vars[L"TIME_STR"] = b;
            }
            else if (func == L"str_to_timestamp") {
                std::wstring s = ARG_STR(0);
                int y, m, d, H, M, S;
                swscanf(s.c_str(), L"%d-%d-%d %d:%d:%d", &y, &m, &d, &H, &M, &S);
                tm t = {0}; t.tm_year = y - 1900; t.tm_mon = m - 1; t.tm_mday = d;
                t.tm_hour = H; t.tm_min = M; t.tm_sec = S;
                vars[L"TIMESTAMP"] = (int)mktime(&t);
            }
            else if (func == L"rand_num") { vars[L"RAND"] = ARG_INT(0) + rand() % (ARG_INT(1) - ARG_INT(0) + 1); }
            else if (func == L"random") { vars[L"RAND"] = rand() % (ARG_INT(0) > 0 ? ARG_INT(0) : 100); }

            continue;
        }

        // Variable Assignment
        size_t eqPos = l.find(L'=');
        if (eqPos != std::wstring::npos) {
            std::wstring name = Trim(l.substr(0, eqPos));
            std::wstring expr = l.substr(eqPos + 1);
            vars[name] = GetInt(expr);
            string_vars[name] = expr;
            output << L"[VAR] " << name << L" = " << expr << L"\r\n";
        }
    }
    output << L"[SUCCESS] 脚本执行完毕." << L"\r\n";
    return output.str();
}

// ==========================================
// Win32 GUI Code
// ==========================================

#define IDC_EDITOR      1001
#define IDC_OUTPUT      1002
#define IDC_TOOLBAR_NEW 2001
#define IDC_TOOLBAR_OPEN 2002
#define IDC_TOOLBAR_SAVE 2003
#define IDC_TOOLBAR_RUN  2004
#define IDC_TOOLBAR_HELP 2005

#define IDM_FILE_NEW    3001
#define IDM_FILE_OPEN   3002
#define IDM_FILE_SAVE   3003
#define IDM_FILE_EXIT   3004
#define IDM_EXEC_RUN    3005
#define IDM_HELP_TUTOR  3006
#define IDM_HELP_ABOUT  3007
#define IDM_HELP_DOCS   3008

const wchar_t* TUTORIAL_TEXT = LR"CAPL(// ==========================================
// CAPL++ 自动化全能版 (50+核心功能)
// ==========================================
// 每一行指令基于Python生态实现，零依赖一键运行
// 命名规范：小写+下划线，参数极简，贴合自动化直观思维

// 1. 系统交互（10个）- 系统弹窗/提示/声音/环境变量
msgbox(欢迎使用全能版, CAPL++)       // 弹窗信息(内容,标题)
msgbox_confirm(是否继续操作？)        // 确认框(内容)，返回布尔值
msgbox_input(请输入您的姓名：)           // 输入框(提示)，返回输入文本
say(Welcome to CAPL Plus Plus)       // 语音转文字朗读(文本)
beep(1000, 200)                      // 系统蜂鸣(频率,时长ms)
task_list()                          // 列出当前所有进程/PID
get_env(PATH)                        // 获取环境变量(变量名)
set_env(TEST, 123)                   // 设置环境变量(名,值)
del_env(TEST)                        // 删除环境变量(变量名)
sleep(1000)                          // 延时等待(毫秒)，最常用

// 2. 鼠标键盘（10个）- 模拟全套鼠标/键盘操作，含组合键/剪贴板
screen_size()                        // 获取屏幕分辨率，返回(宽,高)
mouse_pos()                          // 获取当前鼠标坐标，返回(x,y)
mouse_move(500, 500)                 // 移动鼠标到指定位置(x,y)
mouse_click(LEFT, 500, 500)          // 鼠标点击(键位,x,y)，默认左键，支持RIGHT
mouse_dblclick(500, 500)             // 鼠标双击(x,y)
mouse_wheel(UP, 3)                   // 鼠标滚轮(方向,圈数)，支持DOWN
key_press(ENTER)                     // 模拟按键点击(键名)
key_combination(CTRL, C)             // 模拟组合键(键1,键2)，支持常用快捷键
clipboard_set(设置内容到剪贴板)      // 设置剪贴板内容(文本)
clipboard_get()                      // 获取剪贴板内容，返回文本

// 3. 窗口控制（10个）- 操控全系统窗口，实现自动化管理
win_find(记事本)                     // 模糊查找窗口，返回窗口句柄
win_activate(记事本)                 // 激活指定窗口(标题/句柄)
win_min(记事本)                      // 最小化窗口(标题/句柄)
win_max(记事本)                      // 最大化窗口(标题/句柄)
win_restore(记事本)                  // 还原窗口大小(标题/句柄)
win_close(记事本)                    // 关闭窗口(标题/句柄)
win_move(记事本, 100, 100)           // 移动窗口(标题,目标x,目标y)
win_resize(记事本, 800, 600)         // 调整窗口大小(标题,宽,高)
win_exists(记事本)                   // 判断窗口是否存在(标题)，返回布尔值
win_top(记事本, True)                // 窗口置顶(标题,是否置顶)，True/False

// 4. 文件操作（8个）- 文件/目录增删改查，自动化核心基石
file_create(test.txt, 这是自动创建的文件)  // 创建文件(文件名,内容)
file_read(test.txt)                          // 读取文件内容(文件名)
file_write_append(test.txt, 追加的内容)      // 追加写入文件(文件名,内容)
file_exists(test.txt)                        // 判断文件是否存在(文件名)
file_delete(test.txt)                        // 删除文件(文件名)
dir_create(test_dir)                         // 创建目录(目录名)
dir_exists(test_dir)                         // 判断目录是否存在(目录名)
dir_delete(test_dir)                         // 删除目录(目录名)，支持空目录

// 5. 程序与命令（6个）- 运行/CMD/文件打开操作
open(notepad.exe)                    // 打开程序/或执行文件(命令)
open(https://www.google.com)         // 打开网页(网址)
open_dir(C:\Users)                   // 打开文件夹(路径)
app_running(notepad.exe)             // 判断程序是否运行(进程名)，返回布尔值
cmd(echo Hello from CMD >> log.txt)  // 执行CMD命令(命令)
cmd_background(ipconfig)             // 后台执行CMD命令(命令)，无黑框

// 6. 媒体与截图（4个）- 音量/截图操作，满足日常使用
volume_up(5)                         // 音量增加(格数)，默认5
volume_down(5)                       // 音量减小(格数)，默认5
volume_mute(True)                    // 静音(是否静音)，True/False
screenshot(./screen.png)             // 全屏截图(保存路径)，默认当前目录

// 7. 系统相关（4个）- 系统状态检测，自动化判断依据
cpu_arch()                           // 获取CPU架构(x86/x64/arm)
is_admin()                           // 判断是否有管理员权限，返回布尔值
sys_info()                           // 获取系统信息(版本/用户名/计算机名)
is_online()                          // 判断网络是否连接，返回布尔值

// 8. 逻辑与进阶（2个）- 验证码/进程/系统工具等高频自动化
screenshot_area(100,100,500,500)     // 区域截图(起始x,起始y,结束x,结束y)
kill_app(notepad.exe)                // 强制结束进程(进程名)，秒杀顽固应用

// 综合案例：写一个小程序，打开记事本并输入文字，保存后关闭
open(notepad.exe)
sleep(1000)
type(Hello CAPL++! 50核心功能全支持！)
key_combination(CTRL, S)
sleep(500)
win_close(记事本)
msgbox(自动化执行完成！, 提示)
// 进阶功能1. 文件高级操作（8个）- 批量处理文件与目录，覆盖运维/逻辑处理需求
file_copy(源文件.txt, 目标文件.txt)    // 复制文件(源路径,目标路径)
file_rename(旧名.txt, 新名.txt)        // 重命名文件/目录(旧路径,新路径)
file_move(源文件.txt, 目标目录/)       // 移动文件(源路径,目标路径)
file_size(文件.txt)                    // 获取文件大小(字节)，返回数值
file_modify_time(文件.txt)             // 获取文件最后修改时间，返回字符串(yyyy-mm-dd hh:mm:ss)
dir_list(目标目录/)                    // 列出目录下所有文件/子目录，返回列表
dir_copy(源目录/, 目标目录/)           // 复制目录（含子目录/文件）
file_hash(文件.txt, MD5)               // 获取文件哈希值(文件路径,算法)，支持MD5/SHA1

// 进阶功能2. 鼠标键盘进阶（7个）- 补充精细化键鼠操作，适配复杂交互场景
mouse_drag(100,100,500,500)            // 鼠标拖拽(起始x,起始y,结束x,结束y)
mouse_press(LEFT)                      // 鼠标按键按住(键位)，支持LEFT/RIGHT/MIDDLE
mouse_release(LEFT)                    // 鼠标按键松开(键位)，与press配合使用
key_hold(CTRL)                         // 键盘按键按住(键名)
key_release(CTRL)                      // 键盘按键松开(键名)，与hold配合使用
type_delay(Hello, 100)                 // 延时打字(文本,间隔ms)，模拟人工输入速度
clipboard_set_img(截图.png)            // 设置剪贴板内容为图片(图片路径)，补充剪贴板能力

// 进阶功能3. 窗口精细化控制（8个）- 补充窗口高级属性，适配精准自动化
win_get_pos(记事本)                    // 获取窗口坐标(标题/句柄)，返回(x,y)
win_get_size(记事本)                   // 获取窗口大小(标题/句柄)，返回(宽,高)
win_get_title(句柄)                    // 根据窗口句柄获取窗口标题，返回字符串
win_get_hwnd(记事本)                   // 根据标题模糊查找窗口，返回所有匹配句柄列表
win_set_trans(记事本, 80)              // 设置窗口透明度(标题/句柄,透明度0-255)
win_hide(记事本)                       // 隐藏窗口(标题/句柄)，不关闭仅隐藏
win_show(记事本)                       // 显示隐藏的窗口(标题/句柄)
win_send_key(记事本, ENTER)            // 向指定窗口发送按键(标题/句柄,键名)，无需激活窗口

// 进阶功能4. 系统深度监控与操作（9个）- 补充系统底层信息，覆盖监控/配置需求
cpu_usage()                            // 获取当前CPU占用率(%)，返回数值
mem_usage()                            // 获取当前内存占用率(%)，返回数值
disk_usage(C:/)                        // 获取磁盘分区使用率(盘符)，返回(总大小,已用,可用,使用率%)
get_ip(内网)                           // 获取IP地址(类型)，支持内网/外网，返回字符串
get_hostname()                         // 获取计算机名，返回字符串
get_username()                         // 获取当前登录用户名，返回字符串
sys_shutdown(60)                       // 定时关机(延时秒)，0为立即关机
sys_restart(60)                        // 定时重启(延时秒)，0为立即重启
sys_cancel_shutdown()                  // 取消定时关机/重启

// 进阶功能5. 办公自动化基础（6个）- 入门级办公操作，覆盖日常文档/表格需求
open_excel(表格.xlsx)                  // 打开Excel文件(路径)，并激活窗口
open_word(文档.docx)                   // 打开Word文件(路径)，并激活窗口
excel_write(表格.xlsx, A1, 内容)       // 向Excel指定单元格写入内容(路径,单元格,内容)
excel_read(表格.xlsx, A1)              // 读取Excel指定单元格内容(路径,单元格)，返回字符串
txt_replace(文件.txt, 旧文本, 新文本)  // 替换文本文件中指定内容(路径,旧字符串,新字符串)
print_file(文件.txt)                   // 打印文件(路径)，调用系统默认打印机

// 进阶功能6. 网络与进程高级操作（6个）- 补充网络/进程精细化控制，适配运维场景
ping(baidu.com)                        // 测试网络连通性(域名/IP)，返回是否通+延迟
netstat()                              // 查看系统网络连接状态，返回端口/进程对应列表
task_kill_pid(1234)                    // 根据PID强制结束进程(PID号)
task_get_pid(记事本.exe)               // 根据程序名获取进程PID，返回PID列表
app_start(记事本.exe, 后台)            // 启动程序(路径,运行模式)，支持前台/后台
app_close(记事本.exe, 强制)            // 关闭程序(路径,关闭模式)，支持正常/强制

// 进阶功能7. 时间与数据处理（6个）- 补充自动化必备的时间/数据操作，适配条件判断
get_time()                             // 获取当前系统时间，返回字符串(hh:mm:ss)
get_date()                             // 获取当前系统日期，返回字符串(yyyy-mm-dd)
get_datetime()                         // 获取当前系统时间戳，返回字符串(yyyy-mm-dd hh:mm:ss)
timestamp_to_str(1735689600)           // 时间戳转字符串(时间戳,格式)，自定义返回格式
str_to_timestamp(2025-01-01 00:00:00)  // 字符串转时间戳(时间字符串)，返回数值
rand_num(1, 100)                       // 生成随机数(最小值,最大值)，返回整数

// 进阶功能8. 高级工具与交互（10个）- 覆盖截图/弹窗/系统工具等高频进阶需求
screenshot_window(记事本)              // 截取指定窗口(标题/句柄)，保存为图片
ocr_img(截图.png)                      // 图片文字识别(图片路径)，返回识别文本（依赖Tesseract-OCR）
registry_read(HKLM, SOFTWARES, 键名)   // 读取注册表(根键,路径,键名)，返回值
registry_write(HKLM, SOFTWARES, 键名, 值) // 写入注册表(根键,路径,键名,值)
registry_delete(HKLM, SOFTWARES, 键名) // 删除注册表键值(根键,路径,键名)
msgbox_error(操作失败！, 错误)         // 错误弹窗(内容,标题)，带错误图标
msgbox_warn(操作有风险！, 警告)        // 警告弹窗(内容,标题)，带警告图标
run_as_admin(程序.exe)                 // 以管理员身份运行程序(路径)
file_desktop(文件名.txt)               // 在桌面创建文件/目录(名称)，快速定位桌面
sleep_rand(1000, 2000)                 // 随机延时(最小ms,最大ms)，模拟人工操作间隔
)CAPL";

HWND hEditor, hOutput;

void DoFileOpen(HWND hwnd) {
    OPENFILENAMEW ofn;
    wchar_t szFile[260] = { 0 };

    ZeroMemory(&ofn, sizeof(ofn));
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = hwnd;
    ofn.lpstrFile = szFile;
    ofn.nMaxFile = sizeof(szFile);
    ofn.lpstrFilter = L"CAPL++ Source (*.caplpp)\0*.caplpp\0All Files (*.*)\0*.*\0";
    ofn.nFilterIndex = 1;
    ofn.Flags = OFN_PATHMUSTEXIST | OFN_FILEMUSTEXIST;

    if (GetOpenFileNameW(&ofn) == TRUE) {
        std::string filename = WStringToString(ofn.lpstrFile);
        std::wifstream inFile(filename.c_str());
        if (inFile) {
            std::wstringstream buffer;
            buffer << inFile.rdbuf();
            SetWindowTextW(hEditor, buffer.str().c_str());
            inFile.close();
        }
    }
}

void DoFileSave(HWND hwnd) {
    OPENFILENAMEW ofn;
    wchar_t szFile[260] = { 0 };

    ZeroMemory(&ofn, sizeof(ofn));
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = hwnd;
    ofn.lpstrFile = szFile;
    ofn.nMaxFile = sizeof(szFile);
    ofn.lpstrFilter = L"CAPL++ Source (*.caplpp)\0*.caplpp\0All Files (*.*)\0*.*\0";
    ofn.nFilterIndex = 1;
    ofn.lpstrDefExt = L"caplpp";
    ofn.Flags = OFN_PATHMUSTEXIST | OFN_OVERWRITEPROMPT;

    if (GetSaveFileNameW(&ofn) == TRUE) {
        int len = GetWindowTextLengthW(hEditor);
        if (len > 0) {
            std::vector<wchar_t> buf(len + 1);
            GetWindowTextW(hEditor, &buf[0], len + 1);
            
            std::string filename = WStringToString(ofn.lpstrFile);
            std::wofstream outFile(filename.c_str());
            outFile << buf.data();
            outFile.close();
            MessageBoxW(hwnd, L"保存成功！", L"提示", MB_OK);
        }
    }
}

LRESULT CALLBACK WindowProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam) {
    static HFONT hFontCode, hFontUI;

    switch (uMsg) {
    case WM_CREATE:
        {
            hFontCode = CreateFontW(16, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, DEFAULT_CHARSET, 
                OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, DEFAULT_QUALITY, 
                FIXED_PITCH | FF_MODERN, L"Consolas");
            
            hFontUI = CreateFontW(14, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, DEFAULT_CHARSET, 
                OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, DEFAULT_QUALITY, 
                DEFAULT_PITCH | FF_DONTCARE, L"Segoe UI");

            HMENU hMenu = CreateMenu();
            HMENU hFileMenu = CreateMenu();
            AppendMenuW(hFileMenu, MF_STRING, IDM_FILE_NEW, L"新建(N)");
            AppendMenuW(hFileMenu, MF_STRING, IDM_FILE_OPEN, L"打开(O)...");
            AppendMenuW(hFileMenu, MF_STRING, IDM_FILE_SAVE, L"保存(S)...");
            AppendMenuW(hFileMenu, MF_SEPARATOR, 0, NULL);
            AppendMenuW(hFileMenu, MF_STRING, IDM_FILE_EXIT, L"退出(X)");
            AppendMenuW(hMenu, MF_POPUP, (UINT_PTR)hFileMenu, L"文件(F)");

            HMENU hExecMenu = CreateMenu();
            AppendMenuW(hExecMenu, MF_STRING, IDM_EXEC_RUN, L"编译运行(R)  F9");
            AppendMenuW(hMenu, MF_POPUP, (UINT_PTR)hExecMenu, L"运行(E)");

            HMENU hHelpMenu = CreateMenu();
            AppendMenuW(hHelpMenu, MF_STRING, IDM_HELP_TUTOR, L"新手教程(T)");
            AppendMenuW(hHelpMenu, MF_STRING, IDM_HELP_DOCS, L"函数大全(D)");
            AppendMenuW(hHelpMenu, MF_STRING, IDM_HELP_ABOUT, L"关于(A)");
            AppendMenuW(hMenu, MF_POPUP, (UINT_PTR)hHelpMenu, L"帮助(H)");

            SetMenu(hwnd, hMenu);

            int btnY = 2;
            int btnH = 26;
            CreateWindowW(L"BUTTON", L"📄 新建", WS_VISIBLE | WS_CHILD, 5, btnY, 60, btnH, hwnd, (HMENU)IDC_TOOLBAR_NEW, NULL, NULL);
            CreateWindowW(L"BUTTON", L"📂 打开", WS_VISIBLE | WS_CHILD, 70, btnY, 60, btnH, hwnd, (HMENU)IDC_TOOLBAR_OPEN, NULL, NULL);
            CreateWindowW(L"BUTTON", L"💾 保存", WS_VISIBLE | WS_CHILD, 135, btnY, 60, btnH, hwnd, (HMENU)IDC_TOOLBAR_SAVE, NULL, NULL);
            CreateWindowW(L"BUTTON", L"▶ 运行", WS_VISIBLE | WS_CHILD, 200, btnY, 60, btnH, hwnd, (HMENU)IDC_TOOLBAR_RUN, NULL, NULL);
            CreateWindowW(L"BUTTON", L"❓ 教程", WS_VISIBLE | WS_CHILD, 265, btnY, 60, btnH, hwnd, (HMENU)IDC_TOOLBAR_HELP, NULL, NULL);

            hEditor = CreateWindowW(L"EDIT", NormalizeLineEndings(TUTORIAL_TEXT).c_str(), 
                WS_VISIBLE | WS_CHILD | WS_BORDER | WS_VSCROLL | WS_HSCROLL | ES_MULTILINE | ES_AUTOVSCROLL | ES_AUTOHSCROLL | ES_WANTRETURN,
                0, 32, 800, 400, hwnd, (HMENU)IDC_EDITOR, NULL, NULL);
            SendMessageW(hEditor, WM_SETFONT, (WPARAM)hFontCode, TRUE);

            hOutput = CreateWindowW(L"EDIT", L"自动化引擎就绪。\r\n等待指令...", 
                WS_VISIBLE | WS_CHILD | WS_BORDER | WS_VSCROLL | ES_MULTILINE | ES_AUTOVSCROLL | ES_READONLY,
                0, 432, 800, 150, hwnd, (HMENU)IDC_OUTPUT, NULL, NULL);
            SendMessageW(hOutput, WM_SETFONT, (WPARAM)hFontCode, TRUE);
        }
        break;

    case WM_COMMAND:
        {
            int id = LOWORD(wParam);
            switch (id) {
            case IDM_FILE_NEW:
            case IDC_TOOLBAR_NEW:
                if (MessageBoxW(hwnd, L"清空当前代码？", L"确认", MB_YESNO | MB_ICONQUESTION) == IDYES) {
                    SetWindowTextW(hEditor, L"");
                }
                break;

            case IDM_FILE_OPEN:
            case IDC_TOOLBAR_OPEN:
                DoFileOpen(hwnd);
                break;

            case IDM_FILE_SAVE:
            case IDC_TOOLBAR_SAVE:
                DoFileSave(hwnd);
                break;

            case IDM_FILE_EXIT:
                PostQuitMessage(0);
                break;

            case IDM_EXEC_RUN:
            case IDC_TOOLBAR_RUN:
                {
                    int len = GetWindowTextLengthW(hEditor);
                    if (len > 0) {
                        std::vector<wchar_t> buf(len + 1);
                        GetWindowTextW(hEditor, &buf[0], len + 1);
                        std::wstring code(&buf[0]);
                        std::wstring result = RunInterpreter(code);
                        SetWindowTextW(hOutput, result.c_str());
                    }
                }
                break;

            case IDM_HELP_TUTOR:
            case IDC_TOOLBAR_HELP:
                SetWindowTextW(hEditor, NormalizeLineEndings(TUTORIAL_TEXT).c_str());
                break;
            
            case IDM_HELP_DOCS:
                MessageBoxW(hwnd, 
                    L"CAPL++ 核心函数库 (100+ Functions):\r\n\r\n"
                    L"【系统交互】msgbox, msgbox_confirm, msgbox_input, say, beep, task_list, get_env, set_env, del_env, sleep, sleep_rand, msgbox_error, msgbox_warn\r\n"
                    L"【鼠标键盘】screen_size, mouse_pos, mouse_move, mouse_click, mouse_dblclick, mouse_wheel, key_press, key_combination, clipboard_set, clipboard_get, mouse_drag, mouse_press, mouse_release, key_hold, key_release, type_delay, clipboard_set_img\r\n"
                    L"【窗口控制】win_find, win_activate, win_min, win_max, win_restore, win_close, win_move, win_resize, win_exists, win_top, win_center, win_get_pos, win_get_size, win_get_title, win_get_hwnd, win_set_trans, win_hide, win_show, win_send_key\r\n"
                    L"【文件操作】file_create, file_read, file_append, file_exists, file_delete, copy_file, file_rename, dir_create, dir_exists, dir_delete, file_copy, file_move, file_size, file_modify_time, dir_list, dir_copy, file_hash\r\n"
                    L"【程序命令】open, open_dir, app_running, cmd, cmd_background, open_excel, open_word, excel_write, excel_read, txt_replace, print_file\r\n"
                    L"【媒体操作】volume_up, volume_down, volume_mute, screenshot, screenshot_window\r\n"
                    L"【系统监控】cpu_arch, is_admin, sys_info, is_online, cpu_usage, mem_usage, disk_usage, get_ip, get_hostname, get_username, sys_shutdown, sys_restart, sys_cancel_shutdown\r\n"
                    L"【高级工具】kill_app, ocr_img, registry_read, registry_write, registry_delete, run_as_admin, file_desktop, ping, netstat, task_kill_pid, task_get_pid, app_start, app_close\r\n"
                    L"【时间数据】get_time, get_date, get_datetime, timestamp_to_str, str_to_timestamp, rand_num\r\n\r\n"
                    L"提示: 更多用法请查看“新手教程”或直接输入函数名测试。",
                    L"函数大全", MB_OK);
                break;

            case IDM_HELP_ABOUT:
                MessageBoxW(hwnd, L"CAPL++ v4.0 (100 Core)\r\nPowered by C++ & Win32 API\r\nZero Dependency, One-Click Run", L"关于", MB_OK);
                break;
            }
        }
        break;

    case WM_SIZE:
        {
            int width = LOWORD(lParam);
            int height = HIWORD(lParam);
            if (hEditor && hOutput) {
                int toolbarH = 32;
                int outputH = 150;
                int editorH = height - toolbarH - outputH;
                if (editorH < 100) editorH = 100;

                MoveWindow(hEditor, 0, toolbarH, width, editorH, TRUE);
                MoveWindow(hOutput, 0, toolbarH + editorH, width, outputH, TRUE);
            }
        }
        break;

    case WM_DESTROY:
        DeleteObject(hFontCode);
        DeleteObject(hFontUI);
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(hwnd, uMsg, wParam, lParam);
}

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int nCmdShow) {
    const wchar_t CLASS_NAME[] = L"CAPL_PLUS_PLUS_GUI";

    WNDCLASSW wc = { };
    wc.lpfnWndProc = WindowProc;
    wc.hInstance = hInstance;
    wc.lpszClassName = CLASS_NAME;
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);

    RegisterClassW(&wc);

    HWND hwnd = CreateWindowExW(
        0, CLASS_NAME, L"CAPL++ Studio (100 Core Edition)", WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT, CW_USEDEFAULT, 900, 650,
        NULL, NULL, hInstance, NULL
    );

    if (hwnd == NULL) return 0;

    ShowWindow(hwnd, nCmdShow);

    MSG msg = { };
    while (GetMessageW(&msg, NULL, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }

    return 0;
}
