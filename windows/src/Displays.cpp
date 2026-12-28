#include "Displays.hpp"

namespace stageslice {
static BOOL CALLBACK enumerate(HMONITOR monitor, HDC, LPRECT, LPARAM data) {
    MONITORINFOEXW info{};
    info.cbSize = sizeof(info);
    if (!GetMonitorInfoW(monitor, &info)) return TRUE;
    std::wstring name = info.szDevice;
    if (name.find(L"\\\\.\\") == 0) name.erase(0,4);
    if (name.starts_with(L"DISPLAY")) name.replace(0,7,L"Display ");
    reinterpret_cast<std::vector<Screen>*>(data)->push_back(
        {info.szDevice,name,rect(info.rcMonitor),rect(info.rcWork)});
    return TRUE;
}

std::vector<Screen> screens() {
    std::vector<Screen> list;
    EnumDisplayMonitors(nullptr,nullptr,enumerate,reinterpret_cast<LPARAM>(&list));
    std::sort(list.begin(),list.end(),[](auto& a,auto& b) { return a.bounds.x < b.bounds.x; });
    return list;
}
}
