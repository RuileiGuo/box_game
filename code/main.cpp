// C++11 机器人虚拟机。界面与 OJ 共用；这里只计算状态，不打印提示。
#include <iostream>
#include <string>
#include <vector>
#include <deque>
#include <sstream>
#include <limits>
#include <cctype>
#include <algorithm>
using namespace std;
struct Level
{
    int id;
    string name;              // 关卡名
    string description;       // 任务说明
    vector<long long> input;  // 输入传送带
    vector<long long> target; // 目标输出序列
    int slot_count;           // 空地数量（编号 0 ~ slot_count - 1）
    vector<string> allowed;   // 本关可用指令集
};

vector<string> instruction_names()
{
    return {"inbox", "outbox", "copyfrom", "copyto", "add", "sub", "jump", "jumpifzero"};
}

const int BUILTIN_LEVEL_COUNT = 4;

// 取内置关卡，id 从 1 开始；不存在返回 false
bool get_builtin_level(int id, Level& level_data)
{
    level_data = Level();
    level_data.id = id;
    if (id < 1 || id > BUILTIN_LEVEL_COUNT)
        return false;
    if (id == 1)
    {
        level_data.name = "搬运工";
        level_data.description = "让机器人取出输入序列上的每个积木放入输出序列中";
        level_data.input = {1, 2};
        level_data.target = {1, 2};
        level_data.slot_count = 0;
        level_data.allowed = {"inbox", "outbox"};
        return true;
    }
    if (id == 2)
    {
        level_data.name = "互减";
        level_data.description =
            "对于输入序列中的每两个东西，先把第1个减去第2个，并把结果放在输出序列中，"
            "然后把第2个减去第1个，再把结果放在输出序列中，重复";
        level_data.input = {3, 9, 5, 1, -2, -2, 9, -9};
        level_data.target = {-6, 6, 4, -4, 0, 0, 18, -18};
        level_data.slot_count = 3;
        level_data.allowed = instruction_names();
        return true;
    }
    if (id == 3)
    {
        level_data.name = "找相等";
        level_data.description = "从输入序列中依次取2个数字，如果相等则将其中一个输出，否则扔掉。"
                                 "重复这个过程直到输入传送带为空";
        level_data.input = {6, 2, 7, 7, -9, 3, -3, -3};
        level_data.target = {7, -3};
        level_data.slot_count = 3;
        level_data.allowed = instruction_names();
        return true;
    }
    if (id == 4)
    { // 自由创新关卡（可自行替换）
        level_data.name = "零结尾求和";
        level_data.description =
            "输入由若干段数字组成，每段以 0 结尾。对每一段求和并输出（0 本身不计入）";
        level_data.input = {3, 5, 0, -2, 4, 1, 0, 0};
        level_data.target = {8, 3, 0};
        level_data.slot_count = 3;
        level_data.allowed = instruction_names();
        return true;
    }
    return false;
}

string trim(const string& s)
{
    size_t left = 0;
    size_t right = s.size();
    while (left < right && isspace(static_cast<unsigned char>(s[left])))
        ++left;
    while (left < right && isspace(static_cast<unsigned char>(s[right - 1])))
        --right;
    return s.substr(left, right - left);
}
vector<string> split_words(const string& s)
{
    istringstream input(s);
    vector<string> words;
    string word;
    while (input >> word)
        words.push_back(word);
    return words;
}
// 累积绝对值前检查，不依赖溢出后的结果；正确接受 LLONG_MIN 和任意前导零。
bool read_integer(const string& s, long long& value)
{
    if (s.empty())
        return false;
    size_t i = 0;
    bool negative = s[0] == '-';
    if (s[0] == '+' || s[0] == '-')
        ++i;
    if (i == s.size())
        return false;
    unsigned long long max_value = static_cast<unsigned long long>(numeric_limits<long long>::max());
    unsigned long long limit = max_value + (negative ? 1ULL : 0ULL), number = 0;
    for (; i < s.size(); ++i)
    {
        if (s[i] < '0' || s[i] > '9')
            return false;
        unsigned digit = static_cast<unsigned>(s[i] - '0');
        if (number > (limit - digit) / 10)
            return false;
        number = number * 10 + digit;
    }
    if (negative && number == max_value + 1ULL)
        value = numeric_limits<long long>::min();
    else
        value = negative ? -static_cast<long long>(number) : static_cast<long long>(number);
    return true;
}
int operand_count(const string& cmd)
{
    if (cmd == "inbox" || cmd == "outbox")
        return 0;
    if (cmd == "copyto" || cmd == "copyfrom" || cmd == "add" || cmd == "sub" || cmd == "jump" ||
        cmd == "jumpifzero")
        return 1;
    return -1;
}
const size_t MAX_PROGRAM_LINES = 100000;
const size_t MAX_LINE_BYTES = 4096;
const size_t MAX_PROGRAM_BYTES = 4 * 1024 * 1024;
// 有上限的逐行读取，避免异常文件让内存无限增长。
bool read_line_with_limit(istream& in, string& line, size_t limit = MAX_LINE_BYTES)
{
    line.clear();
    char ch;
    while (in.get(ch))
    {
        if (ch == '\n')
            return true;
        if (line.size() >= limit)
        {
            in.setstate(ios::failbit);
            return false;
        }
        line += ch;
    }
    return !line.empty();
}
void remove_bom(string& s)
{
    if (s.compare(0, 3, "\xEF\xBB\xBF") == 0)
        s.erase(0, 3);
}
// 缺少的指令保留为空行，到真正执行时才报 Error；strict 用于 GUI 文件格式检查。
bool read_program(istream& in, vector<string>& program, bool strict = false)
{
    program.clear();
    string line;
    if (!read_line_with_limit(in, line))
        return false;
    remove_bom(line);
    long long count;
    if (!read_integer(trim(line), count) || count < 0 ||
        count > static_cast<long long>(MAX_PROGRAM_LINES))
        return false;
    vector<string> result;
    size_t bytes = 0;
    for (long long i = 0; i < count; ++i)
    {
        if (!read_line_with_limit(in, line))
        {
            if (!in.eof() || strict)
                return false;
            line.clear();
        }
        bytes += line.size();
        if (bytes > MAX_PROGRAM_BYTES)
            return false;
        result.push_back(line);
    }
    if (strict)
    {
        while (read_line_with_limit(in, line))
            if (!trim(line).empty())
                return false;
        if (!in.eof())
            return false;
    }
    program.swap(result);
    return true;
}

enum Status
{
    ST_RUNNING,
    ST_FINISHED,
    ST_ERROR
};
struct State
{
    deque<long long> inbox;
    vector<long long> outbox;
    vector<bool> slot_used;
    vector<long long> slot_value;
    bool has_hand;
    long long hand;
    int pc, last_line;
    long long steps;
    Status status;
    int error_line;
    bool timeout;
    string message;
};

class Simulator
{
    Level level_data;
    vector<string> code;
    State state_data;
    long long step_limit;
    void finish(const string& message)
    {
        state_data.status = ST_FINISHED;
        state_data.message = message;
    }
    void error(const string& message)
    {
        state_data.status = ST_ERROR;
        state_data.error_line = state_data.pc;
        state_data.message = message;
    }

public:
    Simulator(const Level& level, const vector<string>& program)
        : level_data(level), code(program), step_limit(1000000)
    {
        reset();
    }
    // 0 表示不限步数（OJ 保证没有死循环）；交互游戏仍设置为 5000。
    void set_step_limit(long long limit)
    {
        step_limit = limit >= 0 ? limit : 1;
    }
    void reset()
    {
        state_data = State();
        state_data.inbox.assign(level_data.input.begin(), level_data.input.end());
        state_data.pc = 1;
        state_data.status = ST_RUNNING;
        if (level_data.slot_count < 0 || level_data.slot_count > 1000 || code.size() > MAX_PROGRAM_LINES)
        {
            error("关卡或程序超过容量限制");
            return;
        }
        state_data.slot_used.assign(level_data.slot_count, false);
        state_data.slot_value.assign(level_data.slot_count, 0);
        if (code.empty())
            finish("程序为空");
    }
    void step()
    {
        if (state_data.status != ST_RUNNING)
            return;
        if (state_data.pc > static_cast<int>(code.size()))
        {
            finish("指令执行完成");
            return;
        }
        if (step_limit > 0 && state_data.steps >= step_limit)
        {
            state_data.timeout = true;
            finish("达到执行步数上限，已停止；请检查循环");
            return;
        }
        state_data.last_line = state_data.pc;
        vector<string> words = split_words(code[state_data.pc - 1]);
        if (words.empty())
        {
            error("执行到空指令");
            return;
        }
        const string& cmd = words[0];
        int arg_count = operand_count(cmd);
        if (arg_count < 0)
        {
            error("未定义的指令：" + cmd);
            return;
        }
        if (find(level_data.allowed.begin(), level_data.allowed.end(), cmd) == level_data.allowed.end())
        {
            error("本关不可使用：" + cmd);
            return;
        }
        if (words.size() != static_cast<size_t>(arg_count + 1))
        {
            error("操作数数量不正确");
            return;
        }
        long long x = 0;
        if (arg_count && !read_integer(words[1], x))
        {
            error("操作数必须是范围内的整数");
            return;
        }
        int next = state_data.pc + 1;
        if (cmd == "inbox")
        {
            if (state_data.inbox.empty())
            {
                finish("输入传送带已空");
                return;
            }
            state_data.hand = state_data.inbox.front();
            state_data.inbox.pop_front();
            state_data.has_hand = true;
        }
        else if (cmd == "jump" || cmd == "jumpifzero")
        {
            // 即使条件不成立，也要验证跳转目标。
            if (x < 1 || x > static_cast<long long>(code.size()))
            {
                error("跳转目标不存在");
                return;
            }
            if (cmd == "jumpifzero" && !state_data.has_hand)
            {
                error("机器人手中没有积木");
                return;
            }
            if (cmd == "jump" || state_data.hand == 0)
                next = static_cast<int>(x);
        }
        else if (cmd == "outbox")
        {
            if (!state_data.has_hand)
            {
                error("机器人手中没有积木");
                return;
            }
            state_data.outbox.push_back(state_data.hand);
            state_data.has_hand = false;
        }
        else
        {
            if (cmd != "copyfrom" && !state_data.has_hand)
            {
                error("机器人手中没有积木");
                return;
            }
            if (x < 0 || x >= level_data.slot_count)
            {
                error("空地编号不存在");
                return;
            }
            size_t slot = static_cast<size_t>(x);
            if (cmd != "copyto" && !state_data.slot_used[slot])
            {
                error("空地上没有积木");
                return;
            }

            if (cmd == "copyto")
            {
                state_data.slot_used[slot] = true;
                state_data.slot_value[slot] = state_data.hand;
            }
            else if (cmd == "copyfrom")
            {
                state_data.hand = state_data.slot_value[slot];
                state_data.has_hand = true;
            }
            else
            {
                long long hand = state_data.hand;
                long long value = state_data.slot_value[slot];
                const long long hi = numeric_limits<long long>::max();
                const long long lo = numeric_limits<long long>::min();
                bool overflow;
                if (cmd == "add")
                {
                    overflow = (value > 0 && hand > hi - value) || (value < 0 && hand < lo - value);
                }
                else
                {
                    overflow = (value > 0 && hand < lo + value) || (value < 0 && hand > hi + value);
                }
                if (overflow)
                {
                    error("积木数值超出 64 位整数范围");
                    return;
                }
                if (cmd == "add")
                    state_data.hand += value;
                else
                    state_data.hand -= value;
            }
        }
        ++state_data.steps;
        state_data.pc = next;
        if (state_data.pc > static_cast<int>(code.size()))
            finish("指令执行完成");
    }
    void run()
    {
        while (state_data.status == ST_RUNNING)
            step();
    }
    bool passed_level() const
    {
        return state_data.status == ST_FINISHED && !state_data.timeout &&
               state_data.outbox == level_data.target;
    }
    string result_text() const
    {
        if (state_data.status == ST_ERROR)
            return "Error on instruction " + to_string(state_data.error_line);
        return passed_level() ? "Success" : "Fail";
    }
    const State& state() const
    {
        return state_data;
    }
    const Level& level() const
    {
        return level_data;
    }
    const vector<string>& program() const
    {
        return code;
    }
};
#ifndef GAME_BUILD
int main()
{
    string line;
    long long id;
    Level level;
    vector<string> program;
    if (!read_line_with_limit(cin, line))
    {
        cout << "Fail\n";
        return 0;
    }
    remove_bom(line);
    if (!read_integer(trim(line), id) || id < 1 || id > 3 ||
        !get_builtin_level(static_cast<int>(id), level) || !read_program(cin, program))
    {
        cout << "Fail\n";
        return 0;
    }
    Simulator sim(level, program);
    sim.set_step_limit(0); // OJ 保证程序终止，不能用任意步数阈值提前判 Fail。
    sim.run();
    cout << sim.result_text() << '\n';
}
#endif
