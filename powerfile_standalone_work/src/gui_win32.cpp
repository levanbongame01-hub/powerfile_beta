#define UNICODE
#define _UNICODE
#define NOMINMAX
#include "core.hpp"

#include <windows.h>
#include <commctrl.h>
#include <commdlg.h>
#include <filesystem>
#include <thread>
#include <atomic>
#include <string>
#include <memory>

#pragma comment(lib,"comctl32.lib")
#pragma comment(lib,"comdlg32.lib")

namespace {
constexpr wchar_t kClassName[]=L"PowerFileMainWindow";
constexpr UINT WM_POWERFILE_PROGRESS=WM_APP+10;
constexpr UINT WM_POWERFILE_DONE=WM_APP+11;
enum : int { IDC_SOURCE=100, IDC_BROWSE, IDC_ENCODE, IDC_DECODE, IDC_CANCEL,
             IDC_ENCODE_BAR, IDC_DECODE_BAR, IDC_ENCODE_TEXT, IDC_DECODE_TEXT, IDC_STATUS };

struct ProgressMessage { bool encode; powerfile::Progress progress; };
struct DoneMessage { bool encode; bool success; std::wstring message; };

HWND g_window{},g_source{},g_status{},g_encode_bar{},g_decode_bar{};
HWND g_encode_text{},g_decode_text{},g_encode_button{},g_decode_button{},g_cancel_button{};
std::thread g_worker;
std::atomic_bool g_cancel{false};
bool g_busy=false;
bool g_close_when_done=false;

std::wstring utf8_to_wide(const std::string& value) {
    if(value.empty()) return {};
    const int count=MultiByteToWideChar(CP_UTF8,0,value.data(),static_cast<int>(value.size()),nullptr,0);
    if(count<=0) return L"PowerFile gặp lỗi không xác định.";
    std::wstring result(static_cast<size_t>(count),L'\0');
    MultiByteToWideChar(CP_UTF8,0,value.data(),static_cast<int>(value.size()),result.data(),count);
    return result;
}
void set_status(const std::wstring& value) { SetWindowTextW(g_status,value.c_str()); }
std::wstring selected_source() {
    const int n=GetWindowTextLengthW(g_source);
    std::wstring value(static_cast<size_t>(n)+1,L'\0');
    GetWindowTextW(g_source,value.data(),n+1);
    value.resize(static_cast<size_t>(n));
    return value;
}
bool open_dialog(std::wstring& path,bool encoded_only) {
    std::vector<wchar_t> buffer(32768,L'\0');
    OPENFILENAMEW ofn{}; ofn.lStructSize=sizeof(ofn); ofn.hwndOwner=g_window;
    ofn.lpstrFile=buffer.data(); ofn.nMaxFile=static_cast<DWORD>(buffer.size());
    ofn.lpstrFilter=encoded_only?L"PowerFile (*.pwf)\0*.pwf\0All files (*.*)\0*.*\0\0":L"All files (*.*)\0*.*\0\0";
    ofn.nFilterIndex=1; ofn.Flags=OFN_FILEMUSTEXIST|OFN_PATHMUSTEXIST|OFN_EXPLORER|OFN_NOCHANGEDIR;
    if(!GetOpenFileNameW(&ofn)) return false;
    path=buffer.data(); return true;
}
bool save_dialog(std::wstring& path,bool encoded) {
    std::vector<wchar_t> buffer(32768,L'\0');
    OPENFILENAMEW ofn{}; ofn.lStructSize=sizeof(ofn); ofn.hwndOwner=g_window;
    ofn.lpstrFile=buffer.data(); ofn.nMaxFile=static_cast<DWORD>(buffer.size());
    ofn.lpstrFilter=encoded?L"PowerFile (*.pwf)\0*.pwf\0All files (*.*)\0*.*\0\0":L"Original file (*.*)\0*.*\0\0";
    ofn.nFilterIndex=1; ofn.lpstrDefExt=encoded?L"pwf":nullptr;
    ofn.Flags=OFN_PATHMUSTEXIST|OFN_EXPLORER|OFN_NOCHANGEDIR;
    if(!GetSaveFileNameW(&ofn)) return false;
    path=buffer.data();
    if(std::filesystem::exists(std::filesystem::path(path))) {
        MessageBoxW(g_window,L"Tệp đích đã tồn tại. Hãy chọn tên tệp mới để tránh ghi đè dữ liệu.",L"PowerFile",MB_ICONWARNING|MB_OK);
        return false;
    }
    return true;
}
void update_progress(const ProgressMessage& m) {
    const auto& p=m.progress;
    const int value=p.total_blocks==0?10000:static_cast<int>((static_cast<long double>(p.completed_blocks)*10000.0L)/p.total_blocks);
    if(m.encode) {
        SendMessageW(g_encode_bar,PBM_SETPOS,value,0);
        std::wstring label=utf8_to_wide(p.message);
        label+=L" — "+std::to_wstring(p.completed_blocks)+L"/"+std::to_wstring(p.total_blocks)+L" block";
        SetWindowTextW(g_encode_text,label.c_str());
    } else {
        SendMessageW(g_decode_bar,PBM_SETPOS,value,0);
        std::wstring label=utf8_to_wide(p.message);
        label+=L" — "+std::to_wstring(p.completed_blocks)+L"/"+std::to_wstring(p.total_blocks)+L" block";
        SetWindowTextW(g_decode_text,label.c_str());
    }
    set_status(utf8_to_wide(p.message));
}
void start_worker(bool encode,const std::filesystem::path& source,const std::filesystem::path& destination) {
    if(g_busy) return;
    if(g_worker.joinable()) g_worker.join();
    g_cancel.store(false); g_busy=true;
    EnableWindow(g_encode_button,FALSE); EnableWindow(g_decode_button,FALSE);
    EnableWindow(g_cancel_button,TRUE);
    set_status(encode?L"Đang phân rã dữ liệu...":L"Đang hợp nhất và khôi phục tệp gốc...");
    g_worker=std::thread([encode,source,destination]() {
        DoneMessage done{encode,false,{}};
        try {
            powerfile::Options options;
            options.cancel=&g_cancel;
            options.progress=[](const powerfile::Progress& p) {
                auto* message=new ProgressMessage{true,p};
                // The direction flag is set by the worker's local callback below.
                (void)message;
            };
            options.progress=[encode](const powerfile::Progress& p) {
                auto* message=new ProgressMessage{encode,p};
                if(!PostMessageW(g_window,WM_POWERFILE_PROGRESS,0,reinterpret_cast<LPARAM>(message))) delete message;
            };
            if(encode) powerfile::encode_file(source,destination,options);
            else powerfile::decode_file(source,destination,options);
            done.success=true; done.message=L"Tác vụ hoàn tất. Đã xác minh dữ liệu và lưu tệp.";
        } catch(const std::exception& e) {
            done.success=false; done.message=utf8_to_wide(e.what());
        } catch(...) {
            done.success=false; done.message=L"Đã xảy ra lỗi không xác định.";
        }
        auto* message=new DoneMessage(std::move(done));
        if(!PostMessageW(g_window,WM_POWERFILE_DONE,0,reinterpret_cast<LPARAM>(message))) delete message;
    });
}
void begin_encode() {
    if(g_busy) return;
    std::wstring source=selected_source();
    if(source.empty()&&!open_dialog(source,false)) return;
    SetWindowTextW(g_source,source.c_str());
    std::wstring destination;
    if(!save_dialog(destination,true)) return;
    SendMessageW(g_encode_bar,PBM_SETPOS,0,0);
    SetWindowTextW(g_encode_text,L"Đang chờ...");
    start_worker(true,source,destination);
}
void begin_decode() {
    if(g_busy) return;
    std::wstring source;
    if(!open_dialog(source,true)) return;
    std::wstring destination;
    // Mandatory Save As: cancelling this dialog cancels the operation before it starts.
    if(!save_dialog(destination,false)) return;
    SendMessageW(g_decode_bar,PBM_SETPOS,0,0);
    SetWindowTextW(g_decode_text,L"Đang chờ...");
    start_worker(false,source,destination);
}
void add_control(HWND parent,const wchar_t* klass,const wchar_t* text,DWORD style,int id,int x,int y,int w,int h) {
    CreateWindowExW(0,klass,text,WS_CHILD|WS_VISIBLE|style,x,y,w,h,parent,reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)),GetModuleHandleW(nullptr),nullptr);
}
LRESULT CALLBACK window_proc(HWND hwnd,UINT msg,WPARAM wp,LPARAM lp) {
    switch(msg) {
    case WM_CREATE: {
        g_window=hwnd;
        add_control(hwnd,L"STATIC",L"Tệp nguồn:",0,0,20,20,90,24);
        g_source=CreateWindowExW(WS_EX_CLIENTEDGE,L"EDIT",L"",WS_CHILD|WS_VISIBLE|ES_AUTOHSCROLL,110,18,500,28,hwnd,reinterpret_cast<HMENU>(IDC_SOURCE),GetModuleHandleW(nullptr),nullptr);
        add_control(hwnd,L"BUTTON",L"Chọn tệp...",BS_PUSHBUTTON,IDC_BROWSE,620,18,115,28);
        add_control(hwnd,L"BUTTON",L"PHÂN RÃ / MÃ HÓA",BS_PUSHBUTTON,IDC_ENCODE,20,66,345,42);
        add_control(hwnd,L"BUTTON",L"HỢP NHẤT / KHÔI PHỤC",BS_PUSHBUTTON,IDC_DECODE,390,66,345,42);
        add_control(hwnd,L"STATIC",L"Tiến trình phân rã:",0,0,20,130,200,22);
        g_encode_bar=CreateWindowExW(0,PROGRESS_CLASSW,L"",WS_CHILD|WS_VISIBLE,20,155,715,22,hwnd,reinterpret_cast<HMENU>(IDC_ENCODE_BAR),GetModuleHandleW(nullptr),nullptr);
        SendMessageW(g_encode_bar,PBM_SETRANGE32,0,10000);
        g_encode_text=CreateWindowExW(0,L"STATIC",L"Chưa bắt đầu",WS_CHILD|WS_VISIBLE,20,181,715,24,hwnd,reinterpret_cast<HMENU>(IDC_ENCODE_TEXT),GetModuleHandleW(nullptr),nullptr);
        add_control(hwnd,L"STATIC",L"Tiến trình hợp nhất:",0,0,20,220,200,22);
        g_decode_bar=CreateWindowExW(0,PROGRESS_CLASSW,L"",WS_CHILD|WS_VISIBLE,20,245,715,22,hwnd,reinterpret_cast<HMENU>(IDC_DECODE_BAR),GetModuleHandleW(nullptr),nullptr);
        SendMessageW(g_decode_bar,PBM_SETRANGE32,0,10000);
        g_decode_text=CreateWindowExW(0,L"STATIC",L"Chưa bắt đầu",WS_CHILD|WS_VISIBLE,20,271,715,24,hwnd,reinterpret_cast<HMENU>(IDC_DECODE_TEXT),GetModuleHandleW(nullptr),nullptr);
        g_status=CreateWindowExW(0,L"STATIC",L"Sẵn sàng. Tệp đích sẽ không bị ghi đè.",WS_CHILD|WS_VISIBLE,20,315,715,30,hwnd,reinterpret_cast<HMENU>(IDC_STATUS),GetModuleHandleW(nullptr),nullptr);
        g_encode_button=GetDlgItem(hwnd,IDC_ENCODE); g_decode_button=GetDlgItem(hwnd,IDC_DECODE);
        g_cancel_button=CreateWindowExW(0,L"BUTTON",L"DỪNG SAU BLOCK HIỆN TẠI",WS_CHILD|WS_VISIBLE|BS_PUSHBUTTON,20,355,715,32,hwnd,reinterpret_cast<HMENU>(IDC_CANCEL),GetModuleHandleW(nullptr),nullptr);
        EnableWindow(g_cancel_button,FALSE);
        return 0;
    }
    case WM_COMMAND:
        switch(LOWORD(wp)) {
        case IDC_BROWSE: { std::wstring path; if(open_dialog(path,false))SetWindowTextW(g_source,path.c_str()); return 0; }
        case IDC_ENCODE: begin_encode(); return 0;
        case IDC_DECODE: begin_decode(); return 0;
        case IDC_CANCEL: if(g_busy){g_cancel.store(true);set_status(L"Đang yêu cầu dừng an toàn sau block hiện tại...");} return 0;
        }
        break;
    case WM_POWERFILE_PROGRESS: {
        std::unique_ptr<ProgressMessage> p(reinterpret_cast<ProgressMessage*>(lp));
        if(p) update_progress(*p);
        return 0;
    }
    case WM_POWERFILE_DONE: {
        std::unique_ptr<DoneMessage> d(reinterpret_cast<DoneMessage*>(lp));
        if(g_worker.joinable())g_worker.join();
        g_busy=false; EnableWindow(g_encode_button,TRUE); EnableWindow(g_decode_button,TRUE); EnableWindow(g_cancel_button,FALSE);
        if(d) {
            set_status(d->message);
            MessageBoxW(hwnd,d->message.c_str(),d->success?L"PowerFile — Hoàn tất":L"PowerFile — Có lỗi",d->success?MB_ICONINFORMATION|MB_OK:MB_ICONERROR|MB_OK);
        }
        if(g_close_when_done) DestroyWindow(hwnd);
        return 0;
    }
    case WM_CLOSE:
        if(g_busy) { g_close_when_done=true; g_cancel.store(true); set_status(L"Đang dừng an toàn trước khi đóng cửa sổ..."); return 0; }
        DestroyWindow(hwnd); return 0;
    case WM_DESTROY:
        PostQuitMessage(0); return 0;
    }
    return DefWindowProcW(hwnd,msg,wp,lp);
}
} // namespace

int WINAPI wWinMain(HINSTANCE instance,HINSTANCE, PWSTR,int show) {
    INITCOMMONCONTROLSEX controls{sizeof(controls),ICC_PROGRESS_CLASS};
    InitCommonControlsEx(&controls);
    SetProcessDPIAware();
    WNDCLASSEXW wc{sizeof(wc)};
    wc.lpfnWndProc=window_proc; wc.hInstance=instance; wc.lpszClassName=kClassName;
    wc.hCursor=LoadCursorW(nullptr,IDC_ARROW); wc.hbrBackground=reinterpret_cast<HBRUSH>(COLOR_WINDOW+1);
    if(!RegisterClassExW(&wc)) return 1;
    HWND hwnd=CreateWindowExW(0,kClassName,L"PowerFile — Phân rã và khôi phục dữ liệu",WS_OVERLAPPED|WS_CAPTION|WS_SYSMENU|WS_MINIMIZEBOX,
        CW_USEDEFAULT,CW_USEDEFAULT,780,445,nullptr,nullptr,instance,nullptr);
    if(!hwnd)return 1;
    ShowWindow(hwnd,show); UpdateWindow(hwnd);
    MSG message{};
    while(GetMessageW(&message,nullptr,0,0)>0){TranslateMessage(&message);DispatchMessageW(&message);}
    if(g_worker.joinable())g_worker.join();
    return static_cast<int>(message.wParam);
}
