# 程设大作业 · B 的任务说明（上手版）

你好！这份文档带你从零开始，一步一步完成你负责的部分。**按顺序从第 0 步做到第 8 步就行**，每一步都按同样的格式写：

> **目标**：这一步做完，游戏会多出什么功能
> **A 提供什么**：可以直接拿来用、不用自己写的东西
> **你要完成什么**：需要你写的函数
> **一步一步做**：具体怎么写，附代码提示
> **怎么检查**：做完以后怎么确认写对了

遇到看不懂的地方随时问 A，不用不好意思。

---

## 第 0 步：先花 20 分钟搞懂我们在做什么

### 0.1 游戏怎么玩

原型是手机游戏 Human Resource Machine，作业文档最后有 B 站通关视频，**先看前 10 分钟**。

一句话概括：玩家写一段"机器人程序"，机器人照着程序搬积木，最后看输出传送带上的数字对不对。

举个例子，第 1 关要求把输入的 `1, 2` 原样搬到输出。玩家输入这样一段程序：

```
inbox     ← 从输入传送带拿起 1
outbox    ← 把 1 放到输出传送带
inbox     ← 拿起 2
outbox    ← 把 2 放到输出传送带
```

输出传送带上是 `1, 2`，和目标一样，于是显示 `Success`，这一关通过。

### 0.2 程序分成哪几块，你负责哪几块

玩家从打开游戏到通过一关，会依次经过下面这些环节。右边是负责这个环节的函数：

```
打开游戏
   │
   ▼
【选关页】 ─────────────────────── showLevelMenu()        render.cpp    你
   │  玩家输入关卡编号 ─────────── readIntInRange()       input.cpp     你
   │  （输入 0 就退出游戏）
   ▼
【检查是否解锁】 ────────────────── isUnlocked()           progress.cpp  你
   │  （没解锁：提示后回到选关页）
   ▼
【关卡信息页】 ──────────────────── showLevelInfo()        render.cpp    你
   ▼
【读入机器人程序】 ───── readProgramFromKeyboard()       input.cpp     你
   │                     或 readProgramFromFile()
   ▼
【逐步运行】  ┌─> 机器人执行一条指令 ── sim.step()         core.cpp      A
              │   画出当前画面 ──────── drawGame()          render.cpp    你
              │   等回车 / 暂停一下
              └── 还没结束就继续
   ▼
【结果页】 ─────────────────────── showResult()           render.cpp    你
   ▼
【通关就存档】 ──────────────────── markPassed()           progress.cpp  你
   │
   └──> 回到选关页
```

把这些环节按顺序串起来的是 `game.cpp`，A 已经帮你写好了骨架。

**一句话分工：A 管"机器人怎么动"，你管"玩家看到什么、输入什么、过关记录"。** 机器人执行指令、判断出错、判断是否通关，全部由 A 的 `core.cpp` 负责，你只需要会调用它。

### 0.3 你需要会的 C++ 知识

开始前对照检查一下，不熟的花一点时间复习课本：

- [ ] `string`：拼接 `s1 + s2`、取长度 `s.size()`、取第 i 个字符 `s[i]`、截取 `s.substr(起点, 长度)`
- [ ] `vector`：`v.push_back(x)`、`v.size()`、`v[i]`、用 `for` 遍历
- [ ] 函数：参数、返回值
- [ ] 结构体：用 `.` 访问成员，比如 `lv.name`
- [ ] 读写文件：`ifstream`、`ofstream`
- [ ] 读一整行：`getline(cin, s)`
- [ ] 数字转字符串：`to_string(x)`

代码里经常会看到这种写法：

```cpp
const State& st = sim.state();
```

它的意思是：给 `sim.state()` 返回的那个状态起个短名字叫 `st`，**只读不改**。之后写 `st.hand` 就等于写 `sim.state().hand`。照着用就行。

---

## 第 1 步：把项目跑起来

> **目标**：能编译并运行 `game.cpp`，看到关卡列表
> **A 提供什么**：一个压缩包《给B的项目包.zip》，里面是整个程序框架，解压就能编译运行
> **你要完成什么**：解压、配好编译环境、跑起来

### 1.1 解压项目包，认识里面的文件

A 会发给你《给B的项目包.zip》。解压到一个**路径里没有中文和空格**的文件夹（比如 `D:\chengshe`），里面是这样的：

```
给B的项目包/
├── B的任务说明.md      就是你正在看的这份文档
└── code/
    ├── src/
    │   ├── core.cpp        A 的：机器人模拟核心（临时版，能正常运行，你不要改）
    │   ├── levelfile.cpp   A 的：关卡列表（你不要改）
    │   ├── progress.cpp    ★ 你写：存档
    │   ├── input.cpp       ★ 你写：输入
    │   ├── render.cpp      ★ 你写：所有画面
    │   └── game.cpp        ★ 你的：主流程（骨架已经写好，能直接运行）
    └── programs/           四个关卡的参考程序 level1.txt ~ level4.txt
```

**程序框架已经全部搭好了**：6 个文件合在一起已经是一个能编译、能运行的游戏，只是你那 4 个文件里的函数还是"占位"的。打开 `progress.cpp`、`input.cpp`、`render.cpp` 看一眼：每个函数的名字、参数、注释都写好了，函数体里标着 `TODO(B)` 的地方就是要你写的，现在里面只有一两行凑数的代码，让程序能先编译通过。

### 1.2 关于 core.cpp

A 正式的 `core.cpp` 还在写。项目包里的 `core.cpp` 是 A 准备的**临时版**，功能完整，机器人能正常执行指令，所以**你不用等 A，现在就可以开始写界面**。

临时版和 A 正在写的正式版，函数名和用法完全一样。等 A 写完，他会把正式版发给你，到时直接替换这个文件（第 7 步）。在那之前不要修改它。

### 1.3 编译运行

任选一种：

- **Dev-C++**（最简单）：打开 `src/game.cpp`，按 F11 编译运行。第一次要在"工具 → 编译选项"里加上 `-std=c++11`。
- **VS Code + MinGW-w64**：在 `src` 文件夹里打开终端，输入 `g++ -std=c++11 -O2 game.cpp -o game`，再输入 `./game`（Windows 下是 `game.exe`）。
- **Visual Studio**：新建空项目，**只把 `game.cpp` 加进项目**，其他 .cpp 放在同一个文件夹但不加进项目。

**为什么只编译 `game.cpp`？** 我们约定不写头文件，`game.cpp` 开头用 `#include "core.cpp"` 这样的语句，把其他文件的内容"粘贴"进来，所以只编译它一个就够了。如果你把别的 .cpp 也加进了编译，会报 `multiple definition` 错误。

### 1.4 怎么检查

编译成功后运行，屏幕上应该出现：

```
1. 搬运工
2. 互减
3. 找相等
4. 零结尾求和
再见！
```

然后**程序立刻退出**。这是正常的：`input.cpp` 里的 `readIntInRange` 还没写，它现在总是返回 0，而 0 代表"退出"。看到这几行就说明框架跑通了，下一步就来写它。

如果编译报错，先检查三件事：编译选项里加了 `-std=c++11` 没有；6 个 .cpp 是不是都在同一个 `src` 文件夹里；是不是只编译了 `game.cpp`。还不行就把报错截图发给 A。

---

## 第 2 步：input.cpp —— 让程序听懂玩家的输入

> **目标**：玩家能选关、能用键盘或文件输入机器人程序，乱输入也不会让程序崩溃
>
> **A 提供什么**（在 core.cpp 里，直接调用就行）：
>
> - `trimSpace(s)`：去掉字符串首尾的空格、Tab、换行。例：`trimSpace("  12 ")` 得到 `"12"`
> - `parseInteger(s, v)`：判断 s 是不是一个整数，是的话结果存进 v 并返回 `true`。例：`"12"` 返回 true 且 v=12；`"abc"`、`"1.5"`、`""` 都返回 false
> - `readProgram(in, program)`：从文件里读机器人程序（第一行是条数 M，后面 M 行是指令）
>
> 另外模板里已经写好了 `readLine()`（读一整行并去掉首尾空白）和 `waitEnter(提示)`（等玩家按回车）。
>
> **你要完成什么**：`readIntInRange`、`readProgramFromKeyboard`、`readProgramFromFile`

**重要原则：所有输入都用 `readLine()` 先读一整行，再自己判断，不要用 `cin >> x`。** 原因有两个：

- 玩家输入 `abc` 时，`cin >> x` 会失败，之后所有的 `cin` 都会失效，程序卡死或死循环；
- `cin >> x` 之后紧接着 `getline`，会读到一个空行（上一行剩下的换行符），看起来就像"跳过了一次输入"。

### 2.1 readIntInRange：读一个范围内的整数

**作用**：显示提示文字，读玩家输入；不是 lo～hi 之间的整数就提示错误、重新读，直到合法为止。

**一步一步做**：

1. 写一个 `while (true)` 循环；
2. 循环里先输出提示文字 `prompt`；
3. 用 `readLine()` 读一行；
4. 用 `parseInteger` 判断是不是整数，再判断是不是在 lo～hi 之间；
5. 合法就 `return`，不合法就输出一句提示，回到第 2 步。

```cpp
int readIntInRange(const string& prompt, int lo, int hi) {
    while (true) {
        cout << prompt;
        string s = readLine();
        long long v;
        if (parseInteger(s, v) && v >= lo && v <= hi) return (int)v;
        cout << "输入无效，请输入 " << lo << " 到 " << hi << " 之间的整数。" << endl;
    }
}
```

**怎么检查**：编译运行，在选关页依次输入：

| 你输入 | 应该看到 |
|---|---|
| `abc` | 输入无效，请重新输入 |
| 直接按回车 | 输入无效 |
| `99` | 输入无效 |
| `2` | 该关卡尚未解锁（因为第 1 关还没过） |
| `1` | 进入第 1 关的信息页，然后让你选输入方式 |

### 2.2 readProgramFromKeyboard：用键盘输入程序

**作用**：先问玩家要输入几条指令，再一条一条读进来，存到 `program` 里。

**一步一步做**：

1. `program.clear()` 清空；
2. 用你刚写的 `readIntInRange` 读条数 M，范围 0～1000；
3. 循环 M 次：提示"第 i 条："，用 `getline(cin, line)` 读一行，`program.push_back(line)`；
4. 返回 `true`。

```cpp
bool readProgramFromKeyboard(vector<string>& program) {
    program.clear();
    int m = readIntInRange("请输入指令条数 M（0~1000）：", 0, 1000);
    for (int i = 1; i <= m; i++) {
        cout << "第 " << i << " 条：";
        string line;
        if (!getline(cin, line)) exit(0);   // 输入结束了就退出
        program.push_back(line);
    }
    return true;
}
```

**注意：读进来的指令不要检查对错，原样放进去。** 比如玩家输入 `ad 0`（拼错了），也照样放进去，等机器人执行到这一条时，A 的代码会报 `Error on instruction X`。题目规定"没执行到的错误指令不报错"，所以检查必须交给 A 的代码在执行时做。

**怎么检查**：进入第 1 关，选键盘输入，输入 `4`，再依次输入 `inbox`、`outbox`、`inbox`、`outbox`，选连续运行，最后应该显示 `Success`。

### 2.3 readProgramFromFile：从文件读程序

**作用**：问玩家文件路径，打开文件，读出程序。

**一步一步做**：

1. 提示"请输入程序文件路径："，用 `readLine()` 读路径；
2. 如果路径两头都是双引号，就去掉（Windows 里把文件拖进命令行窗口会自动加上引号）；
3. 用 `ifstream` 打开文件，打不开就提示并返回 `false`；
4. 调用 A 的 `readProgram(fin, program)` 读程序，失败就提示格式不对并返回 `false`；
5. 返回 `true`。

```cpp
bool readProgramFromFile(vector<string>& program) {
    cout << "请输入程序文件路径：";
    string path = readLine();
    if (path.size() >= 2 && path[0] == '"' && path[path.size() - 1] == '"')
        path = path.substr(1, path.size() - 2);
    ifstream fin(path.c_str());
    if (!fin) {
        cout << "打不开文件：" << path << endl;
        return false;
    }
    if (!readProgram(fin, program)) {
        cout << "文件格式不对：第一行应该是指令条数" << endl;
        return false;
    }
    return true;
}
```

**怎么检查**：

| 你输入的路径 | 应该看到 |
|---|---|
| `../programs/level1.txt`（程序在 `src` 里运行，`..` 表示上一级文件夹 `code`） | 正常读入，运行后 `Success` |
| 把 `level1.txt` 直接拖进命令行窗口（Windows 会自动填上带双引号的完整路径） | 同上 |
| `abc.txt`（不存在） | 打不开文件，按回车回到选关页 |

### 第 2 步完成标准

- [ ] 选关、选输入方式、选运行方式时，乱输入都会提示并让玩家重输
- [ ] 键盘输入和文件输入都能读入程序并运行

---

## 第 3 步：progress.cpp —— 记住玩家过了哪些关

> **目标**：通过的关卡会被记下来，关掉游戏再打开还在；只有通过前一关才能进入下一关
>
> **A 提供什么**：
>
> - 每个关卡有编号 `lv.id`（第 1 关是 1，第 2 关是 2……）
> - `getAllLevels()` 返回的关卡列表，顺序就是解锁顺序
>
> **你要完成什么**：`loadProgress`、`saveProgress`、`hasPassed`、`markPassed`、`isUnlocked`

**存档文件长什么样**：文件名是 `progress.txt`，每行一个已通过的关卡编号。比如过了第 1、2 关：

```
1
2
```

程序里用 `vector<int> passedIds` 存这些编号，上面这个文件对应 `passedIds = {1, 2}`。

### 3.1 loadProgress：读存档

打开文件，一个一个读整数放进 vector。文件不存在时 `while` 一次都不执行，直接返回空的 vector，正好表示"一关都没过"。

```cpp
vector<int> loadProgress() {
    vector<int> passedIds;
    ifstream fin(PROGRESS_FILE.c_str());
    int id;
    while (fin >> id) passedIds.push_back(id);
    return passedIds;
}
```

（读存档文件可以用 `fin >> id`，因为文件是程序自己写的，格式一定对。玩家的输入才需要防乱输入。）

### 3.2 saveProgress：写存档

```cpp
void saveProgress(const vector<int>& passedIds) {
    ofstream fout(PROGRESS_FILE.c_str());
    for (size_t i = 0; i < passedIds.size(); i++) fout << passedIds[i] << endl;
}
```

### 3.3 hasPassed：某一关过了没有

遍历 `passedIds`，找到 `levelId` 就返回 `true`，遍历完都没找到就返回 `false`。这个函数你自己写，三四行就够了。

### 3.4 markPassed：记录通过一关

1. 如果 `hasPassed(passedIds, levelId)` 是 `false`，就 `push_back(levelId)`（避免重复记录）；
2. 调用 `saveProgress(passedIds)`，马上存进文件。

### 3.5 isUnlocked：某一关能不能进

规则：列表里第一关（`index == 0`）永远能进；其他关要求**前一关**已经通过。

```cpp
bool isUnlocked(const vector<Level>& levels, const vector<int>& passedIds, int index) {
    if (index == 0) return true;
    return hasPassed(passedIds, levels[index - 1].id);
}
```

注意这里的 `index` 从 0 开始，是"列表里的第几个"，和关卡编号 `id` 不是一回事。

### 怎么检查

1. 删掉 `progress.txt`（如果有的话），运行游戏，输入 `2`，应该提示未解锁；
2. 通过第 1 关，退出游戏，找到 `progress.txt`，打开应该看到一行 `1`；
3. 重新运行游戏，输入 `2`，这次能进去了。

找不到 `progress.txt`？它会生成在"运行程序时所在的文件夹"。从 IDE 里运行和双击 exe 运行，这个位置可能不一样。

---

## 第 4 步：render.cpp（上）—— 三个简单页面

> **目标**：选关页能显示每关的状态；关卡信息页显示完整的任务说明；结果页显示结果和统计信息
>
> **A 提供什么**：
>
> - 关卡 `Level` 的所有信息：`lv.id`、`lv.name`、`lv.description`、`lv.input`、`lv.target`、`lv.slotCount`、`lv.allowed`
> - `sim.resultText()`：返回 `"Success"`、`"Fail"` 或 `"Error on instruction X"`，直接打印就行
> - `sim.isSuccess()`：是否通关
> - `sim.state().steps`：执行了多少条指令；`sim.state().message`：结束或出错的原因（中文）
> - 你自己在第 3 步写的 `hasPassed`、`isUnlocked`
>
> **你要完成什么**：`showLevelMenu`、`showLevelInfo`、`showResult`（`clearScreen` 已经写好）

### 4.1 先写两个小工具

`lv.input` 这种 vector 不能直接 `cout`，写两个函数把它们变成 `"3, 9, 5"` 这样的字符串：

```cpp
string joinNumbers(const vector<long long>& v) {
    string s;
    for (size_t i = 0; i < v.size(); i++) {
        if (i > 0) s += ", ";
        s += to_string(v[i]);
    }
    return s;
}

string joinWords(const vector<string>& v) {
    // 和上面一样，只是不需要 to_string，你照着写
}
```

### 4.2 showLevelMenu：选关页

**目标效果**：

```
==========================================
          机器人搬运工 · 选择关卡
==========================================
  1. [已通过] 搬运工
  2. [未通过] 互减
  3. [未解锁] 找相等
  4. [未解锁] 零结尾求和
------------------------------------------
  输入关卡编号进入，输入 0 退出
```

**一步一步做**：

1. 输出标题；
2. 遍历 `levels`，对第 i 个关卡判断状态：`hasPassed(passedIds, levels[i].id)` 为真就是"已通过"；否则 `isUnlocked(levels, passedIds, i)` 为真就是"未通过"；都不是就是"未解锁"；
3. 输出 `i + 1`、状态、关卡名（**玩家看到的编号从 1 开始**，所以是 `i + 1`）；
4. 输出底部提示。

小技巧：把状态写在关卡名**前面**。中文在命令行里的宽度不好对齐，状态放前面就天然对齐了。

### 4.3 showLevelInfo：关卡信息页

**目标效果**：

```
========== 关卡 2：互减 ==========
任务：对于输入序列中的每两个东西，先把第1个减去第2个……
输入序列：3, 9, 5, 1, -2, -2, 9, -9
目标输出：-6, 6, 4, -4, 0, 0, 18, -18
空地数量：3
可用指令：inbox, outbox, copyfrom, copyto, add, sub, jump, jumpifzero
==========================================
```

每一行就是一个 `cout`，数据都在 `lv` 里，用上 4.1 的两个小工具。

### 4.4 showResult：结果页

**目标效果**（三种情况）：

```
==========================================
  结果：Success
  原因：指令执行完成
  共执行指令：4 条
==========================================
```

```
==========================================
  结果：Fail
  原因：指令执行完成
  共执行指令：2 条
  你的输出：1
  目标输出：1, 2
==========================================
```

```
==========================================
  结果：Error on instruction 3
  原因：没有当前积木
  共执行指令：2 条
==========================================
```

**一步一步做**：

1. 先写 `const State& st = sim.state();`；
2. 输出 `sim.resultText()`、`st.message`、`st.steps`；
3. 如果没通关、也没出错（`!sim.isSuccess() && st.status != ST_ERROR`），再把玩家的输出 `st.outbox` 和目标 `sim.level().target` 都打出来，方便玩家找问题。

### 怎么检查

用附录 B 的参考程序和下面两个错误程序各跑一遍，三种结果页都要出现：

- 第 1 关只写 `inbox`、`outbox` 两条 → Fail
- 第 1 关写 `inbox`、`outbox`、`outbox` 三条 → Error on instruction 3

---

## 第 5 步：render.cpp（下）—— drawGame 游戏画面（最重要的一步）

> **目标**：画出作业文档图 2 那样的画面，机器人每执行一步就重画一次
>
> **A 提供什么**：`sim.state()` 里有当前时刻的一切信息，`sim.level()` 是关卡，`sim.program()` 是机器人程序
>
> **你要完成什么**：`drawGame(sim)`

### 5.1 画面上要有什么，数据从哪来

作业要求画面里必须有下面这 8 样东西（作业文档图 2 里红字标出的），每样都能在 A 提供的数据里找到：

| 画面元素 | 数据从哪来 |
|---|---|
| 关卡信息 | `sim.level().id`、`sim.level().name`、`sim.level().target` |
| 输入传送带 | `st.inbox`，`st.inbox[0]` 是下一个要拿的积木，`st.inbox.size()` 是还剩几个 |
| 当前积木（机器人手上的） | `st.hasHand` 为 `true` 时手上有积木，数字是 `st.hand` |
| 机器人 | 你自己用字符画一个小人 |
| 空地（带编号） | 一共 `sim.level().slotCount` 块；第 i 块上有没有积木看 `st.slotHas[i]`，数字是 `st.slotVal[i]` |
| 输出传送带 | `st.outbox`，按放入的先后顺序排列 |
| 机器人程序（带行号） | `sim.program()`，第 i 条指令是 `program[i - 1]` |
| 当前指令的箭头 | 运行中指向 `st.pc`（下一条要执行的）；结束后指向 `st.lastLine`（最后执行的）；出错时在 `st.errorLine` 那一行加标记 |

### 5.2 看一个具体例子

第 2 关，用附录 B 的参考程序执行了 4 条指令（`inbox`、`copyto 0`、`inbox`、`copyto 1`）之后，`st` 里的数据是：

```
st.inbox   = 5, 1, -2, -2, 9, -9     （3 和 9 已经被拿走了）
st.outbox  = （空）
st.hasHand = true,  st.hand = 9      （手上拿着 9）
st.slotHas = true, true, false        （0 号、1 号空地上有积木）
st.slotVal = 3,    9,    0            （2 号空地没有积木，它的数字没有意义）
st.pc = 5,  st.lastLine = 4,  st.steps = 4
st.status = ST_RUNNING
```

画出来的效果（这只是一种参考样式，你可以设计得更好看）：

```
关卡 2：互减    已执行 4 条指令
目标输出：-6, 6, 4, -4, 0, 0, 18, -18

  IN       HAND                       OUT     | ===== CODE =====
+-----+   +-----+                             |    1  inbox
| 5   |   | 9   |                             |    2  copyto 0
+-----+   +-----+                             |    3  inbox
+-----+    @   @                              |    4  copyto 1
| 1   |    -----                              |  > 5  copyfrom 0
+-----+    |@ @|                              |    6  sub 1
+-----+      +                                |    7  outbox
| -2  |     / \                               |    8  copyfrom 1
+-----+     | |                               |    9  sub 0
+-----+                                       |    10 outbox
| -2  |   +-----+ +-----+ +-----+             |    11 jump 1
+-----+   | 3   | | 9   | |     |             |
+-----+   +-----+ +-----+ +-----+             |
| 9   |      0       1       2                |
+-----+                                       |
+-----+                                       |
| -9  |                                       |
+-----+                                       |
```

对照一下：左边一列是输入带（5 在最上面，下一个就拿它）；中间是手上的 9、机器人、三块空地和编号；右边是输出带（现在是空的）；最右边是程序，箭头指着下一条要执行的第 5 条。

### 5.3 阶段一：先做一个"丑但完整"的版本

**不要一上来就追求上面那种并排的效果。** 先把所有信息一行一行往下打印，能从头玩通一关，再进入阶段二。

```cpp
void drawGame(const Simulator& sim) {
    const State& st = sim.state();
    const Level& lv = sim.level();
    const vector<string>& prog = sim.program();

    cout << "关卡 " << lv.id << "：" << lv.name << "    已执行 " << st.steps << " 条" << endl;

    cout << "输入带：";
    for (size_t i = 0; i < st.inbox.size(); i++) cout << st.inbox[i] << " ";
    cout << endl;

    cout << "手上：";
    if (st.hasHand) cout << st.hand; else cout << "（空）";
    cout << endl;

    // TODO：空地（编号 + 数字，没有积木的写"空"）
    // TODO：输出带（st.outbox）
    // TODO：程序，每行前面是行号，当前指令前面加 ">"（规则见 5.1 最后一行）
}
```

**怎么检查**：用第 2 关参考程序单步运行，每按一次回车，对照程序想一想这一步应该发生什么，看画面上的数字变化对不对。

### 5.4 阶段二：做成并排的漂亮版本

**思路："先分列，再按行拼"。**

1. 把画面分成 4 列：输入带、中间（手上积木 + 机器人 + 空地）、输出带、程序；
2. 每一列先做成一个 `vector<string>`，里面每个元素是这一列的一行；
3. 最后从第 0 行开始，把 4 列的第 r 行各自补空格到固定宽度，拼在一起输出。

**第 ① 步：准备 4 个小工具**（写在 render.cpp 里、drawGame 前面）：

```cpp
// 把 s 用空格补到宽度 w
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
```

drawGame 开头还是 5.3 里那三行（`st`、`lv`、`prog`），后面的代码都要用到它们。

**第 ② 步：输入带这一列**。最多画 6 个，多的用 `...` 表示：

```cpp
const size_t SHOW = 6;
vector<string> colIn;
colIn.push_back("  IN");
for (size_t i = 0; i < st.inbox.size() && i < SHOW; i++)
    addLines(colIn, makeBox(to_string(st.inbox[i])));
if (st.inbox.size() > SHOW) colIn.push_back("  ...");
```

**第 ③ 步：输出带这一列**。和输入带几乎一样，你照着写。区别是：建议把**最新放进去的画在最上面**，也就是第 k 个方框画 `st.outbox[st.outbox.size() - 1 - k]`。

**第 ④ 步：中间这一列**（先写 `vector<string> colMid;`），从上往下依次是：

1. 标题 `" HAND"`；
2. 手上有积木就 `addLines(colMid, makeBox(to_string(st.hand)))`；没有就放 3 行（中间一行写 `"  (empty)"`），**保持高度一样**，画面才不会上下跳；
3. 机器人小人，每行 `push_back` 一次，比如：
   ```
    @   @
    -----
    |@ @|
      +
     / \
     | |
   ```
   注意 C++ 字符串里的 `\` 要写成 `\\`；
4. 一个空行；
5. 空地：所有空地画在**同一行**，所以要把每个方框的第 0、1、2 行分别横着拼起来，再加一行编号：

```cpp
if (lv.slotCount == 0) {
    colMid.push_back(" (no slots)");
} else {
    string top, mid, bot, num;
    for (int i = 0; i < lv.slotCount; i++) {
        vector<string> b = makeBox(st.slotHas[i] ? to_string(st.slotVal[i]) : "");
        top += b[0] + " ";
        mid += b[1] + " ";
        bot += b[2] + " ";
        num += padRight("   " + to_string(i), 8);   // 一个方框加空格正好 8 个字符宽
    }
    colMid.push_back(top);
    colMid.push_back(mid);
    colMid.push_back(bot);
    colMid.push_back(num);
}
```

**第 ⑤ 步：程序这一列**，先算出箭头该指哪一行，再逐行生成：

```cpp
int arrow = (st.status == ST_RUNNING) ? st.pc : st.lastLine;
vector<string> colCode;
colCode.push_back("===== CODE =====");
for (size_t i = 0; i < prog.size(); i++) {
    int no = (int)i + 1;                                  // 行号从 1 开始
    string line = (no == arrow ? " > " : "   ") + padRight(to_string(no), 3) + trimSpace(prog[i]);
    if (st.status == ST_ERROR && no == st.errorLine) line += "   <-- Error";
    colCode.push_back(line);
}
```

（这里用 `trimSpace` 是为了去掉从 Windows 文件读进来时行尾可能带的 `\r`。）

**第 ⑥ 步：按行拼起来输出**：

```cpp
int midWidth = 8 * lv.slotCount + 2;
if (midWidth < 16) midWidth = 16;           // 中间列至少 16 个字符宽

size_t h = colIn.size();                     // 4 列里最高的那一列有多少行
if (colMid.size() > h) h = colMid.size();
if (colOut.size() > h) h = colOut.size();
if (colCode.size() > h) h = colCode.size();

for (size_t r = 0; r < h; r++) {
    cout << padRight(getLine(colIn, r), 10)
         << padRight(getLine(colMid, r), midWidth)
         << padRight(getLine(colOut, r), 10)
         << "| " << getLine(colCode, r) << endl;
}
```

在这几列的上面，再单独输出一两行关卡信息（关卡名、已执行步数、目标输出），就是 5.2 里看到的效果了。

**注意：4 列里只用英文、数字和符号，不要放中文。** 中文字符在命令行里占 2 格宽，但在 `string` 里占 3 个字节，`padRight` 算宽度时会算错，导致列对不齐。中文提示放在这 4 列的上方或下方单独成行就没问题。

### 怎么检查

- [ ] 第 2 关单步运行，每一步的画面都和你脑子里想的一致
- [ ] 第 1 关（0 块空地）显示 `(no slots)`，没有乱掉
- [ ] `-18` 这样的负数、两位数都能放进方框
- [ ] 输入带超过 6 个时显示 `...`
- [ ] 出错时那一行有 `<-- Error` 标记
- [ ] 运行结束后，箭头停在最后执行的那一条

---

## 第 6 步：game.cpp —— 看懂主流程，按需打磨

> **目标**：理解整个游戏是怎么串起来的，按自己的想法改进体验
>
> **A 提供什么**：已经写好的完整流程骨架，现在就能用
>
> **你要完成什么**：读懂它；可选地加一些改进

骨架里的 `playLevel` 函数就是第 0.2 节流程图里"一局游戏"的部分：

```
清屏 → showLevelInfo → 选输入方式并读程序 → 选单步/连续
→ 建 Simulator，setStepLimit(5000)（防止死循环停不下来）
→ 先画一次初始画面
→ 循环：等回车（单步）或暂停 300 毫秒（连续）→ sim.step() → 清屏 → drawGame
→ showResult → 等回车 → 返回是否通关
```

`main` 函数是选关循环：显示选关页 → 读编号 → 0 就退出 → 检查解锁 → `playLevel` → 通关就 `markPassed`。

可以考虑加的改进（都是可选的）：

- 连续模式让玩家选速度（快 / 中 / 慢，对应不同的暂停毫秒数）；
- 单步模式下输入 `q` 直接运行到结束；
- 一局结束后问"再玩一次 / 返回选关"。

**不要改各个函数的名字和参数**，要改先和 A 商量。

---

## 第 7 步：换上 A 的 core.cpp 联调

A 说"core.cpp 写好了"以后：

1. 用 A 发来的 `core.cpp` 替换你 `src` 里那份临时版；
2. 重新编译，把第 8 步的自测清单再跑一遍；
3. 有任何不对劲（比如临时版能过、A 的正式版不能过），把你输入的程序和看到的结果发给 A。

---

## 第 8 步：自测清单（全部打勾再交）

菜单和输入：

- [ ] 选关时输入 `abc`、空行、`99`、`-1`、`1 2`、`1.5`，都提示无效并让玩家重输，不崩溃、不死循环
- [ ] 选未解锁的关卡，提示未解锁
- [ ] 键盘输入程序时，指令条数输错能重输
- [ ] 文件不存在有提示；路径带双引号也能打开
- [ ] 关掉重开，过关记录还在；删掉 `progress.txt` 后回到全部未通过

游戏画面：

- [ ] 第 1～4 关都能用参考程序通关
- [ ] Success、Fail、Error 三种结果页都出现过
- [ ] 死循环程序（第 2 关只写一条 `jump 1`）连续运行一会儿后自己停下，显示 Fail
- [ ] 第 5 步"怎么检查"里的每一项

---

## 第 9 步：第 4 关（自由创新关卡）

现在第 4 关是 A 放的占位关卡"零结尾求和"（输入几段以 0 结尾的数，输出每段的和）。你可以直接用它，也可以自己设计一关。自己设计的话需要确定 4 件事：

1. 任务描述：一句话说清楚要做什么；
2. 输入序列和目标输出序列；
3. 空地数量和可用指令；
4. **一份能通关的参考程序**（自己在游戏里跑通过）。

把这 4 项发给 A，A 帮你加进代码。报告里要写这一关的设计思路和参考程序。

---

## 第 10 步：报告和视频中你负责的部分

**报告**：

- **整体游戏界面的设计**：选关页、关卡信息页、游戏画面、结果页的截图和说明，讲讲"先分列再拼行"的思路；
- **编译和运行说明**：用什么编译器、什么命令编译、怎么运行，让助教照着能一次跑起来；
- **第 4 关**：设计思路和参考程序。

**视频**（录屏演示所有功能和关卡，配字幕或配音），建议按这个顺序录：选关和"未解锁"提示 → 乱输入的处理 → 键盘输入程序 → 文件输入程序 → 单步运行和连续运行 → 第 1～4 关各通关一次 → 演示 Fail 和 Error → 关掉重开，过关记录还在。录完记得压缩，整个提交包不能超过 128 MB。

---

## 时间安排

| 时间 | 完成哪几步 |
|---|---|
| 第 1 周前半 | 第 0～2 步：看视频、跑通项目、写完 input.cpp |
| 第 1 周后半 | 第 3～4 步，加上第 5.3 节"丑但完整"的画面，能从头玩通第 1 关 |
| 第 2 周 | 第 5.4 节并排画面；第 6 步；第 7 步和 A 联调 |
| 第 3 周 | 第 8 步自测；第 9 步定下第 4 关；美化细节 |
| 最后几天 | 第 10 步：报告和录屏 |

每完成一步就发给 A 看一下，早发现问题比最后一起改轻松得多。

---

## 常见问题

**中文显示成乱码？** 确认源文件是用 UTF-8 编码保存的（VS Code 右下角可以看到和切换编码；Dev-C++ 默认可能不是 UTF-8，要另存为 UTF-8）。`game.cpp` 已经让 Windows 控制台按 UTF-8 显示。还是乱码就找 A。

**报 `multiple definition of ...`？** 你把 `game.cpp` 以外的 .cpp 也加进了编译，见 1.3 节。

**报 `'xxx' was not declared in this scope`？** 两种可能：一是函数名拼错了；二是你用了一个"在后面的文件里才定义"的函数。`#include` 的顺序是 core → levelfile → progress → input → render → game，后面的文件能用前面的，反过来不行。同一个文件里也是一样：要用的函数得写在使用它的函数前面（比如 `padRight` 要写在 `drawGame` 前面）。

**输入一次，程序跳过了下一次输入？** 你用了 `cin >> x`，改成 `readLine()` 加 `parseInteger`。

**画面闪烁？** `system("cls")` 清屏时会闪一下，这是正常现象，不影响得分。

**可以改 core.cpp 吗？** 不要改。OJ 提交的就是它，改坏了会影响一半的分数。需要什么功能就告诉 A。

---

## 协作和学术规范

- 代码不要传到公开的 GitHub 等网站（作业明确禁止）。用私有仓库，或者直接微信传文件，文件名带上日期，避免版本搞混。
- 可以参考其他同学的思路，但不能拷贝别人的代码，课程会查代码相似度。
- 你写的每一部分都要能讲清楚为什么这样写，报告里也要写小组分工。

---

## 附录 A：接口约定（A、B 两份文档中这一节完全相同）

这一节是你和 A 之间的"合同"：A 保证提供这些函数，你保证实现你那部分的函数。正文每一步里已经把要用到的部分讲过了，这里是完整版，写代码时忘了某个函数怎么用可以回来查。

### 文件与负责人

| 文件 | 负责人 | 内容 | 状态 |
|---|---|---|---|
| `src/core.cpp` | A | 关卡数据、指令解析、模拟器、OJ 入口 | 模板（签名已定，A 正在实现） |
| `src/levelfile.cpp` | A | 关卡列表 `getAllLevels()`；扩展：从文件读自定义关卡 | 已能用（返回 core.cpp 中的内置关卡）；文件扩展待做 |
| `src/progress.cpp` | B | 过关存档 | 模板（函数签名已写好，函数体待填） |
| `src/input.cpp` | B | 菜单输入、键盘/文件读取程序 | 模板 |
| `src/render.cpp` | B | 选关页、关卡信息页、游戏画面、结果页 | 模板 |
| `src/game.cpp` | B | 主程序：选关循环、一局游戏的流程 | 骨架已写好，可直接编译运行 |
| `main.cpp` | A | OJ 提交文件 = `src/core.cpp` 的副本 | A 写完 core.cpp 后复制 |
| `tests/test_core.cpp` | A | 核心自测，32 个用例，用来检查 A 的 core.cpp | 已写好 |
| `reference/core_reference.cpp` | A | 参考实现：A 对照、对拍用；A 写完前 B 临时顶替 core.cpp 用。**不放进提交包** | 可用 |

`game.cpp` 按下面的顺序 `#include` 其他文件，**后面的文件可以使用前面文件里的所有东西**，反过来不行：

```
core.cpp → levelfile.cpp → progress.cpp → input.cpp → render.cpp → game.cpp
```

编译只编译 `game.cpp`：`g++ -std=c++11 -O2 src/game.cpp -o game`。

规则：每个人只改自己负责的文件；需要对方的文件加功能或改接口，先说一声，由对方改。**函数签名一旦约定就不要随便改**，要改必须两人都同意，并同步更新两份文档的这一节。

### A 提供给 B 的（core.cpp）

```cpp
// ---------- 关卡 ----------
struct Level {
    int id;                    // 关卡编号（存档用它来记录）
    string name;               // 关卡名
    string description;        // 任务说明
    vector<long long> input;   // 输入传送带上的积木
    vector<long long> target;  // 目标输出序列
    int slotCount;             // 空地数量，编号 0 ~ slotCount-1
    vector<string> allowed;    // 本关可用指令，如 {"inbox", "outbox"}
};

// ---------- 小工具（B 可以直接用） ----------
string trimSpace(const string& s);                  // 去掉首尾空白（含 \r）
bool parseInteger(const string& s, long long& v);   // 严格解析整数，成功返回 true
bool readProgram(istream& in, vector<string>& program);
        // 从输入流读：第一行 M，接下来 M 行每行一条指令。M 读不出来返回 false

// ---------- 模拟器状态 ----------
enum Status { ST_RUNNING, ST_FINISHED, ST_ERROR };   // 运行中 / 正常结束 / 出错

struct State {
    deque<long long> inbox;    // 输入传送带，inbox[0] 是下一个要拿的积木
    vector<long long> outbox;  // 输出传送带，按放入顺序
    vector<bool> slotHas;      // slotHas[i]：第 i 块空地上有没有积木
    vector<long long> slotVal; // slotVal[i]：第 i 块空地上积木的数字
    bool hasHand;              // 机器人手上有没有积木
    long long hand;            // 手上积木的数字（hasHand 为 true 时才有意义）
    int pc;                    // 下一条要执行的指令编号（从 1 开始）
    int lastLine;              // 刚刚执行的指令编号（0 表示还没开始）
    long long steps;           // 已执行的指令数（统计信息）
    Status status;
    int errorLine;             // 出错的指令编号（status == ST_ERROR 时有效）
    bool timeout;              // 是否因超过步数上限而停止
    string message;            // 结束或出错的原因（中文），可以直接显示
};

// ---------- 模拟器 ----------
class Simulator {
public:
    Simulator(const Level& lv, const vector<string>& program);
    void setStepLimit(long long limit);  // 最大步数，默认 100 万；游戏里用 5000
    void reset();                        // 回到初始状态
    void step();                         // 执行一条指令
    void run();                          // 一直执行到结束
    bool isSuccess() const;              // 是否通关
    string resultText() const;           // "Success" / "Fail" / "Error on instruction X"
    const State& state() const;          // 当前状态（只读）
    const Level& level() const;          // 当前关卡
    const vector<string>& program() const; // 机器人程序，第 i 条是 program()[i-1]
};
```

### A 提供给 B 的（levelfile.cpp）

```cpp
vector<Level> getAllLevels();
        // 所有关卡，顺序 = 选关菜单顺序 = 解锁顺序。
        // 以后 A 做「关卡文件」扩展时只会往列表末尾追加，签名不变。
```

### B 提供的（game.cpp 会调用）

```cpp
// ---------- progress.cpp ----------
const string PROGRESS_FILE = "progress.txt";        // 每行一个已通过的关卡 id
vector<int> loadProgress();                         // 读存档；文件不存在返回空
void saveProgress(const vector<int>& passedIds);    // 写存档（覆盖）
bool hasPassed(const vector<int>& passedIds, int levelId);
void markPassed(vector<int>& passedIds, int levelId);   // 记录通过并立即保存
bool isUnlocked(const vector<Level>& levels, const vector<int>& passedIds, int index);
        // index 从 0 开始；第 0 关总是解锁，其余要求前一关已通过

// ---------- input.cpp ----------
string readLine();                                  // 读一整行并 trim；EOF 时退出程序
int readIntInRange(const string& prompt, int lo, int hi);   // 反复读到合法为止
bool readProgramFromKeyboard(vector<string>& program);      // 先问 M 再读 M 行
bool readProgramFromFile(vector<string>& program);          // 问路径→打开→readProgram
void waitEnter(const string& prompt);               // 等待回车

// ---------- render.cpp ----------
void clearScreen();
void showLevelMenu(const vector<Level>& levels, const vector<int>& passedIds);
void showLevelInfo(const Level& lv);
void drawGame(const Simulator& sim);                // 图2 那样的游戏画面
void showResult(const Simulator& sim);              // 结果 + 统计信息
```

### 两边都要遵守的约定

1. **程序行原样传给 Simulator**，B 不要提前检查指令对不对（题目要求没执行到的错误指令不报错，检查全部由 core 负责）。
2. **B 只读 `sim.state()`，不修改它**；改变状态只能通过 `step()` / `run()` / `reset()`。
3. 指令编号对外一律从 1 开始，空地编号从 0 开始，和作业文档一致。
4. 源文件统一用 **UTF-8** 编码保存，`game.cpp` 已在 Windows 下设置控制台为 UTF-8。
5. 只用 C++11，不用 `std::optional`、结构化绑定等 C++17 写法。


---

## 附录 B：四个关卡的参考程序

`code/programs/` 里已经有这四个文件，可以直接用来测试文件输入。

第 1 关 `level1.txt`：
```
4
inbox
outbox
inbox
outbox
```

第 2 关 `level2.txt`：
```
11
inbox
copyto 0
inbox
copyto 1
copyfrom 0
sub 1
outbox
copyfrom 1
sub 0
outbox
jump 1
```

第 3 关 `level3.txt`：
```
9
inbox
copyto 0
inbox
sub 0
jumpifzero 7
jump 1
copyfrom 0
outbox
jump 1
```

第 4 关 `level4.txt`（零结尾求和）：
```
14
inbox
copyto 0
sub 0
copyto 1
copyfrom 0
jumpifzero 12
add 1
copyto 1
inbox
copyto 0
jump 5
copyfrom 1
outbox
jump 1
```
