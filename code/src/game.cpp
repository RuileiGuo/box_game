// =====================================================================
// game.cpp —— 游戏主程序（负责人：B）
//
// 编译（只编译这一个文件！其他 .cpp 都通过 #include 拼进来）：
//     g++ -std=c++11 -O2 game.cpp -o game
// 在 IDE 里建工程时，工程中只放 game.cpp。
// =====================================================================
// 注意：系统头文件必须放在本项目 .cpp 之前。
// 否则 C++17 模式下 std::byte 会与 windows.h 里的 byte typedef 冲突。
#ifdef _WIN32
#define NOMINMAX
#include <windows.h> // SetConsoleOutputCP / Sleep
#else
#include <unistd.h> // usleep
#endif

#define GAME_BUILD       // 屏蔽 core.cpp 末尾给 OJ 用的 main()
#include "core.cpp"      // A：模拟器核心
#include "levelfile.cpp" // A：关卡列表
#include "progress.cpp"  // B：存档
#include "input.cpp"     // B：输入
#include "render.cpp"    // B：显示

// 暂停 ms 毫秒（连续模拟时用）
void sleep_ms(int ms)
{
#ifdef _WIN32
    Sleep(ms);
#else
    usleep(ms * 1000);
#endif
}

// 玩一局：返回是否通关
bool play_level(const Level& level_data, vector<int>& passed_ids)
{
    clear_screen();
    show_level_info(level_data);

    // 1. 选择程序输入方式
    vector<string> program;
    int way = read_choice("请选择程序输入方式（1 键盘输入，2 从文件读取）：", 1, 2);
    bool ok = (way == 1) ? read_keyboard_program(program) : read_file_program(program);
    if (!ok)
    {
        wait_enter("读取程序失败，按回车返回选关页面...");
        return false;
    }

    // 2. 选择运行方式
    int mode = read_choice("请选择运行方式（1 单步：每按一次回车执行一条，2 连续自动执行）：", 1, 2);

    // 3. 逐步模拟，每一步之后重画界面
    Simulator sim(level_data, program);
    sim.set_step_limit(5000); // 防止死循环时演示停不下来
    clear_screen();
    draw_game(sim);
    while (sim.state().status == ST_RUNNING)
    {
        if (mode == 1)
            wait_enter("按回车执行下一条...");
        else
            sleep_ms(300);
        sim.step();
        clear_screen();
        draw_game(sim);
    }

    // 4. 显示结果
    show_result(sim);
    if (sim.passed_level())
    {
        mark_passed(passed_ids, level_data.id);
        if (!progress_message.empty())
            cout << progress_message << endl;
    }
    wait_enter("按回车返回选关页面...");
    return sim.passed_level();
}

int main()
{
#ifdef _WIN32

    SetConsoleOutputCP(65001);
    SetConsoleCP(65001);
#endif
    vector<Level> levels = load_levels();
    vector<int> passed_ids = load_progress();

    while (true)
    {
        clear_screen();
        show_level_menu(levels, passed_ids);
        int choice = read_choice("请输入关卡编号（0 退出）：", 0, (int)levels.size());
        if (choice == 0)
            break;

        int index = choice - 1;
        if (!is_unlocked(levels, passed_ids, index))
        {
            wait_enter("该关卡尚未解锁，请先通过前一关。按回车继续...");
            continue;
        }
        play_level(levels[index], passed_ids);
    }
    cout << "再见！" << endl;
    return 0;
}
