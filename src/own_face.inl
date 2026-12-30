#pragma once
// The pictures 7000..7999, which no archive of the game holds: the player's own (the game's 「무장 CG 추가 툴」) and those that came with a scenario. One reader for the group board
// (face_reader.inl in SAN14F_info.dll), the scenario editor and the report (SAN14F_advisor.dll), audit1226-1. Each DLL compiles its own copy, so each sets `shared_path` itself:
// the editor its own function, the others host_links::shared_face. Files are only read; no game memory, no game function. Any one worker thread of ours.
#include <string>
#include <vector>
#include "advisor_face_files.h"
namespace faces_read {
// face 7000 + n = Documents\KoeiTecmo\SAN14\ADD_FACE\EDIT_KAO_S\EDIT_KAO_S_n.s14.zp (932DD0, 8AD790), a zp1 like the portraits of 0005. The game reads the three sizes itself; a
// picture that is not there shows as face 2000.
constexpr unsigned OwnFace=7000,OwnFaces=1000,OwnMissing=2000;
static std::wstring own_folder;   // ends in a backslash; set before the first read
static std::wstring (*shared_path)(unsigned face);   // set before the first read: the loose copy of a picture that came with a scenario (scenario_editor_share.inl); empty = none
[[maybe_unused]] static bool own_face(unsigned face) {return face>=OwnFace && face<OwnFace+OwnFaces;}
static std::wstring own_path(unsigned n) {return own_folder+L"EDIT_KAO_S_"+std::to_wstring(n)+L".s14.zp";}
[[maybe_unused]] static std::wstring find_own_folder() {
    using Folder=HRESULT(WINAPI *)(HWND,int,HANDLE,DWORD,LPWSTR);wchar_t at[MAX_PATH]{};
    HMODULE shell=LoadLibraryExW(L"shell32.dll",nullptr,LOAD_LIBRARY_SEARCH_SYSTEM32);if(!shell)return {};
    const auto ask=reinterpret_cast<Folder>(reinterpret_cast<void *>(GetProcAddress(shell,"SHGetFolderPathW")));   // 5 = Documents, wherever it was moved to
    return ask && SUCCEEDED(ask(nullptr,5,nullptr,0,at))?std::wstring(at)+L"\\KoeiTecmo\\SAN14\\ADD_FACE\\EDIT_KAO_S\\":std::wstring();
}
static bool own_bytes(const std::wstring &path,std::vector<std::uint8_t> &z) {
    HANDLE h=path.empty()?INVALID_HANDLE_VALUE:CreateFileW(path.c_str(),GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_WRITE|FILE_SHARE_DELETE,nullptr,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,nullptr);
    if(h==INVALID_HANDLE_VALUE)return false;
    LARGE_INTEGER size{};DWORD got=0;bool ok=GetFileSizeEx(h,&size) && size.QuadPart>0 && static_cast<std::uint64_t>(size.QuadPart)<=face_files::kEntryLimit;
    if(ok) {z.resize(static_cast<size_t>(size.QuadPart));ok=ReadFile(h,z.data(),static_cast<DWORD>(z.size()),&got,nullptr) && got==z.size();}
    CloseHandle(h);return ok;
}
// The small picture's G1T, page 0: the player's file first, as the game does, then the scenario's. False = neither is there.
static bool read_own(unsigned face,std::vector<std::uint8_t> &g1t) {
    std::vector<std::uint8_t> z;if(!own_face(face))return false;
    if(!own_folder.empty() && own_bytes(own_path(face-OwnFace),z) && face_files::unpack_zp1(z.data(),z.size(),g1t))return true;
    return shared_path && own_bytes(shared_path(face),z) && face_files::unpack_zp1(z.data(),z.size(),g1t);
}
}
