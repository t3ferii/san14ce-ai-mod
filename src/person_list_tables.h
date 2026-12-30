// ui1214-3 (2026-12-14): officer list tables another feature has already extended, published for the officer filter's extra tabs.
// traits9 (개성 9칸) swaps the 무장일람 tables (tabs 1A33810, columns 1A2E830) inside 2C1360 only when it sees the original pair; the
// officer filter appends its tabs earlier (CALL 2C3214), so it builds on traits9's copies when they exist instead of the originals.
// Stateless storage only: one writer (traits9 at start-up, before any list opens), one reader (officer_filter on the UI thread).
#pragma once
namespace person_list_tables {
struct Published {
    const unsigned char *cols=nullptr,*pages=nullptr;unsigned col_count=0;   // 무장일람 (1A2E830 / 1A33810 copies)
    // ui1214-6: the sortie pick's per-dialog column copies (t9sortie ring): a table inside [sortie_bufs, + slots × buf_size) on a
    // buf_size boundary holds sortie_cols records
    const unsigned char *sortie_bufs=nullptr;unsigned sortie_slots=0,sortie_buf_size=0,sortie_cols=0;
};
#ifndef SPLIT_PACKAGE
inline Published &traits9() {static Published p;return p;}
#else
// s57: traits9 writes them in SAN14_ScenarioEditor.dll and the officer filter reads them in SAN14_Convenience.dll, so the storage is the convenience
// module's (core.runtime bridge_cell "person_list_tables.traits9"). Unbound = this DLL's own copy, which nobody reads.
inline Published &traits9() {
    if(void **cell=services::bridge_cell("person_list_tables.traits9"))return *reinterpret_cast<Published *>(cell);
    static Published own;return own;
}
#endif
}
