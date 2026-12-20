#define GUI_TEST
#include "../src/gui.cpp"
#include <cstdlib>
#include <thread>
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
#ifndef _WIN32
string dispatch(Workshop& app, Request r)
{
    int pair[2];
    check(socketpair(AF_UNIX, SOCK_STREAM, 0, pair) == 0, "local socket pair");
    thread writer(
        [&]
        {
            handle_request(app, r, pair[0], 8765);
            shutdown(pair[0], SHUT_WR);
        });
    string out;
    char buffer[4096];
    int n;
    while ((n = static_cast<int>(recv(pair[1], buffer, sizeof(buffer), 0))) > 0)
        out.append(buffer, n);
    writer.join();
    close_socket(pair[0]);
    close_socket(pair[1]);
    return out;
}
Request request(const string& method, const string& path, const string& body = "")
{
    Request r;
    r.method = method;
    r.path = path;
    r.body = body;
    r.headers["host"] = "127.0.0.1:8765";
    r.headers["content-type"] = "application/x-www-form-urlencoded";
    return r;
}
string post_body(const Workshop& app, const string& action, const string& extra = "")
{
    return "token=" + app.token + "&rev=" + to_string(app.revision) + "&action=" + action + extra;
}
int main()
{
    const char* path = getenv("BOX_GAME_PROGRESS");
    if (!path || string(path).find("build/") != 0)
        return 1;
    remove(path);
    Workshop app;
    check(dispatch(app, request("GET", "/")).find("200 OK") != string::npos, "GET home");
    check(dispatch(app, request("GET", "/bad")).find("404 Not Found") != string::npos, "404");
    Request badHost = request("GET", "/");
    badHost.headers["host"] = "evil.test";
    check(dispatch(app, badHost).find("403 Forbidden") != string::npos, "host check");
    check(dispatch(app, request("POST", "/action", "action=select&index=0")).find("403 Forbidden") !=
              string::npos,
          "missing token");
    Request badOrigin = request("POST", "/action", post_body(app, "select", "&index=0"));
    badOrigin.headers["origin"] = "https://evil.test";
    check(dispatch(app, badOrigin).find("403 Forbidden") != string::npos, "origin check");
    check(dispatch(app, request("POST", "/action", post_body(app, "select", "&index=0")))
                      .find("303 See Other") != string::npos &&
              app.selected == 0,
          "select redirect");
    dispatch(app, request("POST", "/action",
                          post_body(app, "apply", "&program=inbox%0Aoutbox%0Ainbox%0Aoutbox")));
    check(app.loaded, "HTTP apply");
    string body = post_body(app, "step");
    dispatch(app, request("POST", "/action", body));
    dispatch(app, request("POST", "/action", body));
    check(app.sim->state().steps == 1, "replayed POST does not run twice");
    dispatch(app, request("POST", "/action", post_body(app, "run")));
    string tick = "/?tick=" + to_string(app.revision) + "&token=" + app.token;
    dispatch(app, request("GET", tick));
    dispatch(app, request("GET", tick));
    check(app.sim->state().steps == 2, "replayed refresh ignored");
    dispatch(app, request("POST", "/action", post_body(app, "finish")));
    check(app.sim->passed_level(), "HTTP success");
    check(dispatch(app, request("GET", "/export")).find("4\ninbox\noutbox\ninbox\noutbox\n") !=
              string::npos,
          "export exact file");
    string header = "POST /action HTTP/1.1\r\nHost: 127.0.0.1:8765\r\nContent-Length: 3\r\n\r\na=1";
    vector<string> cases = {header,
                            "GET / HTTP/1.1\r\nHost: x\r\nContent-Length: -1\r\n\r\n",
                            "POST / HTTP/1.1\r\nContent-Length: 1048577\r\n\r\n",
                            "POST / HTTP/1.1\r\nContent-Length: 1\r\nContent-Length: 1\r\n\r\nx",
                            "POST / HTTP/1.1\r\nTransfer-Encoding: chunked\r\n\r\n",
                            "POST / HTTP/1.1\r\nContent-Length: 4\r\n\r\nx",
                            "POST / HTTP/1.1\r\nContent-Length: 1\r\n\r\nxxx",
                            "BAD\r\n\r\n"};
    for (size_t i = 0; i < cases.size(); ++i)
    {
        int pair[2];
        check(socketpair(AF_UNIX, SOCK_STREAM, 0, pair) == 0, "parser socket");
        send(pair[0], cases[i].data(), cases[i].size(), 0);
        shutdown(pair[0], SHUT_WR);
        Request r;
        check(receive_request(pair[1], r) == (i == 0), "HTTP parser #" + to_string(i));
        close_socket(pair[0]);
        close_socket(pair[1]);
    }
    remove(path);
    cout << "PASS " << checks << " HTTP integration checks\n";
}
#else
int main()
{
    cout << "HTTP socket-pair test is for macOS/Linux; test_core and test_app are portable.\n";
}
#endif
