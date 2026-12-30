// The game EXE on disk laid out as in memory, rebased (address_guard_fixture.cpp, group_board_hooks_fixture.cpp). Read only: the file is never written.
#pragma once
#include <windows.h>
#include <stdio.h>
#include <string.h>
#include <vector>
static unsigned char *map_exe(const char *path) {
    FILE *f=nullptr;
    if(fopen_s(&f,path,"rb")||!f)return nullptr;
    fseek(f,0,SEEK_END);long n=ftell(f);fseek(f,0,SEEK_SET);
    std::vector<unsigned char> file(static_cast<size_t>(n));
    if(fread(file.data(),1,file.size(),f)!=file.size()) {fclose(f);return nullptr;}
    fclose(f);
    auto dos=reinterpret_cast<IMAGE_DOS_HEADER *>(file.data());
    auto nt=reinterpret_cast<IMAGE_NT_HEADERS64 *>(file.data()+dos->e_lfanew);
    unsigned size=nt->OptionalHeader.SizeOfImage;
    auto mapped=static_cast<unsigned char *>(VirtualAlloc(nullptr,size,MEM_COMMIT|MEM_RESERVE,PAGE_READWRITE));
    if(!mapped)return nullptr;
    memcpy(mapped,file.data(),nt->OptionalHeader.SizeOfHeaders);
    auto sec=IMAGE_FIRST_SECTION(nt);
    for(unsigned i=0;i<nt->FileHeader.NumberOfSections;++i)
        if(sec[i].SizeOfRawData)memcpy(mapped+sec[i].VirtualAddress,file.data()+sec[i].PointerToRawData,sec[i].SizeOfRawData);
    // rebase the absolute pointers (the guards compare slots with mapped+rva)
    long long delta=static_cast<long long>(reinterpret_cast<uintptr_t>(mapped))-static_cast<long long>(nt->OptionalHeader.ImageBase);
    auto dir=nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_BASERELOC];
    unsigned pos=0;
    while(dir.VirtualAddress && pos+8<=dir.Size) {
        auto block=reinterpret_cast<IMAGE_BASE_RELOCATION *>(mapped+dir.VirtualAddress+pos);
        if(block->SizeOfBlock<8)break;
        unsigned count=(block->SizeOfBlock-8)/2;
        auto entries=reinterpret_cast<unsigned short *>(block+1);
        for(unsigned i=0;i<count;++i) {
            unsigned type=entries[i]>>12,off=entries[i]&0xFFF;
            unsigned char *p=mapped+block->VirtualAddress+off;
            if(type==IMAGE_REL_BASED_DIR64)*reinterpret_cast<long long *>(p)+=delta;
            else if(type==IMAGE_REL_BASED_HIGHLOW)*reinterpret_cast<int *>(p)+=static_cast<int>(delta);
        }
        pos+=block->SizeOfBlock;
    }
    return mapped;
}
