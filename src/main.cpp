#include "window.hpp"

int WINAPI wWinMain(HINSTANCE instance,HINSTANCE,LPWSTR,int){
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    const auto hr=CoInitializeEx(nullptr,COINIT_APARTMENTTHREADED);
    try{
        if(FAILED(hr))throw std::runtime_error("Windows COM unavailable");
        int result;
        {mandate::Window app;app.create(instance);result=app.run();}
        CoUninitialize();
        return result;
    }catch(const std::exception& ex){
        MessageBoxA(nullptr,ex.what(),"Heaven's Shifting Mandate",MB_ICONERROR);
        if(SUCCEEDED(hr))CoUninitialize();return 1;
    }
}

