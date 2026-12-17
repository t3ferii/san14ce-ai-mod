#pragma once
#include <windows.h>
#include <string>
// Caller owns the lock and keeps path unchanged while the cached handle exists.
// AppendFile writes synchronously. QueuedLog (compat1212-06) puts the lines in memory and one worker writes them (no events dropped,
// no game calls on the worker).
namespace diagnostics {
struct AppendFile {
    HANDLE cached=INVALID_HANDLE_VALUE;
    void close() {if(cached!=INVALID_HANDLE_VALUE){CloseHandle(cached);cached=INVALID_HANDLE_VALUE;}}
    bool write(const wchar_t *path,const char *bytes,DWORD size,bool reuse) {
        HANDLE handle=cached;
        if(!reuse || handle==INVALID_HANDLE_VALUE) {
            handle=CreateFileW(path,FILE_APPEND_DATA,FILE_SHARE_READ|FILE_SHARE_WRITE,
                nullptr,OPEN_ALWAYS,FILE_ATTRIBUTE_NORMAL,nullptr);
            if(reuse)cached=handle;
        }
        if(handle==INVALID_HANDLE_VALUE)return false;
        DWORD written=0;bool result=WriteFile(handle,bytes,size,&written,nullptr)!=0 && written==size;
        if(!reuse)CloseHandle(handle);
        else if(!result)close(); // A later event retries opening after an IO failure.
        return result;
    }
};
// compat1212-06 (local556 CPU trace, user 「수정해」): the render thread spent about half of a turn-stall window in AppendFile::write
// (one CreateFile / WriteFile / CloseHandle per line through the file-system filters). Lines now go to memory under a short lock;
// one worker thread writes them every 50 ms in order. Over 8 MiB pending, the caller writes them itself (nothing is dropped). The
// crash handler calls emergency() first (try-locks only, so a fault inside the writer cannot deadlock it).
struct QueuedLog {
    SRWLOCK lock=SRWLOCK_INIT,io=SRWLOCK_INIT;
    std::string pending;
    const wchar_t *path=nullptr;
    bool reuse=false;
    volatile LONG worker=0;   // 0 none yet, 1 running, 2 could not start (callers write themselves)
    AppendFile file;
    void write_out(std::string &out) {if(!out.empty() && path)file.write(path,out.data(),static_cast<DWORD>(out.size()),reuse);out.clear();}
    void flush() {
        AcquireSRWLockExclusive(&io);
        std::string out;
        AcquireSRWLockExclusive(&lock);out.swap(pending);ReleaseSRWLockExclusive(&lock);
        write_out(out);
        ReleaseSRWLockExclusive(&io);
    }
    void emergency() {
        if(!TryAcquireSRWLockExclusive(&io))return;
        std::string out;
        if(TryAcquireSRWLockExclusive(&lock)) {out.swap(pending);ReleaseSRWLockExclusive(&lock);}
        write_out(out);
        ReleaseSRWLockExclusive(&io);
    }
    static DWORD WINAPI run(LPVOID self) {for(;;){Sleep(50);static_cast<QueuedLog *>(self)->flush();}}
    void push(const wchar_t *to,const char *bytes,DWORD size,bool reuse_handle) {
        path=to;reuse=reuse_handle;
        if(InterlockedCompareExchange(&worker,0,0)==0 && !InterlockedCompareExchange(&worker,1,0)) {
            HANDLE t=CreateThread(nullptr,0,&run,this,0,nullptr);
            if(t)CloseHandle(t);else InterlockedExchange(&worker,2);
        }
        AcquireSRWLockExclusive(&lock);
        pending.append(bytes,size);
        const bool self_write=pending.size()>(8u<<20) || InterlockedCompareExchange(&worker,0,0)==2;
        ReleaseSRWLockExclusive(&lock);
        if(self_write)flush();
    }
};
}
