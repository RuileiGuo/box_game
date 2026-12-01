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
#include <windows.h>        // SetConsoleOutputCP / Sleep
#else
#include <unistd.h>         // usleep
#endif

#define GAME_BUILD          // 屏蔽 core.cpp 末尾给 OJ 用的 main()
#include "core.cpp"         // A：模拟器核心
#include "levelfile.cpp"    // A：关卡列表
#include "progress.cpp"     // B：存档
#include "input.cpp"        // B：输入
#include "render.cpp"       // B：显示

// 暂停 ms 毫秒（连续模拟时用）
void sleepMs(int ms) {
#ifdef _WIN32
    Sleep(ms);
#else
    usleep(ms * 1000);
#endif
}

// 玩一局：返回是否通关
bool playLevel(const Level& lv) {
    clearScreen();
    showLevelInfo(lv);

    // 1. 选择程序输入方式
    vector<string> program;
    int way = readIntInRange("请选择程序输入方式（1 键盘输入，2 从文件读取）：", 1, 2);
    bool ok = (way == 1) ? readProgramFromKeyboard(program) : readProgramFromFile(program);
    if (!ok) {
        waitEnter("读取程序失败，按回车返回选关页面...");
        return false;
    }

    // 2. 选择运行方式
    int mode = readIntInRange("请选择运行方式（1 单步：每按一次回车执行一条，2 连续自动执行）：", 1, 2);

    // 3. 逐步模拟，每一步之后重画界面
    Simulator sim(lv, program);
    sim.setStepLimit(5000);   // 防止死循环时演示停不下来clash
    clearScreen();
    drawGame(sim);
    while (sim.state().status == ST_RUNNING) {
        if (mode == 1) waitEnter("按回车执行下一条...");
        else sleepMs(300);
        sim.step();
        clearScreen();
        drawGame(sim);
    }

    // 4. 显示结果
    showResult(sim);
    waitEnter("按回车返回选关页面...");
    return sim.isSuccess();
}

int main() {
#ifdef _WIN32
    
    // SetConsoleOutputCP(65001);
    // SetConsoleCP(65001);
#endif
    vector<Level> levels = getAllLevels();
    vector<int> passedIds = loadProgress();

    while (true) {
        clearScreen();
        showLevelMenu(levels, passedIds);
        int choice = readIntInRange("请输入关卡编号（0 退出）：", 0, (int)levels.size());
        if (choice == 0) break;

        int index = choice - 1;
        if (!isUnlocked(levels, passedIds, index)) {
            waitEnter("该关卡尚未解锁，请先通过前一关。按回车继续...");
            continue;
        }
        if (playLevel(levels[index])) markPassed(passedIds, levels[index].id);
    }
    cout << "再见！" << endl;
    return 0;
}
