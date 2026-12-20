// 自定义关卡使用显式 id，调整清单顺序时存档不会串关。
#include <fstream>
#include <set>
string level_warnings;
bool load_level_file(const string& path, int fallback_id, Level& result)
{
    ifstream file(path.c_str());
    if (!file)
        return false;
    Level level_data = Level();
    level_data.id = fallback_id;
    set<string> fields;
    string line;
    while (read_line_with_limit(file, line))
    {
        remove_bom(line);
        line = trim(line);
        if (line.empty() || line[0] == '#')
            continue;
        vector<string> words = split_words(line);
        string key = words[0];
        if (!fields.insert(key).second)
            return false;
        string rest = trim(line.substr(key.size()));
        if (key == "name" || key == "desc")
        {
            if (rest.empty() || rest.size() > 600)
                return false;
            if (key == "name")
                level_data.name = rest;
            else
                level_data.description = rest;
        }
        else if (key == "id" || key == "slots")
        {
            long long n;
            if (!read_integer(rest, n))
                return false;
            if (key == "id")
            {
                if (n <= BUILTIN_LEVEL_COUNT || n > 1000000)
                    return false;
                level_data.id = static_cast<int>(n);
            }
            else
            {
                if (n < 0 || n > 32)
                    return false;
                level_data.slot_count = static_cast<int>(n);
            }
        }
        else if (key == "input" || key == "target")
        {
            vector<long long>& values = key == "input" ? level_data.input : level_data.target;
            if (words.size() > 257)
                return false;
            for (size_t i = 1; i < words.size(); ++i)
            {
                long long n;
                if (!read_integer(words[i], n))
                    return false;
                values.push_back(n);
            }
        }
        else if (key == "allowed")
        {
            if (words.size() < 2 || words.size() > 9)
                return false;
            for (size_t i = 1; i < words.size(); ++i)
            {
                if (operand_count(words[i]) < 0 ||
                    find(level_data.allowed.begin(), level_data.allowed.end(), words[i]) !=
                        level_data.allowed.end())
                    return false;
                level_data.allowed.push_back(words[i]);
            }
        }
        else
            return false;
    }
    if (!file.eof())
        return false;
    const char* required[] = {"id", "name", "desc", "input", "target", "slots", "allowed"};
    for (size_t i = 0; i < 7; ++i)
        if (!fields.count(required[i]))
            return false;
    result = level_data;
    return true;
}
vector<Level> load_levels()
{
    vector<Level> levels;
    level_warnings.clear();
    for (int id = 1; id <= BUILTIN_LEVEL_COUNT; ++id)
    {
        Level level_data;
        if (get_builtin_level(id, level_data))
            levels.push_back(level_data);
    }
    ifstream list("levels/list.txt");
    string name;
    set<int> ids;
    for (int i = 1; i <= BUILTIN_LEVEL_COUNT; ++i)
        ids.insert(i);
    while (read_line_with_limit(list, name))
    {
        name = trim(name);
        if (name.empty() || name[0] == '#')
            continue;
        Level level_data;
        if (levels.size() >= 100 || name.find("..") != string::npos || name.find('/') != string::npos ||
            name.find('\\') != string::npos || name.find(':') != string::npos ||
            !load_level_file("levels/" + name, 0, level_data) || !ids.insert(level_data.id).second)
        {
            level_warnings += "已跳过无效或重复的关卡文件：" + name + "\n";
            continue;
        }
        levels.push_back(level_data);
    }
    return levels;
}
