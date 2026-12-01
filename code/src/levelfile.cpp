// =====================================================================
// levelfile.cpp —— 关卡列表（负责人：A）
//
// 对外接口：
//   vector<Level> getAllLevels();
//       返回游戏里所有关卡，顺序就是选关菜单的顺序，也是解锁顺序。
//
// 当前版本：只返回内置的 1~4 关。
// TODO(A)：扩展功能「关卡配置」——从 levels/ 目录读关卡数据文件，追加到列表末尾。
//          不需要改这个函数的签名，B 那边不用跟着改。
//
// 依赖：core.cpp（必须在本文件之前被 #include）
// =====================================================================
#include <vector>
using namespace std;

vector<Level> getAllLevels() {
    vector<Level> levels;
    for (int id = 1; id <= BUILTIN_LEVEL_COUNT; id++) {
        Level lv;
        if (getBuiltinLevel(id, lv)) levels.push_back(lv);
    }
    // TODO(A)：在这里追加从关卡文件读入的自定义关卡
    return levels;
}
