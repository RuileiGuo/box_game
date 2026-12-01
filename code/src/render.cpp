// =====================================================================
// render.cpp —— 所有屏幕显示（负责人：B）
//
// 只「读」Simulator 的数据来画图，不修改它。需要的数据：
//   sim.level()    关卡信息（Level）
//   sim.program()  机器人程序（vector<string>，第 i 条是 program[i-1]）
//   sim.state()    当前状态（State：输入带、输出带、空地、手上积木、pc ……）
//
// 依赖：core.cpp、levelfile.cpp、progress.cpp（必须在本文件之前被 #include）
// =====================================================================
#include <iostream>
#include <string>
#include <vector>
#include <cstdlib>
#include<sstream>
using namespace std;
string joinNumbers(const vector<long long>& v)
{
	string s;
	for (auto i=0;i<v.size();i++)
	{
		if (i!= 0) s+= ", "; 
		s+=to_string(v[i]);
	}
	return s;
}
string joinWords(const vector<string>& v)
{
	string s;
	for (auto i=0;i<v.size();i++)
	{
		if (i!=0) s+= ", ";
		s+=v[i];
	}
	return s;
}
// 清屏
void clearScreen() {
#ifdef _WIN32
    if (system("cls")) {}
#else
    if (system("clear")) {}
#endif
}

// 选关页面：列出所有关卡，标出 [已通过] / [未通过] / [未解锁]
void showLevelMenu(const vector<Level>& levels, const vector<int>& passedIds) {
    // TODO(B)：标题 + 每关一行 + 底部提示「输入关卡编号进入，输入 0 退出」
	cout<<"==========================================\n";
	
	cout<<"          机器人搬运工 · 选择关卡\n";
	
	cout<<"==========================================\n";
	
    //          用 hasPassed / isUnlocked 判断状态
    for (size_t i = 0; i < levels.size(); i++)
	{
		 cout << i + 1 << ". " <<'[';
		if(hasPassed(passedIds, levels[i].id))cout<<"已通过";
		else if(isUnlocked(levels, passedIds, i)) cout<<"未通过";
		else cout<<"未解锁";
		cout<<"] ";
		
		
		cout<< levels[i].name << endl;
	}
       cout<<"------------------------------------------\n";
	cout<<"  输入关卡编号进入，输入 0 退出\n";
	
}

// 关卡信息页：任务说明、输入序列、目标输出、空地数、可用指令集
void showLevelInfo(const Level& lv) {
    // TODO(B)

	cout << "========== 关卡 " << lv.id << "：" << lv.name << " ==========\n";
	cout << "任务：" << lv.description << endl;
	cout << "输入序列：" << joinNumbers(lv.input) << endl;
	cout << "目标输出：" << joinNumbers(lv.target) << endl;
	cout << "空地数量：" << lv.slotCount << endl;
	cout << "可用指令：" << joinWords(lv.allowed) << endl;
	cout << "==========================================" << endl;
	
	
  
}



// 把 s 用空格补到宽度 w（必须写在 makeBox 前面）
string padRight(const string& s, int w) {
	if ((int)s.size() >= w) return s;
	return s + string(w - s.size(), ' ');
}

// 画一个装着数字的小方框，返回 3 行；content 为空串时就是空方框
vector<string> makeBox(const string& content) {
	vector<string> b;
	b.push_back("+-----+");
	b.push_back("|" + padRight(" " + content, 5) + "|");
	b.push_back("+-----+");
	return b;
}

// 把 lines 里的每一行接到 col 的末尾
void addLines(vector<string>& col, const vector<string>& lines) {
	col.insert(col.end(), lines.begin(), lines.end());
}
// 取 col 的第 r 行；这一列没那么多行时返回空串
string getLine(const vector<string>& col, size_t r) {
	return r < col.size() ? col[r] : "";
}
// 画出当前游戏状态：
//   关卡信息、输入传送带、当前积木、机器人、空地（带编号）、输出传送带、
//   机器人程序（带行号），以及指向当前指令的箭头

void drawGame(const Simulator& sim) {
    const State& st = sim.state();
    const Level& lv = sim.level();
    const vector<string>& prog = sim.program();

    cout << "关卡 " << lv.id << "：" << lv.name << "    已执行 " << st.steps <<" 条" << endl;
    cout << "目标输出：" << joinNumbers(lv.target) << endl;
	
	
	const size_t SHOW = 6;   // 传送带最多画 6 个方框，多的用 ... 表示
	
	//  第 1 列：输入带 IN
	vector<string> colIn;
	colIn.push_back("  IN");
	for (size_t i = 0; i < st.inbox.size() && i < SHOW; i++)
		addLines(colIn, makeBox(to_string(st.inbox[i])));
	if (st.inbox.size()>SHOW) colIn.push_back("  ...");
	
	// ===== 第 2 列：手上积木 + 机器人小人 + 空地 =====
	vector<string> colMid;
	colMid.push_back("  HAND");
	if (st.hasHand) addLines(colMid, makeBox(to_string(st.hand)));
	else addLines(colMid, makeBox(""));

	//小人
	string op = "";
	if(st.lastLine >= 1 && st.lastLine <= (int)prog.size()) 
	{
		string s=trimSpace(prog[st.lastLine-1]);
		istringstream ss(s);
		string r;
		ss>>r;
		op=r;
		
		string eye=(st.steps%2)?"O O" : "- -";
		vector<string> robot;
		if (op == "inbox") 
		{
			robot={"      .--.", 
				"     /    \\", 
				"    |  " + eye + " |",
				"    |  __  |",
				"     \\____/", 
				" <- /|    |\\", 
				"   / |____| \\"};
		} else if (op == "outbox") {
			robot={"      .--.",
				"     /    \\", 
				"    |  " + eye + " |",
				"    |  __  |",
				"     \\____/",
				"    /|    |\\ ->",
				"   / |____| \\"};
		} else if (op == "copyto" || op == "add" || op == "sub") {
			robot={"      .--.", 
				"     /    \\", 
				"    |  " + eye + " |",
				"    |  __  |", 
				"     \\____/", 
				"     /|  |\\",
				"    _|__|_ "};
		} else if (op == "copyfrom") {
			robot={"      .--.", 
				"     /    \\", 
				"    |  " + eye + " |",
				"    |  __  |", 
		    	"     \\____/", 
				"     \\|  |/", 
				"      _|__|_ "};
		} else if (op == "jump" || op == "jumpifzero") {
			robot={"      .--.",
				"     /    \\", 
				"    |  " + eye + " |",
				"    |  __  |", 
				"     \\____/", 
				"    /|    |\\", 
				
				"   / |____| \\", 
				"      ?"};
		} else {
			robot={"      .--.",
				
				"     /    \\", 
				"    |  " + eye + " |", 
				"    |  __  |", 
				"     \\____/", 
				"    /|    |\\", 
				"   / |____| \\"};
		}
		
	for (int i=0;i<(int )robot.size();i++)
	{
		colMid.push_back(robot[i]);
		
	}
		colMid.push_back("   ");
		
	}
	
      // 空地
	if (lv.slotCount == 0) {
		colMid.push_back(" (no slots)");
	} else {
		string top, mid, bot, num;
		for (int i = 0; i < lv.slotCount; i++) {
			vector<string> b = makeBox(st.slotHas[i] ? to_string(st.slotVal[i]) : "");
			top += b[0] + " ";
			mid += b[1] + " ";
			bot += b[2] + " ";
			num += padRight("   " + to_string(i), 8);
		}
		colMid.push_back(top);
		colMid.push_back(mid);
		colMid.push_back(bot);
		colMid.push_back(num);
	}
	
	//第 3 列：输出带 OUT（最新的放最上面）
	vector<string> colOut;
	colOut.push_back("  OUT");
	for (size_t k = 0; k < st.outbox.size() && k < SHOW; k++)
		addLines(colOut, makeBox(to_string(st.outbox[st.outbox.size() - 1 - k])));
	if (st.outbox.size() > SHOW) colOut.push_back("  ...");
	
	//第 4 列：程序 CODE（箭头指 pc / lastLine）
	int arrow = (st.status == ST_RUNNING) ? st.pc : st.lastLine;
	vector<string> colCode;
	colCode.push_back("===== CODE =====");
	for (size_t i = 0; i < prog.size(); i++) {
		int no = (int)i + 1;                     
		string line = (no == arrow ? " > " : "   ") + padRight(to_string(no), 3) + trimSpace(prog[i]);
		if (st.status == ST_ERROR && no == st.errorLine) line += "   <-- Error";
		colCode.push_back(line);
	}
	
	
	int midWidth = 8 * lv.slotCount + 2;
    if (midWidth<16) midWidth=16;
	
	
	size_t h = colIn.size();                      
	if (colMid.size() > h) h = colMid.size();
	if (colOut.size() > h) h = colOut.size();
	if (colCode.size() > h) h = colCode.size();
	
	for (size_t r = 0; r < h; r++) {
		cout << padRight(getLine(colIn, r), 10)
		<< padRight(getLine(colMid, r), midWidth)
		<< padRight(getLine(colOut, r), 10)
		<< "| " << getLine(colCode, r) << endl;
	}
	cout << "----------------" << endl;
}

// 关卡结束后的结果页：Success / Fail / Error on instruction X，
// 再加统计信息（执行指令数）和结束原因 st.message
void showResult(const Simulator& sim) {
    const State& st = sim.state();

	cout << "==========================================" << endl;
    cout << "结果：" << sim.resultText() << endl;
	cout << "原因：" << st.message << endl;
	cout << "共执行指令：" << st.steps << " 条" << endl;
	
	if (!sim.isSuccess() && st.status != ST_ERROR)
	{
		cout << "你的输出：" << joinNumbers(st.outbox) << endl;
		cout << "目标输出：" << joinNumbers(sim.level().target) << endl;
	}
	cout << "==========================================" << endl;
	
}
