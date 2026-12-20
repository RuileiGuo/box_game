#define GUI_TEST
#include "../src/gui.cpp"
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
void act(Workshop& app, const string& action, const string& key = "", const string& value = "")
{
    map<string, string> f;
    f["action"] = action;
    if (!key.empty())
        f[key] = value;
    app.action(f);
}
int main()
{
    // 测试启动脚本必须把 BOX_GAME_PROGRESS 指向 build/，绝不碰玩家存档。
    const char* path = getenv("BOX_GAME_PROGRESS");
    if (!path || string(path).find("build/") != 0)
    {
        cerr << "Use BOX_GAME_PROGRESS=build/test-progress.txt\n";
        return 1;
    }
    remove(path);
    Workshop app;
    check(app.levels.size() == 5, "configured fifth level");
    check(!is_unlocked(app.levels, {}, -1) && !is_unlocked(app.levels, {}, 5), "index bounds");
    check(!is_unlocked(app.levels, {2}, 2), "all prerequisites");
    act(app, "select", "index", "1");
    check(app.selected == -1, "locked selection rejected");
    ofstream("build/home.html") << app.page();
    for (size_t i = 0; i < app.levels.size(); ++i)
    {
        act(app, "select", "index", to_string(i));
        check(app.selected == static_cast<int>(i), "select unlocked");
        act(app, "sample");
        string draft = app.drafts[app.levels[i].id];
        check(!draft.empty(), "sample exists");
        act(app, "apply", "program", draft);
        check(app.loaded && !app.editing, "editor apply");
        act(app, "step");
        check(app.sim->state().steps == 1, "single step");
        act(app, "run");
        auto rev = app.revision;
        app.tick(rev);
        check(app.sim->state().steps == 2, "auto tick");
        app.tick(rev);
        check(app.sim->state().steps == 2, "duplicate tick ignored");
        act(app, "pause");
        app.tick(app.revision);
        check(app.sim->state().steps == 2, "pause");
        if (i == 1)
            ofstream("build/workbench.html") << app.page();
        act(app, "reset");
        check(app.sim->state().steps == 0 && !app.automatic, "reset");
        act(app, "finish");
        check(app.sim->passed_level() && has_passed(app.passed, app.levels[i].id),
              "complete unlock save");
        check(has_passed(load_progress(), app.levels[i].id), "persisted");
        if (i == 1)
            ofstream("build/success.html") << app.page();
        act(app, "home");
        check(app.selected == -1 && !app.sim, "return home");
    }
    Workshop restarted;
    check(restarted.passed.size() == 5, "restart progress");
    act(app, "select", "index", "0");
    act(app, "apply", "program", "outbox");
    act(app, "step");
    check(app.sim->result_text() == "Error on instruction 1", "error UI");
    act(app, "edit");
    act(app, "apply", "program", "inbox\noutbox");
    act(app, "finish");
    check(app.sim->result_text() == "Fail", "fail UI");
    act(app, "edit");
    act(app, "apply", "program", "");
    check(app.sim->result_text() == "Fail", "empty UI");
    act(app, "import", "file", "4\r\ninbox\r\noutbox\r\ninbox\r\noutbox\r\n");
    check(app.editing && app.drafts[1] == "inbox\noutbox\ninbox\noutbox\n", "file import CRLF");
    string old = app.drafts[1];
    act(app, "import", "file", "2\ninbox");
    check(app.notice_error && app.drafts[1] == old, "bad file retains draft");
    check(html("<script>&\"'") == "&lt;script&gt;&amp;&quot;&#39;", "HTML escaping");
    map<string, string> fields;
    check(parse_form("program=inbox%0Aoutbox&x=%2B+", fields) && fields["program"] == "inbox\noutbox" &&
              fields["x"] == "+ ",
          "URL form");
    fields.clear();
    check(!parse_form("a=%ZZ", fields), "bad percent");
    fields.clear();
    check(!parse_form("a=1&a=2", fields), "duplicate field");
    Request r;
    r.headers["content-type"] = "multipart/form-data; boundary=abc";
    r.body = "--abc\r\nContent-Disposition: form-data; name=\"file\"; "
             "filename=\"p.txt\"\r\nContent-Type: text/plain\r\n\r\n2\ninbox\noutbox\n\r\n--abc--\r\n";
    fields.clear();
    check(parse_multipart(r, fields) && fields["file"] == "2\ninbox\noutbox\n", "multipart upload");
    r.body.pop_back();
    r.body.erase(r.body.size() - 5);
    fields.clear();
    check(!parse_multipart(r, fields), "truncated multipart");
    {
        ofstream out(path);
        out << "1\nbad\n-3\n2\n2\n99999999999999999999\n3\n";
    }
    check(load_progress() == vector<int>({1, 2, 3}), "corrupt progress recovery");
    Level level;
    check(load_level_file("levels/double.txt", 0, level) && level.id == 101, "valid level file");
    const char* bad[] = {"id 102\nname x\n",
                         "id 1\nname x\ndesc d\ninput 1\ntarget 1\nslots 0\nallowed inbox outbox\n",
                         "id 102\nname x\ndesc d\ninput x\ntarget 1\nslots 0\nallowed inbox\n",
                         "id 102\nname x\nname y\ndesc d\ninput 1\ntarget 1\nslots 0\nallowed inbox\n",
                         "id 102\nname x\ndesc d\ninput 1\ntarget 1\nslots -1\nallowed inbox\n",
                         "id 102\nname x\ndesc d\ninput 1\ntarget 1\nslots 0\nallowed wrong\n"};
    for (size_t i = 0; i < 6; ++i)
    {
        ofstream f("build/bad-level.txt");
        f << bad[i];
        f.close();
        check(!load_level_file("build/bad-level.txt", 0, level), "bad level #" + to_string(i));
    }
    vector<string> p;
    check(read_editor_program("inbox\n\noutbox\n", p) && p.size() == 3 && p[1].empty(),
          "blank editor line preserved");
    check(!read_editor_program(string(4097, 'x'), p), "editor line limit");
    remove(path);
    cout << "PASS " << checks << " application checks\n";
}
