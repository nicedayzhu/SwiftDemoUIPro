#pragma once
#include <QElapsedTimer>
#include <QFileInfo>
#include <QDir>
#ifdef Q_OS_WIN
#include <qt_windows.h>
#include <tlhelp32.h>
#endif

// Steam's PID is NOT CS2's PID. Hold a handle to the newly observed game;
// never target Steam, a pre-existing process, or a reused PID.
class PlaybackProcess {
public:
    enum State { Idle, Waiting, Running, Exited, Timeout };
    PlaybackProcess() = default;
    Q_DISABLE_COPY(PlaybackProcess)
    ~PlaybackProcess() { clear(); }
    void begin(const QString &path) {
        clear();
        expected = QFileInfo(path).canonicalFilePath();
#ifdef Q_OS_WIN
        GetSystemTimeAsFileTime(&started);
#endif
        clock.start();
    }
    void clear() {
#ifdef Q_OS_WIN
        if (game) CloseHandle(game);
        game=nullptr;
#endif
        clock.invalidate();
        stopClock.invalidate();
        posted=false;
    }
    bool active() const { return clock.isValid(); }
    bool stopping() const { return stopClock.isValid(); }
    bool delayed() const { return stopping() && stopClock.elapsed()>8000; }
    void requestStop() { if (!stopping()) stopClock.start(); }
    State poll() {
        if (!active()) return Idle;
#ifdef Q_OS_WIN
        if (!game && clock.elapsed()>120000) return Timeout;
        if (!game) findGame();
        if (game) {
            if (WaitForSingleObject(game,0)==WAIT_OBJECT_0) return Exited;
            if (stopping() && !posted) EnumWindows(closeWindow,reinterpret_cast<LPARAM>(this));
            return Running;
        }
#endif
        return Waiting;
    }
    bool forceStop() {
#ifdef Q_OS_WIN
        if (!game || !delayed() || WaitForSingleObject(game,0)!=WAIT_TIMEOUT) return false;
        HANDLE target=OpenProcess(PROCESS_TERMINATE,FALSE,GetProcessId(game));
        if (!target) return false;
        bool ok=WaitForSingleObject(game,0)==WAIT_TIMEOUT && TerminateProcess(target,1);
        CloseHandle(target);
        return ok;
#else
        return false;
#endif
    }
private:
    QElapsedTimer clock,stopClock;
    QString expected;
    bool posted=false;
#ifdef Q_OS_WIN
    FILETIME started{};
    HANDLE game=nullptr;
    static BOOL CALLBACK closeWindow(HWND w,LPARAM value) {
        auto *self=reinterpret_cast<PlaybackProcess*>(value);
        DWORD pid=0;
        GetWindowThreadProcessId(w,&pid);
        if (pid==GetProcessId(self->game) && IsWindowVisible(w) && !GetWindow(w,GW_OWNER)
            && WaitForSingleObject(self->game,0)==WAIT_TIMEOUT && PostMessageW(w,WM_CLOSE,0,0)) {
            self->posted=true;
            return FALSE;
        }
        return TRUE;
    }
    void findGame() {
        HANDLE snapshot=CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS,0);
        if (snapshot==INVALID_HANDLE_VALUE) return;
        PROCESSENTRY32W entry{};
        entry.dwSize=sizeof(entry);
        if (Process32FirstW(snapshot,&entry)) do {
            if (_wcsicmp(entry.szExeFile,L"cs2.exe")) continue;
            HANDLE h=OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION|SYNCHRONIZE,FALSE,entry.th32ProcessID);
            if (!h) continue;
            FILETIME created,end,kernel,user;
            wchar_t image[32768];
            DWORD size=32768;
            if (!expected.isEmpty() && GetProcessTimes(h,&created,&end,&kernel,&user)
                && CompareFileTime(&created,&started)>=0 && QueryFullProcessImageNameW(h,0,image,&size)
                && !expected.compare(QFileInfo(QString::fromWCharArray(image,size)).canonicalFilePath(),Qt::CaseInsensitive)) {
                game=h;
                break;
            }
            CloseHandle(h);
        } while (Process32NextW(snapshot,&entry));
        CloseHandle(snapshot);
    }
#endif
};
