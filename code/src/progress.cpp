// =====================================================================
// progress.cpp —— 过关存档（负责人：B）
//
// 存档文件 progress.txt：每行一个已通过的关卡 id，例如
//     1
//     2
// 文件不存在时视为一关都没过。
//
// 依赖：core.cpp、levelfile.cpp（必须在本文件之前被 #include）
// =====================================================================
#include <fstream>
#include <string>
#include <vector>
using namespace std;

const string PROGRESS_FILE = "progress.txt";

// 读取存档，返回所有已通过关卡的 id
vector<int> loadProgress() {
    vector<int> passedIds;
	ifstream fin(PROGRESS_FILE.c_str());
	int id;
	while (fin >> id)
	{
		passedIds.push_back(id);
	}
	
	return passedIds;
    // TODO(B)：用 ifstream 打开 PROGRESS_FILE，逐个读入整数放进 passedIds
    //          文件打不开就直接返回空的 passedIds
   
}

// 把已通过关卡的 id 写回存档（覆盖原文件）
void saveProgress(const vector<int>& passedIds)
{
	ofstream fout(PROGRESS_FILE.c_str());
	for (auto it = passedIds.begin(); it != passedIds.end(); ++it)
	{
		fout << *it << endl;
	}

    // TODO(B)：用 ofstream 打开 PROGRESS_FILE，每行写一个 id
    
}

// levelId 这一关是否已经通过
bool hasPassed(const vector<int>& passedIds, int levelId) 
{
	for(int i=0;i<(int )passedIds.size();i++)
	{
		if(levelId==passedIds[i]) return true;
		
	}
    // TODO(B)：遍历 passedIds 查找 levelId
    
    return false;
}

// 记录 levelId 已通过（已经记录过就不重复加），并立刻保存到文件
void markPassed(vector<int>& passedIds, int levelId) 
{
	if(hasPassed(passedIds,levelId))
	{
		return ;
		
	}
	else
	{
		passedIds.push_back(levelId);
		
		saveProgress(passedIds);
		
	}
    // TODO(B)：if (!hasPassed(...)) push_back，然后 saveProgress(passedIds)
    
}

// 关卡列表中第 index 个（从 0 开始）是否已解锁：
// 第 0 个永远解锁；其余的要求前一个关卡已通过
bool isUnlocked(const vector<Level>& levels, const vector<int>& passedIds, int index)
{
	
    // TODO(B)
    
    if(index == 0)return true;
	else
	{
		return hasPassed(passedIds,levels[index-1].id);
		
	}
}
