// ★【B 请注意】这是 A 给你的临时版 core.cpp：功能完整，可以直接运行游戏。
// ★ 请不要修改它。A 写完正式版后会发给你，到时直接替换这个文件（见《B的任务说明》第 7 步）。

// *********************************************************************
// 参考实现（仅供 A 对照和对拍，不要放进最终提交的 code/ 文件夹）
//
// 用途：
//   1) A 写自己的 src/core.cpp 卡住时，对照着看思路；
//   2) 对拍：把本文件和 A 的版本分别编译成两个 OJ 程序，喂同样的随机输入，比较输出；
//   3) A 写完之前，B 可以临时把本文件复制为 src/core.cpp 来调试界面。
// 正式提交的 core.cpp / main.cpp 必须是 A 自己写的版本。
// *********************************************************************
// =====================================================================
// core.cpp —— 机器人模拟核心（关卡数据 + 指令解析 + 逐步模拟 + 结果判定）
//
// 本文件不做任何界面输出，只负责逻辑，游戏版和 OJ 版共用这一份代码。
//
// 用法：
//   1) OJ 提交：把本文件原样复制为 code/main.cpp 提交即可。
//      文件末尾的 main() 会读入「关卡号 + 机器人程序」，输出一行结果。
//   2) 游戏工程：在 game.cpp 开头写
//          #define GAME_BUILD
//          #include "core.cpp"
//      这样末尾的 OJ main() 不会被编译，游戏用自己的 main()。
//
// 只使用 C++11 特性，避免 OJ 编译器版本问题。
// =====================================================================
#include <iostream>
#include <string>
#include <vector>
#include <deque>
#include <cctype>
using namespace std;

// ============================ 关卡 ============================
struct Level {
    int id;
    string name;              // 关卡名
    string description;       // 任务说明
    vector<long long> input;  // 输入传送带
    vector<long long> target; // 目标输出序列
    int slotCount;            // 空地数量（编号 0 ~ slotCount-1）
    vector<string> allowed;   // 本关可用指令集
};

vector<string> allInstructionNames() {
    vector<string> v;
    v.push_back("inbox");   v.push_back("outbox");
    v.push_back("copyfrom"); v.push_back("copyto");
    v.push_back("add");     v.push_back("sub");
    v.push_back("jump");    v.push_back("jumpifzero");
    return v;
}

const int BUILTIN_LEVEL_COUNT = 4;

// 取内置关卡，id 从 1 开始；不存在返回 false
bool getBuiltinLevel(int id, Level& lv) {
    lv = Level();
    lv.id = id;
    if (id == 1) {
        lv.name = "搬运工";
        lv.description = "让机器人取出输入序列上的每个积木放入输出序列中";
        lv.input = {1, 2};
        lv.target = {1, 2};
        lv.slotCount = 0;
        lv.allowed = {"inbox", "outbox"};
        return true;
    }
    if (id == 2) {
        lv.name = "互减";
        lv.description = "对于输入序列中的每两个东西，先把第1个减去第2个，并把结果放在输出序列中，"
                         "然后把第2个减去第1个，再把结果放在输出序列中，重复";
        lv.input = {3, 9, 5, 1, -2, -2, 9, -9};
        lv.target = {-6, 6, 4, -4, 0, 0, 18, -18};
        lv.slotCount = 3;
        lv.allowed = allInstructionNames();
        return true;
    }
    if (id == 3) {
        lv.name = "找相等";
        lv.description = "从输入序列中依次取2个数字，如果相等则将其中一个输出，否则扔掉。"
                         "重复这个过程直到输入传送带为空";
        lv.input = {6, 2, 7, 7, -9, 3, -3, -3};
        lv.target = {7, -3};
        lv.slotCount = 3;
        lv.allowed = allInstructionNames();
        return true;
    }
    if (id == 4) { // 自由创新关卡（可自行替换）
        lv.name = "零结尾求和";
        lv.description = "输入由若干段数字组成，每段以 0 结尾。对每一段求和并输出（0 本身不计入）";
        lv.input = {3, 5, 0, -2, 4, 1, 0, 0};
        lv.target = {8, 3, 0};
        lv.slotCount = 3;
        lv.allowed = allInstructionNames();
        return true;
    }
    return false;
}

// ============================ 文本工具 ============================
string trimSpace(const string& s) {
    size_t b = 0, e = s.size();
    while (b < e && isspace((unsigned char)s[b])) b++;
    while (e > b && isspace((unsigned char)s[e - 1])) e--;
    return s.substr(b, e - b);
}

// 按空白字符切分（空格、Tab、\r 都算）
vector<string> splitWords(const string& s) {
    vector<string> words;
    string cur;
    for (size_t i = 0; i < s.size(); i++) {
        if (isspace((unsigned char)s[i])) {
            if (!cur.empty()) { words.push_back(cur); cur.clear(); }
        } else {
            cur += s[i];
        }
    }
    if (!cur.empty()) words.push_back(cur);
    return words;
}

// 严格整数解析：可选正负号 + 至少一位数字，不允许其他字符
bool parseInteger(const string& s, long long& value) {
    size_t i = 0;
    bool negative = false;
    if (i < s.size() && (s[i] == '+' || s[i] == '-')) {
        negative = (s[i] == '-');
        i++;
    }
    if (i == s.size()) return false;
    if (s.size() - i > 18) return false; // 太长视为非法，防止溢出
    long long v = 0;
    for (; i < s.size(); i++) {
        if (!isdigit((unsigned char)s[i])) return false;
        v = v * 10 + (s[i] - '0');
    }
    value = negative ? -v : v;
    return true;
}

// 指令需要的操作数个数；未定义指令返回 -1
int operandCount(const string& op) {
    if (op == "inbox" || op == "outbox") return 0;
    if (op == "add" || op == "sub" || op == "copyto" || op == "copyfrom" ||
        op == "jump" || op == "jumpifzero") return 1;
    return -1;
}

// 从输入流读取机器人程序：第一行 M，接下来 M 行每行一条指令
// 行内容原样保存，到执行时才检查是否合法
bool readProgram(istream& in, vector<string>& program) {
    program.clear();
    long long m;
    if (!(in >> m) || m < 0) return false;
    string rest;
    getline(in, rest); // 吃掉 M 所在行的剩余部分
    for (long long i = 0; i < m; i++) {
        string line;
        if (!getline(in, line)) line = "";
        program.push_back(line);
    }
    return true;
}

// ============================ 模拟器 ============================
enum Status { ST_RUNNING, ST_FINISHED, ST_ERROR };

struct State {
    deque<long long> inbox;    // 输入传送带（front 为下一个积木）
    vector<long long> outbox;  // 输出传送带（按放入顺序）
    vector<bool> slotHas;      // 每块空地上是否有积木
    vector<long long> slotVal; // 每块空地上积木的数字
    bool hasHand;              // 机器人手上是否有当前积木
    long long hand;            // 当前积木的数字
    int pc;                    // 下一条要执行的指令编号（从 1 开始）
    int lastLine;              // 上一步执行的指令编号（界面高亮用，0 表示还没执行）
    long long steps;           // 已成功执行的指令数
    Status status;
    int errorLine;             // 出错的指令编号
    bool timeout;              // 是否因超过最大步数而终止
    string message;            // 结束原因 / 错误原因（给界面展示用）
};

class Simulator {
public:
    Simulator(const Level& level, const vector<string>& program)
        : lv(level), code(program), stepLimit(1000000) {
        reset();
    }

    // 设置最大执行步数（默认 100 万）。超过后视为死循环，按 Fail 结束。
    // 游戏里连续演示时可以调小，比如 setStepLimit(5000)。
    void setStepLimit(long long limit) { stepLimit = limit; }

    void reset() {
        st.inbox.assign(lv.input.begin(), lv.input.end());
        st.outbox.clear();
        st.slotHas.assign(lv.slotCount, false);
        st.slotVal.assign(lv.slotCount, 0);
        st.hasHand = false;
        st.hand = 0;
        st.pc = 1;
        st.lastLine = 0;
        st.steps = 0;
        st.status = ST_RUNNING;
        st.errorLine = 0;
        st.timeout = false;
        st.message = "";
        if (code.empty()) finish("程序为空");
    }

    // 执行一条指令
    void step() {
        if (st.status != ST_RUNNING) return;
        if (st.steps >= stepLimit) {
            st.timeout = true;
            finish("超过最大执行步数，可能是死循环");
            return;
        }
        int n = (int)code.size();
        if (st.pc < 1 || st.pc > n) { finish("指令执行完成"); return; }

        int line = st.pc;
        st.lastLine = line;
        vector<string> tok = splitWords(code[line - 1]);

        if (tok.empty())                    { error(line, "空指令"); return; }
        const string op = tok[0];
        int need = operandCount(op);
        if (need < 0)                       { error(line, "未定义的指令 " + op); return; }
        if (!isAllowed(op))                 { error(line, "本关不能使用指令 " + op); return; }
        if ((int)tok.size() - 1 != need)    { error(line, "操作数数量错误"); return; }
        long long x = 0;
        if (need == 1 && !parseInteger(tok[1], x)) { error(line, "操作数不是整数"); return; }

        int next = line + 1;
        if (op == "inbox") {
            if (st.inbox.empty()) { finish("输入传送带已空"); return; }
            st.hand = st.inbox.front();
            st.inbox.pop_front();
            st.hasHand = true;
        } else if (op == "outbox") {
            if (!st.hasHand) { error(line, "没有当前积木"); return; }
            st.outbox.push_back(st.hand);
            st.hasHand = false;
        } else if (op == "add" || op == "sub") {
            if (!st.hasHand)      { error(line, "没有当前积木"); return; }
            if (!slotExists(x))   { error(line, "空地不存在"); return; }
            if (!st.slotHas[x])   { error(line, "空地上没有积木"); return; }
            if (op == "add") st.hand += st.slotVal[x];
            else             st.hand -= st.slotVal[x];
        } else if (op == "copyto") {
            if (!st.hasHand)      { error(line, "没有当前积木"); return; }
            if (!slotExists(x))   { error(line, "空地不存在"); return; }
            st.slotHas[x] = true;
            st.slotVal[x] = st.hand;
        } else if (op == "copyfrom") {
            if (!slotExists(x))   { error(line, "空地不存在"); return; }
            if (!st.slotHas[x])   { error(line, "空地上没有积木"); return; }
            st.hand = st.slotVal[x];
            st.hasHand = true;
        } else if (op == "jump") {
            if (x < 1 || x > n)   { error(line, "跳转目标不存在"); return; }
            next = (int)x;
        } else if (op == "jumpifzero") {
            if (x < 1 || x > n)   { error(line, "跳转目标不存在"); return; }
            if (!st.hasHand)      { error(line, "没有当前积木"); return; }
            if (st.hand == 0) next = (int)x;
        }

        st.steps++;
        st.pc = next;
        if (st.pc > n) finish("指令执行完成");
    }

    // 一直运行到结束（死循环会在达到步数上限时停下）
    void run() {
        while (st.status == ST_RUNNING) step();
    }

    bool isSuccess() const {
        return st.status == ST_FINISHED && !st.timeout && st.outbox == lv.target;
    }

    // OJ 要求的一行结果
    string resultText() const {
        if (st.status == ST_ERROR) return "Error on instruction " + to_string(st.errorLine);
        return isSuccess() ? "Success" : "Fail";
    }

    const State& state() const { return st; }
    const Level& level() const { return lv; }
    const vector<string>& program() const { return code; }

private:
    Level lv;
    vector<string> code;
    long long stepLimit;
    State st;

    bool isAllowed(const string& op) const {
        for (size_t i = 0; i < lv.allowed.size(); i++)
            if (lv.allowed[i] == op) return true;
        return false;
    }
    bool slotExists(long long x) const { return x >= 0 && x < lv.slotCount; }
    void finish(const string& why) { st.status = ST_FINISHED; st.message = why; }
    void error(int line, const string& why) {
        st.status = ST_ERROR;
        st.errorLine = line;
        st.message = why;
    }
};

// ============================ OJ 入口 ============================
#ifndef GAME_BUILD
int main() {
    int levelId;
    if (!(cin >> levelId)) return 0;
    Level lv;
    if (!getBuiltinLevel(levelId, lv)) { cout << "Fail" << endl; return 0; }
    vector<string> program;
    readProgram(cin, program);
    Simulator sim(lv, program);
    sim.run();
    cout << sim.resultText() << endl;
    return 0;
}
#endif
