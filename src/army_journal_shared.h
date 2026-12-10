#pragma once
// [diagnostics] army_mod_label (user 2026-12-07): the text the combat DLL gives for one army (SAN14CombatDescribeArmy), drawn by the
// convenience DLL beside the flag of the army under the mouse (native_army_label.inl). Lines are separated by '\n'.
// Returns the characters written (0 = off, no such army or another version).
constexpr unsigned kArmyJournalVersion = 1;
using DescribeArmy = unsigned(__cdecl *)(unsigned version, unsigned army, wchar_t *out, unsigned capacity);
