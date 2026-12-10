// [game_flow] auto-commands pure policy runner (2026-12-08): runs auto_commands_fixture.inl, which until now was only compiled.
#include "auto_commands_fixture.inl"
int main() {
    auto_commands_policy_tests();
    puts("{\"status\":\"auto_commands_policy_fixture_passed\",\"game_launched\":false}");
    return 0;
}
