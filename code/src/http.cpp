// 最小本地 HTTP 适配层：单线程、每个连接一个请求，不承担游戏逻辑。
// 仅监听 127.0.0.1；请求、上传大小和等待时间都有上限。
#ifdef _WIN32
#define NOMINMAX
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
typedef SOCKET Socket;
const Socket INVALID_FD = INVALID_SOCKET;
void close_socket(Socket s)
{
    closesocket(s);
}
#else
#include <sys/socket.h>
#include <netinet/in.h>
#include <unistd.h>
#include <signal.h>
typedef int Socket;
const Socket INVALID_FD = -1;
void close_socket(Socket s)
{
    close(s);
}
#endif
#include <string>
#include <map>
#include <sstream>
#include <algorithm>
#include <cctype>
#include <limits>
#include <cerrno>
#include <cstring>
using namespace std;
struct Request
{
    string method, path, body;
    map<string, string> headers;
};
string lower_http(string s)
{
    for (size_t i = 0; i < s.size(); ++i)
        s[i] = static_cast<char>(tolower(static_cast<unsigned char>(s[i])));
    return s;
}
bool receive_request(Socket client, Request& r)
{
    const size_t max_header = 16384, max_body = 1024 * 1024;
#ifdef _WIN32
    DWORD timeout = 2000;
    setsockopt(client, SOL_SOCKET, SO_RCVTIMEO, reinterpret_cast<const char*>(&timeout),
               sizeof(timeout));
    setsockopt(client, SOL_SOCKET, SO_SNDTIMEO, reinterpret_cast<const char*>(&timeout),
               sizeof(timeout));
#else
    timeval timeout = {2, 0};
    setsockopt(client, SOL_SOCKET, SO_RCVTIMEO, &timeout, sizeof(timeout));
    setsockopt(client, SOL_SOCKET, SO_SNDTIMEO, &timeout, sizeof(timeout));
#endif
    string bytes;
    char buffer[4096];
    size_t end;
    while ((end = bytes.find("\r\n\r\n")) == string::npos)
    {
        int n = static_cast<int>(recv(client, buffer, sizeof(buffer), 0));
        if (n <= 0)
            return false;
        bytes.append(buffer, n);
        if (bytes.size() > max_header + sizeof(buffer))
            return false;
    }
    if (end > max_header)
        return false;
    istringstream header(bytes.substr(0, end));
    string line, version, extra;
    if (!getline(header, line))
        return false;
    istringstream first(line);
    if (!(first >> r.method >> r.path >> version) || (first >> extra) || version != "HTTP/1.1")
        return false;
    while (getline(header, line))
    {
        size_t colon = line.find(':');
        if (colon == string::npos)
            return false;
        string key = lower_http(line.substr(0, colon));
        string value = line.substr(colon + 1);
        while (!value.empty() && (value.back() == '\r' || value.back() == ' '))
            value.pop_back();
        size_t start = value.find_first_not_of(" \t");
        value = start == string::npos ? "" : value.substr(start);
        if (r.headers.count(key))
            return false;
        r.headers[key] = value;
    }
    if (r.headers.count("transfer-encoding"))
        return false;
    size_t length = 0;
    if (r.headers.count("content-length"))
    {
        string value = r.headers["content-length"];
        if (value.empty())
            return false;
        for (size_t i = 0; i < value.size(); ++i)
        {
            if (value[i] < '0' || value[i] > '9')
                return false;
            length = length * 10 + static_cast<unsigned>(value[i] - '0');
            if (length > max_body)
                return false;
        }
    }
    r.body = bytes.substr(end + 4);
    if (r.body.size() > length)
        return false;
    while (r.body.size() < length)
    {
        int n = static_cast<int>(recv(client, buffer, min(sizeof(buffer), length - r.body.size()), 0));
        if (n <= 0)
            return false;
        r.body.append(buffer, n);
    }
    return true;
}
void respond(Socket client, const string& body, const string& status = "200 OK",
             const string& type = "text/html; charset=utf-8", const string& extra = "")
{
    string data =
        "HTTP/1.1 " + status + "\r\nContent-Type: " + type +
        "\r\nContent-Length: " + to_string(body.size()) +
        "\r\nConnection: close\r\nCache-Control: no-store\r\nX-Content-Type-Options: "
        "nosniff\r\nReferrer-Policy: same-origin\r\nContent-Security-Policy: default-src 'none'; "
        "style-src 'unsafe-inline'; img-src data:; form-action 'self'; frame-ancestors 'none'\r\n" +
        extra + "\r\n" + body;
    size_t sent = 0;
    while (sent < data.size())
    {
        int n = static_cast<int>(send(client, data.data() + sent,
                                      static_cast<int>(min(size_t(65536), data.size() - sent)), 0));
        if (n <= 0)
            break;
        sent += static_cast<size_t>(n);
    }
}
int hex_digit(char c)
{
    if (c >= '0' && c <= '9')
        return c - '0';
    if (c >= 'a' && c <= 'f')
        return c - 'a' + 10;
    if (c >= 'A' && c <= 'F')
        return c - 'A' + 10;
    return -1;
}
bool decode_form(const string& s, string& out)
{
    out.clear();
    for (size_t i = 0; i < s.size(); ++i)
    {
        if (s[i] == '+')
            out += ' ';
        else if (s[i] == '%')
        {
            if (i + 2 >= s.size() || hex_digit(s[i + 1]) < 0 || hex_digit(s[i + 2]) < 0)
                return false;
            char c = static_cast<char>(16 * hex_digit(s[i + 1]) + hex_digit(s[i + 2]));
            if (c == '\0')
                return false;
            out += c;
            i += 2;
        }
        else if (s[i] == '\0')
            return false;
        else
            out += s[i];
    }
    return true;
}
bool parse_form(const string& body, map<string, string>& fields)
{
    size_t start = 0;
    while (start < body.size())
    {
        size_t end = body.find('&', start);
        if (end == string::npos)
            end = body.size();
        string part = body.substr(start, end - start);
        size_t eq = part.find('=');
        string key, value;
        if (eq == string::npos || !decode_form(part.substr(0, eq), key) ||
            !decode_form(part.substr(eq + 1), value) || fields.count(key))
            return false;
        fields[key] = value;
        start = end + 1;
    }
    return true;
}
// 浏览器文件选择器发送 multipart；只接受命名字段，不将上传文件写到磁盘。
bool parse_multipart(const Request& r, map<string, string>& fields)
{
    string type = r.headers.at("content-type");
    size_t b = type.find("boundary=");
    if (b == string::npos)
        return false;
    string boundary = type.substr(b + 9);
    if (boundary.size() > 1 && boundary.front() == '"' && boundary.back() == '"')
        boundary = boundary.substr(1, boundary.size() - 2);
    if (boundary.empty() || boundary.size() > 200)
        return false;
    string marker = "--" + boundary;
    size_t pos = 0;
    while (r.body.compare(pos, marker.size(), marker) == 0)
    {
        pos += marker.size();
        if (r.body.compare(pos, 2, "--") == 0)
            return true;
        if (r.body.compare(pos, 2, "\r\n") != 0)
            return false;
        pos += 2;
        size_t end = r.body.find("\r\n\r\n", pos);
        if (end == string::npos || end - pos > 4096)
            return false;
        string head = r.body.substr(pos, end - pos);
        size_t name = head.find("name=\"");
        if (name == string::npos)
            return false;
        name += 6;
        size_t quote = head.find('"', name);
        if (quote == string::npos)
            return false;
        string key = head.substr(name, quote - name);
        pos = end + 4;
        end = r.body.find("\r\n" + marker, pos);
        if (end == string::npos || fields.count(key))
            return false;
        fields[key] = r.body.substr(pos, end - pos);
        pos = end + 2;
    }
    return false;
}

// 只在“地址已占用”时自动换端口；权限/网络错误保留真实原因。
Socket open_listener(int& port, bool automatic_port, string& error)
{
    Socket server = socket(AF_INET, SOCK_STREAM, 0);
    if (server == INVALID_FD)
    {
        error = "无法创建本地套接字";
        return INVALID_FD;
    }
    int yes = 1;
#ifdef _WIN32
    setsockopt(server, SOL_SOCKET, SO_EXCLUSIVEADDRUSE, reinterpret_cast<const char*>(&yes),
               sizeof(yes));
#else
    setsockopt(server, SOL_SOCKET, SO_REUSEADDR, &yes, sizeof(yes));
#endif
    sockaddr_in address = {};
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    const int preferred = port;
    for (int attempt = 0;; ++attempt)
    {
        int candidate = attempt == 0
                            ? preferred
                            : (attempt < 20 && preferred + attempt <= 65535 ? preferred + attempt : 0);
        address.sin_port = htons(static_cast<unsigned short>(candidate));
        if (::bind(server, reinterpret_cast<sockaddr*>(&address), sizeof(address)) == 0)
            break;
#ifdef _WIN32
        int code = WSAGetLastError();
        bool occupied = code == WSAEADDRINUSE;
        string detail = "Windows 错误码 " + to_string(code);
#else
        int code = errno;
        bool occupied = code == EADDRINUSE;
        string detail = strerror(code);
#endif
        if (automatic_port && occupied && candidate != 0)
            continue;
        error = "绑定端口 " + to_string(candidate) + " 失败：" + detail;
        if (occupied)
            error += "。请省略端口参数，让程序自动选择空闲端口。";
        close_socket(server);
        return INVALID_FD;
    }
#ifdef _WIN32
    int length = sizeof(address);
#else
    socklen_t length = sizeof(address);
#endif
    if (getsockname(server, reinterpret_cast<sockaddr*>(&address), &length) != 0 ||
        listen(server, 16) != 0)
    {
        error = "建立本地监听失败";
        close_socket(server);
        return INVALID_FD;
    }
    port = ntohs(address.sin_port);
    return server;
}
