// =====================================================================
// input.cpp —— 读取用户输入（负责人：B）
//
// 原则：所有菜单输入都「先读一整行，再自己解析」，不要直接 cin >> x，
//       这样用户乱输入（字母、空行、多个数）时程序不会卡死或跳过下一次输入。
//
// 可以直接使用 core.cpp 里的工具函数：
//   trimSpace(s)           去掉首尾空白
//   parseInteger(s, v)     严格解析整数，成功返回 true
//   readProgram(in, prog)  从输入流读「第一行 M + M 行指令」
//
// 依赖：core.cpp（必须在本文件之前被 #include）
// =====================================================================
#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#include <cstdlib>
using namespace std;

// 读一整行并去掉首尾空白。遇到输入结束（EOF）时直接退出程序，防止死循环。
string readLine() {
    string s;
    if (!getline(cin, s)) exit(0);
    return trimSpace(s);
}

// 显示 prompt，反复读取直到用户输入 [lo, hi] 范围内的整数
int readIntInRange(const string& prompt, int lo, int hi) 
{
	while (1)
	{
		cout << prompt;
		string s=readLine();
		
		long long v;
		if (parseInteger(s, v) && v >= lo && v <= hi) return (int)v;
		cout<<"输入无效，请输入 "<<lo<< " 到 "<<hi<<" 之间的整数。"<<endl;
	}
}

// 键盘输入机器人程序：先问指令条数 M，再逐行读 M 条指令
// 成功返回 true
bool readProgramFromKeyboard(vector<string>& program) 
{
	program.clear();
	
		
		int m = readIntInRange("请输入指令条数 M（0~1000）：", 0, 1000);
		for (int i = 1; i <= m; i++) {
			cout << "第 " << i << " 条：";
			string line;
			if (!getline(cin, line)) exit(0);
			program.push_back(line);
		}
		return true;
	
    // TODO(B)：提示用户输入 M（readIntInRange，范围比如 0~1000）
    //          然后循环 M 次 getline，每次提示「第 i 条指令:」
   
}

// 文件输入机器人程序：询问文件路径，打开文件后调用 readProgram
// 文件打不开或格式不对返回 false（由调用者提示用户）
bool readProgramFromFile(vector<string>& program) {
	cout << "请输入程序文件路径：";
	string p;
	p=readLine();
	if(p.size() >= 2 && p[0] == '"' && p[p.size() - 1] == '"')
	{
		p=p.substr(1,p.size()-2);
		
	}
	ifstream fin(p.c_str());
	
	// 到 programs/ 和 ../programs/ 两个常见位置找一找
	if(!fin && p.find('/') == string::npos && p.find('\\') == string::npos)
	{
		const string dirs[] = {"programs/", "../programs/"};
		for (int i = 0; i < 2; i++)
		{
			fin.clear();                  
			fin.open((dirs[i] + p).c_str());
			if (fin) break;                  
		}
	}
	if(!fin)
	{
		cout<<"打不开："<<p<<endl;
		return false;
		
	}
    // TODO(B)：
    //   1. 提示输入路径，readLine()
    //   2. 如果路径两头有双引号（Windows 拖文件进窗口时会自动加），去掉
    //   3. ifstream fin(path.c_str()); if (!fin) return false;
    //   4. return readProgram(fin, program);
    if(!readProgram(fin, program))
	{
		cout<<"文件格式不对：第一行应该是指令条数"<<endl;
		return false;
		
	}
	return true;
	
}

// 显示 prompt 并等待用户按回车
void waitEnter(const string& prompt) {
    cout << prompt;
    readLine();
}
