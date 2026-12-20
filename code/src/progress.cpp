// 存档先写临时文件，成功关闭后替换；损坏行跳过，不影响后续记录。
#include <fstream>
#include <cstdio>
#include <cstdlib>
#include <climits>
const string PROGRESS_FILE = "progress.txt";
string progress_message;
string progress_path()
{
    const char* path = getenv("BOX_GAME_PROGRESS");
    return path && *path ? path : PROGRESS_FILE;
}
bool has_passed(const vector<int>& ids, int id)
{
    return find(ids.begin(), ids.end(), id) != ids.end();
}
vector<int> load_progress()
{
    vector<int> ids;
    ifstream file(progress_path().c_str());
    string line;
    while (read_line_with_limit(file, line))
    {
        long long id;
        if (read_integer(trim(line), id) && id > 0 && id <= INT_MAX &&
            !has_passed(ids, static_cast<int>(id)))
            ids.push_back(static_cast<int>(id));
    }
    return ids;
}
void save_progress(const vector<int>& ids)
{
    progress_message.clear();
    string path = progress_path(), temp = path + ".tmp";
    ofstream file(temp.c_str(), ios::trunc);
    if (!file)
    {
        progress_message = "无法写入存档；本次通关仅保留在内存中。请检查目录写权限。";
        return;
    }
    for (size_t i = 0; i < ids.size(); ++i)
        file << ids[i] << '\n';
    file.close();
    if (!file)
    {
        progress_message = "存档写入失败，旧存档已保留。";
        remove(temp.c_str());
        return;
    }
#ifdef _WIN32
    bool ok =
        MoveFileExA(temp.c_str(), path.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH) != 0;
#else
    bool ok = rename(temp.c_str(), path.c_str()) == 0;
#endif
    if (!ok)
    {
        progress_message = "无法替换存档，旧存档已保留。";
        remove(temp.c_str());
    }
}
void mark_passed(vector<int>& ids, int id)
{
    if (id <= 0)
        return;
    if (!has_passed(ids, id))
        ids.push_back(id);
    save_progress(ids); // 重试以前失败的保存。
}
bool is_unlocked(const vector<Level>& levels, const vector<int>& ids, int index)
{
    if (index < 0 || index >= static_cast<int>(levels.size()))
        return false;
    for (int i = 0; i < index; ++i)
        if (!has_passed(ids, levels[i].id))
            return false;
    return true;
}
