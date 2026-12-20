// 命令行备用界面；输出序列始终按实际输出顺序显示。
#include <iomanip>
string join_numbers(const vector<long long>& values)
{
    string result;
    for (size_t i = 0; i < values.size(); ++i)
    {
        if (i)
            result += ", ";
        result += to_string(values[i]);
    }
    return result.empty() ? "（空）" : result;
}
string join_words(const vector<string>& values)
{
    string result;
    for (size_t i = 0; i < values.size(); ++i)
    {
        if (i)
            result += ", ";
        result += values[i];
    }
    return result;
}
void clear_screen()
{
#ifdef _WIN32
    HANDLE output = GetStdHandle(STD_OUTPUT_HANDLE);
    DWORD mode;
    if (GetConsoleMode(output, &mode))
    {
        SetConsoleMode(output, mode | 4);
        cout << "\033[2J\033[H";
    }
#else
    if (isatty(STDOUT_FILENO))
        cout << "\033[2J\033[H";
#endif
}
void show_level_menu(const vector<Level>& levels, const vector<int>& passed)
{
    cout << "\n  BOX LAB / 积木工坊\n  ------------------------------\n";
    for (size_t i = 0; i < levels.size(); ++i)
        cout << "  " << i + 1 << "  ["
             << (has_passed(passed, levels[i].id)                   ? "已通过"
                 : is_unlocked(levels, passed, static_cast<int>(i)) ? "可挑战"
                                                                    : "未解锁")
             << "] " << levels[i].name << '\n';
    if (!level_warnings.empty())
        cout << level_warnings;
    cout << "\n  依次通过关卡即可解锁下一关。输入 0 退出。\n\n";
}
void show_level_info(const Level& level_data)
{
    cout << "\n关卡 " << level_data.id << " / " << level_data.name << '\n'
         << level_data.description << "\n输入（" << level_data.input.size() << " 块）："
         << join_numbers(level_data.input) << "\n目标输出：" << join_numbers(level_data.target)
         << "\n空地：" << level_data.slot_count << "\n可用指令：" << join_words(level_data.allowed)
         << "\n\n";
}
void draw_game(const Simulator& sim)
{
    const State& state_data = sim.state();
    cout << "\n" << sim.level().name << "  |  已执行 " << state_data.steps << " 条指令\n";
    cout << "IN  → " << join_numbers(vector<long long>(state_data.inbox.begin(), state_data.inbox.end()))
         << '\n';
    cout << "\n       ┌───────┐    当前积木："
         << (state_data.has_hand ? to_string(state_data.hand) : "空手")
         << "\n       │  ◉ ◉  │\n       └───┬───┘\n          /|\\\n          / \\\n\n";
    cout << "空地：";
    for (size_t i = 0; i < state_data.slot_used.size(); ++i)
        cout << " [" << i << ": "
             << (state_data.slot_used[i] ? to_string(state_data.slot_value[i]) : "空") << "]";
    if (state_data.slot_used.empty())
        cout << "本关无空地";
    cout << "\nOUT → " << join_numbers(state_data.outbox) << "\n目标→ "
         << join_numbers(sim.level().target) << "\n\n";
    int arrow = state_data.status == ST_RUNNING ? state_data.pc : state_data.last_line;
    int start = max(1, arrow - 6), end = min(static_cast<int>(sim.program().size()), start + 14);
    if (start > 1)
        cout << "       ...\n";
    for (int i = start; i <= end; ++i)
        cout << (i == arrow ? "  > " : "    ") << setw(4) << i << "  " << sim.program()[i - 1] << '\n';
    if (end < static_cast<int>(sim.program().size()))
        cout << "       ...\n";
}
void show_result(const Simulator& sim)
{
    cout << "\n结果：" << sim.result_text() << "\n原因：" << sim.state().message << "\n已执行："
         << sim.state().steps << " 条\n实际输出：" << join_numbers(sim.state().outbox) << "\n目标输出："
         << join_numbers(sim.level().target) << "\n\n";
}
