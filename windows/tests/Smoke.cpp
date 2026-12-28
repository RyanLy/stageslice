#include <windows.h>
#include <iostream>

// Exercise only the executable built beside this test, on an isolated Windows runner.
int wmain(int argc,wchar_t** argv) {
    if (argc!=2) return 1;
    STARTUPINFOW startup{};
    startup.cb=sizeof(startup);
    PROCESS_INFORMATION process{};
    if (!CreateProcessW(argv[1],nullptr,nullptr,nullptr,FALSE,0,nullptr,nullptr,&startup,&process)) return 2;
    auto find = [&](PCWSTR type) -> HWND {
        HWND current{};
        while ((current=FindWindowExW(nullptr,current,type,nullptr))) {
            DWORD id{};
            GetWindowThreadProcessId(current,&id);
            if (id==process.dwProcessId) return current;
        }
        return nullptr;
    };
    auto waitFor = [&](PCWSTR type,bool visible) {
        for (int i=0;i<80;i++) {
            if (bool(find(type))==visible) return true;
            Sleep(100);
        }
        return false;
    };
    auto test = [&]() -> int {
        if (!waitFor(L"StageSlice",true)) return 3;
        WaitForInputIdle(process.hProcess,5000);
        auto main=find(L"StageSlice");
        auto click = [&](PCWSTR text) {
            HWND control=FindWindowExW(main,nullptr,L"Button",text);
            if (!control || !IsWindowVisible(control) || !IsWindowEnabled(control)) return false;
            return bool(SendMessageTimeoutW(control,BM_CLICK,0,0,SMTO_ABORTIFHUNG,2500,nullptr));
        };
        if (!click(L"Thirds") || !click(L"Center") || !click(L"16:9")) return 12;
        if (!click(L"Custom") || click(L"Left")) return 13;
        if (!click(L"Pointer on") || !click(L"Pointer off")) return 14;
        if (!click(L"Halves") || click(L"Center")) return 15;
        if (!click(L"Right") || !click(L"Left")) return 4;
        if (!click(L"Open share window") || !waitFor(L"StageSliceOutput",true)) return 5;
        wchar_t title[128]{};
        GetWindowTextW(find(L"StageSliceOutput"),title,128);
        if (wcscmp(title,L"StageSlice — Share this window")) return 11;
        Sleep(350);
        if (click(L"Custom") || click(L"Pointer on")) return 16;
        if (!click(L"Pause")) return 6;
        if (!click(L"Resume")) return 7;
        if (!click(L"Stop") || !waitFor(L"StageSliceOutput",false)) return 8;
        PostMessage(main,WM_CLOSE,0,0);
        if (WaitForSingleObject(process.hProcess,4000)!=WAIT_OBJECT_0) return 9;
        DWORD code{};
        GetExitCodeProcess(process.hProcess,&code);
        return code==0?0:10;
    };
    int result=test();
    if (result) {
        std::cerr << "Windows smoke test failed at step " << result << "\n";
        TerminateProcess(process.hProcess,1);
    }
    CloseHandle(process.hThread);
    CloseHandle(process.hProcess);
    return result;
}
