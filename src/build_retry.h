#pragma once
// report1220-11 (user 2026-12-20 「고치고 설치」): a drawing whose D3D objects could not be made is tried again, 1 s after the first failure,
// then 2, 4 .. 30 s apart, instead of staying off until the game is closed. Only for a clean failure (an HRESULT, everything made so far
// released). An access violation still turns the drawing off for good: a lock may be held and a picture half changed.
// report1220-13: the failed call (its number in build_device, its HRESULT, the device's own reason) goes to fail_note, and so does the recovery.
#include <windows.h>
#include "fail_note.h"
struct BuildRetry {
    const char *name=nullptr;   // fail_note name; null = no note (fixtures)
    volatile LONG64 until=0;
    unsigned fails=0,step=0;    // Present thread only
    HRESULT error=S_OK;
    void begin() {step=0;error=S_OK;}
    HRESULT keep(HRESULT h) {if(SUCCEEDED(error)) {++step;if(FAILED(h))error=h;}return h;}   // FAILED(retry.keep(d->Create...(...)))
    bool waiting(ULONGLONG now) {return static_cast<LONG64>(now)<InterlockedCompareExchange64(&until,0,0);}
    bool waiting() {return waiting(GetTickCount64());}
    unsigned failed(ULONGLONG now,HRESULT device=S_OK) {   // the number of failures in a row; device = GetDeviceRemovedReason()
        ULONGLONG pause=1000ull<<(fails<5?fails:5);if(pause>30000)pause=30000;
        InterlockedExchange64(&until,static_cast<LONG64>(now+pause));
        ++fails;
        if(name && !(fails&(fails-1)))fail_note::add(name,"step=%u hr=%08lX device=%08lX n=%u",step,static_cast<unsigned long>(error),static_cast<unsigned long>(device),fails);
        return fails;
    }
    template<class Device> unsigned failed_on(Device *d) {return failed(GetTickCount64(),d?d->GetDeviceRemovedReason():S_OK);}
    void made() {
        if(name && fails)fail_note::add(name,"recovered after=%u",fails);
        fails=0;InterlockedExchange64(&until,0);
    }
};
