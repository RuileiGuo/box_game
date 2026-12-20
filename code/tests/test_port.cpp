#include "../src/http.cpp"
#include <iostream>
int main()
{
#ifdef _WIN32
    WSADATA wsa;
    if (WSAStartup(MAKEWORD(2, 2), &wsa))
        return 1;
#endif
    string error;
    int first = 0;
    Socket occupied = open_listener(first, false, error);
    if (occupied == INVALID_FD)
    {
        cerr << error << '\n';
        return 1;
    }
    int explicit_port = first;
    Socket blocked = open_listener(explicit_port, false, error);
    if (blocked != INVALID_FD || error.find("失败") == string::npos)
        return 2;
    int fallback = first;
    Socket available = open_listener(fallback, true, error);
    if (available == INVALID_FD || fallback == first || fallback == 0)
        return 3;
    close_socket(available);
    close_socket(occupied);
    cout << "PASS 3 TCP startup checks: bind, explicit conflict, automatic fallback\n";
}
