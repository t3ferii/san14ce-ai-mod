#pragma once
namespace sedit {struct CommonForms;}
// What the 「진형 규칙」 window of the start menu asks the first unit (scenario_editor_common_forms.inl).
struct EditorFormsState {unsigned cap[5];bool front_blocked,match_blocked;};   // the most a value may be; another mod holds the places of the fight
void editor_forms_load(sedit::CommonForms &to);
bool editor_forms_save(const sedit::CommonForms &c);
EditorFormsState editor_forms_state();
// scenario_editor_rows.cpp, the second unit of SAN14_ScenarioEditor.dll. false = no Host, or a row it did not take: the features of that row stay off.
#ifndef SEDIT_HARNESS
bool editor_rows_start(const struct San14HostApiV1 *host,HMODULE module);
// The convenience module is not there (its file or its start function): the same rows without it. The result: 1 ran, 2 능력치 200, 4 its growth, 8 개성 9칸, 16 its screens, 32 새 개성, 64 새 전법, 128 the start menu line.
unsigned editor_rows_run_alone();
bool editor_rows_alone();   // it was asked
#else   // the screen tests compile scenario_editor_dll.cpp alone, without the second unit
inline bool editor_rows_start(const struct San14HostApiV1 *,HMODULE) {return true;}
inline unsigned editor_rows_run_alone() {return 0;}
inline bool editor_rows_alone() {return false;}
#endif
