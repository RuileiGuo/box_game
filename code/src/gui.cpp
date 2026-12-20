// 本地图形界面：C++ 处理事件、推进模拟、生成页面；HTML/CSS 只作显示。
// 不依赖 JavaScript、Python、外部字体或 CDN。所有数据保留在本机。
#include "http.cpp"
#define GAME_BUILD
#include "core.cpp"
#include "levelfile.cpp"
#include "progress.cpp"
#include "style.cpp"
#include <memory>
#include <chrono>
#include <random>
#include <fstream>
#include <iomanip>
#include <cstdlib>

string html(const string& s)
{
    string out;
    for (size_t i = 0; i < s.size(); ++i)
    {
        switch (s[i])
        {
        case '&':
            out += "&amp;";
            break;
        case '<':
            out += "&lt;";
            break;
        case '>':
            out += "&gt;";
            break;
        case '"':
            out += "&quot;";
            break;
        case '\'':
            out += "&#39;";
            break;
        default:
            out += s[i];
        }
    }
    return out;
}
string program_text(const vector<string>& program)
{
    string out;
    for (size_t i = 0; i < program.size(); ++i)
    {
        string line = program[i];
        if (!line.empty() && line.back() == '\r')
            line.pop_back();
        out += line + "\n";
    }
    return out;
}
bool read_editor_program(const string& source, vector<string>& program)
{
    if (source.size() > MAX_PROGRAM_BYTES || source.find('\0') != string::npos)
        return false;
    istringstream in(source);
    string line;
    vector<string> result;
    while (read_line_with_limit(in, line))
    {
        if (!line.empty() && line.back() == '\r')
            line.pop_back();
        if (result.empty())
            remove_bom(line);
        result.push_back(line);
        if (result.size() > MAX_PROGRAM_LINES)
            return false;
    }
    if (!in.eof())
        return false;
    program.swap(result);
    return true;
}
string cube(const string& value, const string& classes = "")
{
    return "<div class=\"cube " + classes + (value.size() > 6 ? " small" : "") + "\">" + html(value) +
           "</div>";
}
const char* ROBOT =
    R"SVG(<svg class="robot" viewBox="0 0 160 165" role="img" aria-label="搬运机器人"><path d="M80 20V9" stroke="#5476c0" stroke-width="4"/><circle cx="80" cy="7" r="5" fill="#fb9b4f"/><rect x="34" y="22" width="92" height="62" rx="21" fill="#e1ebff" stroke="#9ab6ee" stroke-width="2"/><path d="M46 32h68" stroke="#ffffff" stroke-width="3" stroke-linecap="round"/><rect x="47" y="40" width="66" height="29" rx="12" fill="#182e61"/><circle cx="64" cy="54" r="5" fill="#b7d6ff"/><circle cx="96" cy="54" r="5" fill="#b7d6ff"/><path d="M74 64h12" stroke="#799ad4" stroke-width="2" stroke-linecap="round"/><rect x="20" y="45" width="12" height="25" rx="5" fill="#afc6f3"/><rect x="128" y="45" width="12" height="25" rx="5" fill="#afc6f3"/><rect x="70" y="84" width="20" height="8" rx="3" fill="#678bce"/><rect x="51" y="91" width="58" height="44" rx="13" fill="#bbcff7" stroke="#89a8e4" stroke-width="2"/><rect x="66" y="101" width="28" height="21" rx="6" fill="#eef4ff"/><circle cx="80" cy="111" r="5" fill="#fb9b4f"/><path d="M50 101L35 119m75-18 15 18" stroke="#7595cf" stroke-width="10" stroke-linecap="round"/><circle cx="32" cy="124" r="8" fill="#bfd2f8"/><circle cx="128" cy="124" r="8" fill="#bfd2f8"/><path d="M66 137v13m28-13v13" stroke="#688ace" stroke-width="10"/><rect x="51" y="149" width="26" height="10" rx="5" fill="#a0baf0"/><rect x="83" y="149" width="26" height="10" rx="5" fill="#a0baf0"/></svg>)SVG";

class Workshop
{
public:
    vector<Level> levels;
    vector<int> passed;
    map<int, string> drafts;
    unique_ptr<Simulator> sim;
    int selected;
    bool editing, automatic, loaded;
    int batch;
    unsigned long long revision;
    string token, notice;
    bool notice_error;
    Workshop()
        : levels(load_levels()), passed(load_progress()), selected(-1), editing(true), automatic(false),
          loaded(false), batch(1), revision(1), notice_error(false)
    {
        random_device random;
        ostringstream id;
        for (int i = 0; i < 4; ++i)
            id << hex << setw(8) << setfill('0') << random();
        token = id.str();
    }
    string hidden(const string& action) const
    {
        return "<input type=\"hidden\" name=\"token\" value=\"" + token +
               "\"><input type=\"hidden\" name=\"rev\" value=\"" + to_string(revision) +
               "\"><input type=\"hidden\" name=\"action\" value=\"" + action + "\">";
    }
    string button(const string& action, const string& label, const string& cls = "",
                  bool disabled = false) const
    {
        return "<form method=\"post\" action=\"/action\">" + hidden(action) + "<button class=\"" + cls +
               "\"" + (disabled ? " disabled" : "") + ">" + label + "</button></form>";
    }
    string level_button(size_t i, bool nav) const
    {
        bool unlocked = is_unlocked(levels, passed, static_cast<int>(i)),
             done = has_passed(passed, levels[i].id);
        string out = "<form method=\"post\" action=\"/action\">" + hidden("select") +
                     "<input type=\"hidden\" name=\"index\" value=\"" + to_string(i) + "\"><button";
        out += " class=\"" + string(selected == static_cast<int>(i) ? "active" : "") + "\"" +
               (unlocked ? "" : " disabled") + ">";
        if (nav)
            out += "<span class=\"navnum\">" + (i < 9 ? string("0") : string()) + to_string(i + 1) +
                   "</span><span>" + html(levels[i].name) + "<span class=\"navsmall\">" +
                   (done       ? "已完成"
                    : unlocked ? "准备就绪"
                               : "等待解锁") +
                   "</span></span><span class=\"navstatus\">" +
                   (done       ? "✓"
                    : unlocked ? "↗"
                               : "·") +
                   "</span>";
        else
            out += done ? "再次挑战 ↗" : unlocked ? "开始挑战 ↗" : "通过前置关卡后解锁";
        return out + "</button></form>";
    }
    void settle()
    {
        if (!sim || !loaded || sim->state().status == ST_RUNNING)
            return;
        automatic = false;
        if (sim->passed_level())
        {
            mark_passed(passed, levels[selected].id);
            if (!progress_message.empty())
            {
                notice = progress_message;
                notice_error = true;
            }
        }
    }
    void tick(unsigned long long expected)
    {
        if (expected != revision || !automatic || !sim)
            return;
        for (int i = 0; i < batch && sim->state().status == ST_RUNNING; ++i)
            sim->step();
        ++revision;
        settle();
    }
    bool apply_program(const string& source)
    {
        vector<string> program;
        if (!read_editor_program(source, program))
        {
            notice = "程序过大或单行超过 4096 字节。";
            notice_error = true;
            return false;
        }
        drafts[levels[selected].id] = program_text(program);
        sim.reset(new Simulator(levels[selected], program));
        sim->set_step_limit(5000);
        loaded = true;
        editing = false;
        automatic = false;
        return true;
    }
    void action(const map<string, string>& f)
    {
        notice.clear();
        notice_error = false;
        map<string, string>::const_iterator a = f.find("action");
        if (a == f.end())
            return;
        const string& act = a->second;
        if (act == "select")
        {
            long long index;
            map<string, string>::const_iterator field = f.find("index");
            if (field == f.end() || !read_integer(field->second, index) || index < 0 ||
                index >= static_cast<long long>(levels.size()) ||
                !is_unlocked(levels, passed, static_cast<int>(index)))
            {
                notice = "这关尚未解锁，或关卡编号无效。";
                notice_error = true;
                return;
            }
            selected = static_cast<int>(index);
            editing = true;
            automatic = false;
            loaded = false;
            sim.reset(new Simulator(levels[selected], vector<string>()));
            return;
        }
        if (act == "home")
        {
            automatic = false;
            selected = -1;
            sim.reset();
            return;
        }
        if (selected < 0 || !sim)
            return;
        if (act == "pause")
        {
            automatic = false;
            return;
        }
        if (act == "edit")
        {
            automatic = false;
            editing = true;
            return;
        }
        if (act == "reset")
        {
            automatic = false;
            sim->reset();
            settle();
            return;
        }
        if (act == "sample")
        {
            ifstream in(("programs/level" + to_string(levels[selected].id) + ".txt").c_str());
            vector<string> p;
            if (!read_program(in, p, true))
            {
                notice = "本关没有可读取的示例程序，请自行编写。";
                notice_error = true;
                return;
            }
            drafts[levels[selected].id] = program_text(p);
            editing = true;
            automatic = false;
            notice = "已填入示例；可以修改，也可以直接应用并运行。";
            return;
        }
        if (act == "import")
        {
            map<string, string>::const_iterator file = f.find("file");
            vector<string> p;
            if (file == f.end() || file->second.find('\0') != string::npos)
            {
                notice = "请选择文本程序文件。";
                notice_error = true;
                return;
            }
            istringstream in(file->second);
            if (!read_program(in, p, true))
            {
                notice = "文件格式错误：第一行是条数 M，后面恰好 M 行指令；支持 UTF-8 / CRLF。";
                notice_error = true;
                return;
            }
            drafts[levels[selected].id] = program_text(p);
            editing = true;
            automatic = false;
            notice = "文件已导入编辑器，点击应用程序开始。";
            return;
        }
        if (act == "apply")
        {
            map<string, string>::const_iterator text = f.find("program");
            if (text != f.end() && apply_program(text->second))
                settle();
            return;
        }
        if (act == "speed")
        {
            map<string, string>::const_iterator speed = f.find("batch");
            if (speed != f.end() &&
                (speed->second == "1" || speed->second == "5" || speed->second == "20"))
                batch = stoi(speed->second);
            return;
        }
        if (editing || !loaded || sim->state().status != ST_RUNNING)
            return;
        if (act == "step")
        {
            automatic = false;
            sim->step();
            settle();
        }
        else if (act == "run")
            automatic = true;
        else if (act == "finish")
        {
            automatic = false;
            sim->run();
            settle();
        }
    }
    string page() const
    {
        ostringstream page;
        page << "<!doctype html>"
                "<html lang=\"zh-CN\">"
                "<head>"
                "<meta charset=\"utf-8\">"
                "<meta name=\"viewport\" content=\"width=device-width,initial-scale=1\">"
                "<title>积木工坊 · BOX LAB"
                "</title>";
        if (automatic)
            page << "<meta http-equiv=\"refresh\" content=\"1;url=/?tick=" << revision
                 << "&amp;token=" << token << "\">";
        page << "<style>" << STYLE
             << "</style>"
                "</head>"
                "<body>"
                "<div class=\"shell\">"
                "<aside class=\"sidebar\">"
                "<div>"
                "<div class=\"brand\">"
                "<span class=\"brandmark\" aria-hidden=\"true\">"
                "</span>积木工坊"
                "</div>"
                "</div>"
                "<nav class=\"nav\" aria-label=\"关卡选择\">";
        if (selected >= 0)
            page << button("home", "返回选关", "nav-home");
        for (size_t i = 0; i < levels.size(); ++i)
            page << level_button(i, true);
        size_t done = 0;
        for (size_t i = 0; i < levels.size(); ++i)
            if (has_passed(passed, levels[i].id))
                ++done;
        page << "</nav><div class=\"sidebar-foot\">通关进度 " << done << " / " << levels.size()
             << "</div></aside><main class=\"main\"><header class=\"topbar\"><span>"
             << (selected < 0 ? "关卡总览" : html(levels[selected].name))
             << "</span><span class=\"pill\">自动保存通关记录</span></header>";
        if (!notice.empty())
            page << "<div class=\"notice " << (notice_error ? "error" : "") << "\" role=\"status\">"
                 << html(notice) << "</div>";
        if (!level_warnings.empty())
            page << "<details class=\"help\"><summary>关卡配置提示</summary>" << html(level_warnings)
                 << "</details>";
        if (selected < 0)
            draw_levels(page);
        else
            draw_workbench(page);
        page << "</main></div></body></html>";
        return page.str();
    }
    void draw_levels(ostringstream& page) const
    {
        page << "<section class=\"welcome\">"
                "<div>"
                "<h1>选择关卡"
                "</h1>"
                "<p class=\"lead\">编写指令，让机器人按目标顺序输出积木。"
                "</p>"
                "</div>"
                "<div class=\"mini-track\" aria-hidden=\"true\">"
             << cube("1") << cube("2") << "<span>→</span>" << cube("1", "output") << cube("2", "output")
             << "</div></section><div class=\"grid\">";
        for (size_t i = 0; i < levels.size(); ++i)
        {
            bool unlocked = is_unlocked(levels, passed, static_cast<int>(i));
            page << "<section class=\"level-card " << (unlocked ? "" : "locked")
                 << "\"><div class=\"level-top\"><span class=\"level-index\">关卡 " << (i < 9 ? "0" : "")
                 << i + 1 << "</span><span class=\"pill\">"
                 << (has_passed(passed, levels[i].id) ? "✓ 已完成"
                     : unlocked                       ? "可挑战"
                                                      : "未解锁")
                 << "</span></div><h2>" << html(levels[i].name) << "</h2><p>"
                 << html(levels[i].description) << "</p>" << level_button(i, false) << "</section>";
        }
        page << "</div><div class=\"help\">玩法：选择关卡 → 键盘编写或导入程序 → 应用程序 → "
                "单步观察或连续运行。输出必须与目标的数字、顺序、数量完全一致。</div>";
    }
    void draw_workbench(ostringstream& page) const
    {
        const Level& level_data = levels[selected];
        const State& state_data = sim->state();
        bool ended = loaded && state_data.status != ST_RUNNING;
        page << "<section class=\"heading\"><div><div class=\"eyebrow\">关卡 "
             << (selected < 9 ? "0" : "") << selected + 1 << " / "
             << (level_data.id > 4 ? "自定义"
                 : selected == 3   ? "创新题"
                                   : "基础题")
             << "</div><h1>" << html(level_data.name) << "</h1><p class=\"lead\">"
             << html(level_data.description) << "</p></div></section>";
        page << "<div class=\"workbench\"><div><section class=\"panel\"><div "
                "class=\"panelbar\"><span>模拟工作台</span><small class=\"active-label\">"
             << (!loaded     ? "等待程序"
                 : ended     ? html(sim->result_text())
                 : automatic ? "● 连续运行中"
                             : "● 单步 / 已暂停")
             << "</small></div><div class=\"board\"><div><div class=\"belt-label\">输入 IN<span>剩余 "
             << state_data.inbox.size() << " 块</span></div><div class=\"belt\">";
        for (size_t i = 0; i < state_data.inbox.size() && i < 5; ++i)
            page << cube(to_string(state_data.inbox[i]));
        if (state_data.inbox.empty())
            page << "<div class=\"empty-hint\">输入已空<br>—</div>";
        if (state_data.inbox.size() > 5)
            page << "<div class=\"more\">+" << state_data.inbox.size() - 5 << " 块</div>";
        page << "</div></div><div class=\"robot-zone\"><div class=\"hand-label\">当前积木</div><div "
                "class=\"hand\">"
             << cube(state_data.has_hand ? to_string(state_data.hand) : "—",
                     state_data.has_hand ? "" : "empty")
             << "</div>" << ROBOT << "<div class=\"robot-shadow\"></div>";
        if (level_data.slot_count == 0)
            page << "<div class=\"no-slots\">本关无需使用空地</div>";
        else
        {
            page << "<div class=\"floor\">";
            for (int i = 0; i < level_data.slot_count; ++i)
                page << "<div class=\"slot\">"
                     << cube(state_data.slot_used[i] ? to_string(state_data.slot_value[i]) : "·",
                             state_data.slot_used[i] ? "" : "empty")
                     << "<small>空地 " << i << "</small></div>";
            page << "</div>";
        }
        page << "</div><div><div class=\"belt-label\">输出 OUT<span>已输出 " << state_data.outbox.size()
             << " 块</span></div><div class=\"belt\">";
        size_t start = state_data.outbox.size() > 5 ? state_data.outbox.size() - 5 : 0;
        if (start)
            page << "<div class=\"more\">前 " << start << " 块见下方</div>";
        for (size_t i = start; i < state_data.outbox.size(); ++i)
            page << cube(to_string(state_data.outbox[i]), "output");
        if (state_data.outbox.empty())
            page << "<div class=\"empty-hint\">等待输出<br>—</div>";
        page << "</div></div></div><div class=\"target\"><div class=\"target-label\">目标输出</div><div "
                "class=\"chips\">";
        for (size_t i = 0; i < level_data.target.size(); ++i)
            page << "<span class=\"chip "
                 << (i < state_data.outbox.size()
                         ? (state_data.outbox[i] == level_data.target[i] ? "good" : "bad")
                         : "")
                 << "\">" << level_data.target[i] << "</span>";
        if (level_data.target.empty())
            page << "<span class=\"chip\">空序列</span>";
        page << "</div></div><div class=\"toolbar\">"
             << button("reset", "↺ 重置", "", !loaded || editing)
             << button("step", "▷ 单步", "", !loaded || editing || ended || automatic)
             << button(automatic ? "pause" : "run", automatic ? "Ⅱ 暂停" : "▶ 连续运行", "primary",
                       !loaded || editing || ended)
             << button("finish", "直接判定", "", !loaded || editing || ended)
             << "</div></section><div class=\"stats\"><div "
                "class=\"stat\"><small>已执行指令</small><strong>"
             << state_data.steps
             << "<span>步</span></strong></div><div class=\"stat\"><small>下一条指令</small><strong>"
             << (ended || !loaded ? "—" : to_string(state_data.pc))
             << "</strong></div><div class=\"stat\"><small>已输出 / 目标</small><strong>"
             << state_data.outbox.size() << "<span>/ " << level_data.target.size()
             << "</span></strong></div></div>";
        if (ended)
            page << "<section class=\"result " << (sim->passed_level() ? "" : "fail")
                 << "\" role=\"status\"><strong>"
                 << (sim->passed_level() ? "✓ Success · 任务完成" : html(sim->result_text()))
                 << "</strong><p>" << html(state_data.message)
                 << (sim->passed_level() ? "。下一关已解锁，通关记录已尝试保存。"
                                         : "。修改程序后可以再次挑战。")
                 << "</p>" << button("home", "返回选关 ↗") << "</section>";
        page << "<details class=\"help\"><summary>完整输入 / 实际输出</summary><p>原始输入：";
        for (size_t i = 0; i < level_data.input.size(); ++i)
            page << level_data.input[i] << " ";
        page << "</p><p>实际输出：";
        for (size_t i = 0; i < state_data.outbox.size(); ++i)
            page << state_data.outbox[i] << " ";
        page << "</p></details>";
        page << "</div><div>";
        draw_editor(page, level_data, state_data, ended);
        page << "</div></div>";
    }
    void draw_editor(ostringstream& page, const Level& level_data, const State& state_data,
                     bool ended) const
    {
        page << "<section class=\"panel\"><div class=\"panelbar\"><span>机器人程序</span><small>"
             << sim->program().size()
             << " 条已载入</small></div><div class=\"editorbar\"><span>PROGRAM.TXT</span><span>"
             << (editing ? "编辑模式" : "执行视图") << "</span></div>";
        if (editing)
        {
            map<int, string>::const_iterator draft = drafts.find(level_data.id);
            page << "<form method=\"post\" action=\"/action\">" << hidden("apply")
                 << "<textarea class=\"editor\" name=\"program\" aria-label=\"机器人程序编辑器\" "
                    "spellcheck=\"false\" placeholder=\"每行一条指令，例如：&#10;inbox&#10;outbox\">"
                 << (draft == drafts.end() ? "" : html(draft->second))
                 << "</textarea>"
                    "<div class=\"editor-actions\">"
                    "<button class=\"primary\">应用程序"
                    "</button>"
                    "<span class=\"editor-hint\">无需填写条数 M"
                    "</span>"
                    "</div>"
                    "</form>";
        }
        else
        {
            page << "<div class=\"code\" aria-label=\"带行号的程序\">";
            int arrow = ended ? state_data.last_line : state_data.pc;
            // 大程序仅绘制当前位置附近，保持页面响应，行号仍是原始行号。
            size_t first = arrow > 10 ? static_cast<size_t>(arrow - 10) : 0;
            if (first)
                page << "<div class=\"code-line\">… 前 " << first << " 行 …</div>";
            for (size_t i = first; i < sim->program().size() && i < first + 60; ++i)
                page << "<div class=\"code-line "
                     << (static_cast<int>(i + 1) == arrow
                             ? (state_data.status == ST_ERROR ? "error" : "current")
                             : "")
                     << "\"><span class=\"line-no\">" << i + 1 << "</span><span class=\"code-text\">"
                     << html(sim->program()[i]) << "</span></div>";
            if (first + 60 < sim->program().size())
                page << "<div class=\"code-line\">… 后续指令略 …</div>";
            if (sim->program().empty())
                page << "<p class=\"empty-hint\">程序为空</p>";
            page
                << "</div><div class=\"editor-actions\">" << button("edit", "编辑程序")
                << "<a class=\"export\" href=\"/export\" download=\"program.txt\">导出 .txt ↗</a></div>";
        }
        page << "<div class=\"editor-actions\">" << button("sample", "填入参考解", "quiet", automatic)
             << "<form method=\"post\" action=\"/action\">" << hidden("speed")
             << "<select aria-label=\"连续运行速度\" name=\"batch\" class=\"speed\">";
        const int speeds[] = {1, 5, 20};
        for (int i = 0; i < 3; ++i)
            page << "<option value=\"" << speeds[i] << "\"" << (batch == speeds[i] ? " selected" : "")
                 << ">" << speeds[i] << " 步 / 秒</option>";
        page << "</select>"
                "<button>调速"
                "</button>"
                "</form>"
                "</div>"
                "<form class=\"upload\" method=\"post\" action=\"/action\" "
                "enctype=\"multipart/form-data\">"
             << hidden("import")
             << "<input aria-label=\"选择程序文件\" type=\"file\" name=\"file\" "
                "accept=\".txt,text/plain\" required><button"
             << (automatic ? " disabled" : "")
             << ">导入程序文件</button></form></section><details class=\"help\" "
                "open><summary>本关指令手册</summary><dl>";
        const char* help[] = {"取输入带第一块", "把手中积木输出", "读取 X 号空地", "复制到 X 号空地",
                              "加上 X 号空地",  "减去 X 号空地",  "跳转至第 X 行", "手中为零时跳转"};
        vector<string> names = instruction_names();
        for (size_t i = 0; i < names.size(); ++i)
            if (find(level_data.allowed.begin(), level_data.allowed.end(), names[i]) !=
                level_data.allowed.end())
                page << "<dt><code>" << names[i] << (operand_count(names[i]) ? " X" : "")
                     << "</code></dt><dd>" << help[i] << "</dd>";
        page << "</dl></details><div class=\"help\">"
             << (editing ? "应用程序会从头开始，并保存本次会话的编辑稿。空行也算一条指令。"
                         : "蓝色行是下一条指令，结束后标记最后执行行。连续运行每秒刷新，可随时暂停。")
             << "<br>指令从 1 编号，空地从 0 编号。运行上限 5,000 步。</div>";
    }
};

void handle_request(Workshop& app, Request& r, Socket client, int port)
{
    string host = r.headers["host"], base = "http://127.0.0.1:" + to_string(port);
    if (host != "127.0.0.1:" + to_string(port) && host != "localhost:" + to_string(port))
    {
        respond(client, "请使用终端显示的本机地址", "403 Forbidden", "text/plain; charset=utf-8");
        return;
    }
    if (r.method == "GET" && (r.path == "/" || r.path.find("/?") == 0))
    {
        if (r.path.size() > 2)
        {
            map<string, string> q;
            long long revision;
            if (parse_form(r.path.substr(2), q) && q["token"] == app.token &&
                read_integer(q["tick"], revision) && revision >= 0)
                app.tick(static_cast<unsigned long long>(revision));
        }
        respond(client, app.page());
    }
    else if (r.method == "POST" && r.path == "/action")
    {
        map<string, string> f;
        string type = r.headers["content-type"];
        bool parsed = type.find("multipart/form-data;") == 0
                          ? parse_multipart(r, f)
                          : type == "application/x-www-form-urlencoded" && parse_form(r.body, f);
        long long rev;
        bool origin_ok = !r.headers.count("origin") || r.headers["origin"] == base ||
                         r.headers["origin"] == "http://localhost:" + to_string(port);
        if (!parsed || !origin_ok || f["token"] != app.token)
            respond(client, "请求已拒绝，请回到本机工作台重试。", "403 Forbidden",
                    "text/plain; charset=utf-8");
        else if (!read_integer(f["rev"], rev) || rev < 0 ||
                 static_cast<unsigned long long>(rev) != app.revision)
        {
            // 旧标签页或重复提交不得重复执行指令。刷新到当前状态。
            respond(client, "", "303 See Other", "text/plain", "Location: /\r\n");
        }
        else
        {
            ++app.revision;
            app.action(f);
            respond(client, "", "303 See Other", "text/plain", "Location: /\r\n");
        }
    }
    else if (r.method == "GET" && r.path == "/export" && app.sim)
    {
        vector<string> p;
        if (app.editing)
            read_editor_program(app.drafts[app.levels[app.selected].id], p);
        else
            p = app.sim->program();
        respond(client, to_string(p.size()) + "\n" + program_text(p), "200 OK",
                "text/plain; charset=utf-8",
                "Content-Disposition: attachment; filename=program.txt\r\n");
    }
    else
        respond(client, "Not found", "404 Not Found", "text/plain");
}

#ifndef GUI_TEST
int main(int argc, char** argv)
{
    int port = 8765;
    bool explicit_port = false, open_browser = false;
    for (int i = 1; i < argc; ++i)
    {
        string arg = argv[i];
        if (arg == "--open")
        {
            open_browser = true;
            continue;
        }
        long long p;
        if (explicit_port || !read_integer(arg, p) || p < 1024 || p > 65535)
        {
            cerr << "用法：build/box_gui [1024~65535 的端口] [--open]\n";
            return 1;
        }
        explicit_port = true;
        port = static_cast<int>(p);
    }
#ifdef _WIN32
    SetConsoleOutputCP(65001);
    WSADATA wsa;
    if (WSAStartup(MAKEWORD(2, 2), &wsa))
        return 1;
#else
    signal(SIGPIPE, SIG_IGN);
#endif
    string error;
    Socket server = open_listener(port, !explicit_port, error);
    if (server == INVALID_FD)
    {
        cerr << error << '\n';
        return 1;
    }
    Workshop app;
    cout << "BOX 关卡 积木工坊\n请在浏览器打开 http://127.0.0.1:" << port
         << "\n保持此终端运行，按 Ctrl+C 退出。\n"
         << flush;
    if (open_browser)
    {
        // URL 仅由固定的回环地址和经过范围检查的端口构成。
        string url = "http://127.0.0.1:" + to_string(port);
#ifdef _WIN32
        string command = "start \"\" " + url;
#elif defined(__APPLE__)
        string command = "open " + url;
#else
        string command = "xdg-open " + url;
#endif
        if (system(command.c_str()) != 0)
            cerr << "浏览器未自动打开，请手动访问上面的地址。\n";
    }
    for (;;)
    {
        Socket client = accept(server, NULL, NULL);
        if (client == INVALID_FD)
            continue;
        Request r;
        if (!receive_request(client, r))
        {
            respond(client, "请求格式错误或文件过大（最多 1 MB）", "400 Bad Request",
                    "text/plain; charset=utf-8");
            close_socket(client);
            continue;
        }
        handle_request(app, r, client, port);
        close_socket(client);
    }
}
#endif
