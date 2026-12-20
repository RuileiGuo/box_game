#define GAME_BUILD
#include "../src/core.cpp"
#include <fstream>
#include <random>
#include <cstdlib>
int checks = 0;
void check(bool ok, const string& name)
{
    ++checks;
    if (!ok)
    {
        cerr << "FAIL: " << name << '\n';
        exit(1);
    }
}
vector<string> lines(const string& s)
{
    vector<string> v;
    istringstream in(s);
    string line;
    while (getline(in, line))
        v.push_back(line);
    return v;
}
Simulator execute(int id, const string& s, long long limit = 1000)
{
    Level level_data;
    get_builtin_level(id, level_data);
    Simulator sim(level_data, lines(s));
    sim.set_step_limit(limit);
    sim.run();
    return sim;
}
void expect(int id, const string& s, const string& result)
{
    check(execute(id, s).result_text() == result, "L" + to_string(id) + " / " + s + " => " + result);
}
// 独立的小型参照机：只用于随机小整数测试，不与 Simulator 共用状态或解析器。
string reference(const Level& level_data, const vector<string>& p)
{
    vector<long long> output, slots(level_data.slot_count, 0);
    vector<int> valid(level_data.slot_count, 0);
    long long hand = 0;
    bool has = false;
    size_t input = 0;
    int pc = 0, count = 0;
    while (pc < static_cast<int>(p.size()))
    {
        if (count == 40)
            return "Fail";
        int line = pc + 1;
        istringstream row(p[pc]);
        string cmd, arg, extra;
        row >> cmd;
        bool hasArg = static_cast<bool>(row >> arg), hasExtra = static_cast<bool>(row >> extra);
        bool operand = cmd == "add" || cmd == "sub" || cmd == "copyto" || cmd == "copyfrom" ||
                       cmd == "jump" || cmd == "jumpifzero";
        bool fail = cmd.empty() ||
                    find(level_data.allowed.begin(), level_data.allowed.end(), cmd) ==
                        level_data.allowed.end() ||
                    hasExtra || hasArg != operand;
        long long x = 0;
        if (operand)
        {
            istringstream value(arg);
            char tail;
            if (!(value >> x) || (value >> tail))
                fail = true;
        }
        if (!fail && cmd != "inbox" && cmd != "jump" && cmd != "copyfrom" && !has)
            fail = true;
        if (!fail && operand)
        {
            if (cmd == "jump" || cmd == "jumpifzero")
            {
                if (x < 1 || x > static_cast<long long>(p.size()))
                    fail = true;
            }
            else if (x < 0 || x >= level_data.slot_count || (cmd != "copyto" && !valid[x]))
                fail = true;
        }
        if (fail)
            return "Error on instruction " + to_string(line);
        ++pc;
        if (cmd == "inbox")
        {
            if (input == level_data.input.size())
                break;
            hand = level_data.input[input++];
            has = true;
        }
        else if (cmd == "outbox")
        {
            output.push_back(hand);
            has = false;
        }
        else if (cmd == "copyto")
        {
            slots[x] = hand;
            valid[x] = 1;
        }
        else if (cmd == "copyfrom")
        {
            hand = slots[x];
            has = true;
        }
        else if (cmd == "add")
            hand += slots[x];
        else if (cmd == "sub")
            hand -= slots[x];
        else if (cmd == "jump" || (cmd == "jumpifzero" && hand == 0))
            pc = static_cast<int>(x) - 1;
        ++count;
    }
    return output == level_data.target ? "Success" : "Fail";
}
int main()
{
    const long long hi = numeric_limits<long long>::max(), lo = numeric_limits<long long>::min();
    long long n;
    check(read_integer(to_string(hi), n) && n == hi, "LLONG_MAX");
    check(read_integer(to_string(lo), n) && n == lo, "LLONG_MIN");
    check(read_integer("+00000000000000000000000000000001", n) && n == 1, "leading zero");
    check(read_integer("-0", n) && n == 0, "negative zero");
    const char* bad[] = {"",
                         "+",
                         "-",
                         "1x",
                         "1.2",
                         "1 2",
                         " 1",
                         "1 ",
                         "--1",
                         "++1",
                         "9223372036854775808",
                         "-9223372036854775809",
                         "中文"};
    for (size_t i = 0; i < sizeof(bad) / sizeof(bad[0]); ++i)
        check(!read_integer(bad[i], n), string("invalid integer ") + bad[i]);
    check(trim(" \t你好 \r") == "你好", "UTF8 whitespace");
    for (int id = 1; id <= 4; ++id)
    {
        ifstream in(("programs/level" + to_string(id) + ".txt").c_str());
        vector<string> p;
        Level level_data;
        get_builtin_level(id, level_data);
        check(read_program(in, p, true), "read solution");
        Simulator sim(level_data, p);
        sim.run();
        check(sim.passed_level(), "solve " + to_string(id));
        long long steps = sim.state().steps;
        sim.step();
        sim.run();
        check(sim.state().steps == steps, "finished no op");
        sim.reset();
        check(sim.state().steps == 0 && !sim.state().has_hand &&
                  sim.state().inbox.size() == level_data.input.size(),
              "reset");
        sim.run();
        check(sim.passed_level(), "replay");
    }
    expect(1, "inbox\noutbox\ninbox\noutbox", "Success");
    expect(1, "inbox\noutbox", "Fail");
    expect(1, "", "Fail");
    expect(1, "outbox", "Error on instruction 1");
    expect(1, "inbox\noutbox\ninbox\noutbox\nfoo", "Error on instruction 5");
    expect(1, "inbox\noutbox\ninbox\noutbox\ninbox\nfoo", "Success");
    const char* invalid[] = {"inbox 1",
                             "inbox a",
                             "Inbox",
                             "outbox 0",
                             "add",
                             "add 1 2",
                             "sub abc",
                             "copyto 1.2",
                             "jump 1x",
                             "jump 9223372036854775808",
                             "jump -9223372036854775809",
                             "",
                             "# comment"};
    for (size_t i = 0; i < sizeof(invalid) / sizeof(invalid[0]); ++i)
        expect(2, string("inbox\n") + invalid[i] + "\n", "Error on instruction 2");
    expect(1, "inbox\nadd 0", "Error on instruction 2");
    expect(1, "jump 1", "Error on instruction 1");
    const char* needsHand[] = {"outbox", "copyto 0", "add 0", "sub 0", "jumpifzero 1"};
    for (size_t i = 0; i < 5; ++i)
        expect(2, needsHand[i], "Error on instruction 1");
    const char* slots[] = {"add", "sub", "copyfrom", "copyto"};
    for (size_t i = 0; i < 4; ++i)
    {
        expect(2, "inbox\n" + string(slots[i]) + " -1", "Error on instruction 2");
        expect(2, "inbox\n" + string(slots[i]) + " 3", "Error on instruction 2");
    }
    expect(2, "copyfrom 0", "Error on instruction 1");
    expect(2, "inbox\nadd 0", "Error on instruction 2");
    expect(2, "inbox\nsub 0", "Error on instruction 2");
    expect(2, "jump 0", "Error on instruction 1");
    expect(2, "jump -1", "Error on instruction 1");
    expect(2, "jump 2", "Error on instruction 1");
    expect(2, "inbox\njumpifzero 0", "Error on instruction 2");
    expect(2, "inbox\njumpifzero 3", "Error on instruction 2");
    expect(2, "jump 3\ninvalid\ninbox", "Fail");
    check(execute(2, "inbox\ncopyto 0\noutbox\ncopyfrom 0").state().hand == 3, "copyfrom empty hand");
    check(execute(2, "inbox\ninbox").state().hand == 9, "inbox discards previous");
    Simulator copied = execute(2, "inbox\ncopyto 0\ninbox\ncopyto 0");
    check(copied.state().hand == 9 && copied.state().slot_value[0] == 9, "overwrite slot keeps hand");
    check(!execute(2, "inbox\noutbox").state().has_hand, "outbox clears hand");
    check(execute(2, "inbox\ncopyto 0\nadd 0").state().slot_value[0] == 3, "add preserves slot");
    check(execute(2, "inbox\ncopyto 0\nsub 0\njumpifzero 6\nfoo\noutbox").state().outbox ==
              vector<long long>({0}),
          "conditional true");
    check(execute(2, "inbox\njumpifzero 4\noutbox\ninbox").state().outbox == vector<long long>({3}),
          "conditional false");
    Simulator loop = execute(2, "jump 1", 7);
    check(loop.state().timeout && loop.state().steps == 7 && loop.result_text() == "Fail", "loop cap");
    check(execute(1, "inbox\noutbox\ninbox\noutbox", 4).passed_level(), "finish exactly at cap");
    Level custom;
    get_builtin_level(2, custom);
    custom.input = {hi, 1};
    custom.target = {};
    Simulator addOverflow(custom, lines("inbox\ncopyto 0\ninbox\nadd 0"));
    addOverflow.run();
    check(addOverflow.result_text() == "Error on instruction 4", "positive add overflow");
    custom.input = {lo, -1};
    Simulator negOverflow(custom, lines("inbox\ncopyto 0\ninbox\nadd 0"));
    negOverflow.run();
    check(negOverflow.state().status == ST_ERROR, "negative add overflow");
    custom.input = {lo, 0};
    Simulator subOverflow(custom, lines("inbox\ncopyto 0\ninbox\nsub 0"));
    subOverflow.run();
    check(subOverflow.state().status == ST_ERROR, "sub overflow");
    custom.input = {hi, lo};
    Simulator subUnder(custom, lines("inbox\ncopyto 0\ninbox\nsub 0"));
    subUnder.run();
    check(subUnder.state().status == ST_ERROR, "sub underflow");
    custom.input = {lo, 0};
    custom.target = {lo};
    Simulator edge(custom, lines("inbox\ncopyto 0\ninbox\nadd 0\noutbox"));
    edge.run();
    check(edge.passed_level(), "arithmetic boundary valid");
    custom.input.clear();
    custom.target.clear();
    Simulator empty(custom, {});
    check(empty.passed_level(), "empty program empty target");
    custom.slot_count = -1;
    Simulator invalidLevel(custom, {});
    check(invalidLevel.state().status == ST_ERROR, "invalid level slots");
    const char* headers[] = {"-1\n", "1x\ninbox", "1 2\ninbox", "100001\n", "999999999999999999999\n",
                             ""};
    for (size_t i = 0; i < 6; ++i)
    {
        istringstream in(headers[i]);
        vector<string> p;
        check(!read_program(in, p), "invalid program header");
    }
    {
        istringstream in("\xEF\xBB\xBF"
                         "2\r\ninbox\r\noutbox\r\n");
        vector<string> p;
        check(read_program(in, p, true) && p.size() == 2, "BOM CRLF");
    }
    {
        istringstream in("2\ninbox");
        vector<string> p;
        check(read_program(in, p) && p.size() == 2 && p[1].empty(), "missing line deferred");
    }
    {
        istringstream in("2\ninbox");
        vector<string> p;
        check(!read_program(in, p, true), "strict missing lines");
    }
    {
        istringstream in("1\ninbox\noutbox");
        vector<string> p;
        check(!read_program(in, p, true), "strict extra lines");
    }
    {
        istringstream in("1\n" + string(4097, 'a'));
        vector<string> p;
        check(!read_program(in, p), "oversized line");
    }
    // 固定种子可复现；40 步内小整数不会溢出，两套执行器逐程序比较。
    mt19937 rng(20261212);
    vector<string> ops = instruction_names();
    ops.push_back("wrong");
    for (int trial = 0; trial < 20000; ++trial)
    {
        Level level_data;
        get_builtin_level(static_cast<int>(rng() % 3) + 1, level_data);
        vector<string> p;
        int count = static_cast<int>(rng() % 20);
        for (int j = 0; j < count; ++j)
        {
            string cmd = ops[rng() % ops.size()];
            if (operand_count(cmd) == 1)
                cmd += " " + to_string(static_cast<int>(rng() % (count + 4)) - 1);
            unsigned noise = rng() % 20;
            if (noise == 0)
                cmd += " bad";
            else if (noise == 1)
                cmd = "";
            else if (noise == 2)
                cmd = "jump 1.5";
            p.push_back(cmd);
        }
        Simulator sim(level_data, p);
        sim.set_step_limit(40);
        sim.run();
        check(sim.result_text() == reference(level_data, p), "random differential #" + to_string(trial));
    }
    check(execute(1, "inbox\noutbox\ninbox\noutbox", 0).passed_level(), "zero disables step limit");
    // 48 行、必然终止，但超过原来的 100 万步：末尾错误必须执行到。
    string countdown = "inbox\ninbox\ninbox\ninbox\ncopyto 0\ncopyto 1\n";
    for (int i = 0; i < 19; ++i)
        countdown += "add 1\ncopyto 1\n";
    countdown += "sub 0\njumpifzero 48\njump 45\ninvalid\n";
    Simulator longRun = execute(2, countdown, 0);
    check(longRun.result_text() == "Error on instruction 48" && longRun.state().steps > 1000000 &&
              !longRun.state().timeout,
          "finite OJ program beyond one million steps");
    cout << "PASS " << checks << " checks (including 20000 differential programs)\n";
}
