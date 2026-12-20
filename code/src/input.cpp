// 同组输入模块整理版：先读整行，再验证菜单；程序指令留给核心执行时检查。
#include <fstream>
#include <cstdlib>
string read_line()
{
    string line;
    if (!getline(cin, line))
        exit(0);
    return trim(line);
}
int read_choice(const string& prompt, int lo, int hi)
{
    for (;;)
    {
        cout << prompt;
        long long value;
        if (read_integer(read_line(), value) && value >= lo && value <= hi)
            return static_cast<int>(value);
        cout << "输入无效，请输入 " << lo << " 到 " << hi << " 之间的整数。\n";
    }
}
bool read_keyboard_program(vector<string>& program)
{
    program.clear();
    int count = read_choice("请输入指令条数 M（0~1000）：", 0, 1000);
    for (int i = 1; i <= count; ++i)
    {
        cout << "第 " << i << " 条：";
        string line;
        if (!getline(cin, line))
            exit(0);
        if (line.size() > MAX_LINE_BYTES)
        {
            cout << "单条指令过长。\n";
            return false;
        }
        program.push_back(line);
    }
    return true;
}
bool read_file_program(vector<string>& program)
{
    cout << "请输入程序文件路径：";
    string path = read_line();
    if (path.size() >= 2 &&
        ((path.front() == '"' && path.back() == '"') || (path.front() == '\'' && path.back() == '\'')))
        path = path.substr(1, path.size() - 2);
    ifstream file(path.c_str());
    if (!file && path.find('/') == string::npos && path.find('\\') == string::npos)
    {
        const char* dirs[] = {"programs/", "../programs/"};
        for (int i = 0; i < 2 && !file; ++i)
        {
            file.clear();
            file.open((string(dirs[i]) + path).c_str());
        }
    }
    if (!file)
    {
        cout << "打不开：" << path << '\n';
        return false;
    }
    if (!read_program(file, program, true))
    {
        cout << "文件格式错误：应为条数 M 和恰好 M 行指令；最多 100000 行，每行 4096 字节。\n";
        return false;
    }
    return true;
}
void wait_enter(const string& prompt)
{
    cout << prompt;
    read_line();
}
