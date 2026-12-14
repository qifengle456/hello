/*====================================================================
 *  程 序 名：student_register.cpp
 *  程序功能：学生信息登记系统（单文件、结构体数组 + 函数）
 *      1. 录入学生信息      2. 浏览学生信息      3. 修改学生信息
 *      4. 删除学生信息      5. 查询学生信息      6. 按学号排序
 *      7. 按姓名排序        8. 按生日排序        0. 退出系统
 *  编 译：Visual Studio v145，C++17，/utf-8，控制台程序
 *  说 明：
 *      1. 全部代码放在本文件内，不包含自定义头文件，不读写数据文件；
 *      2. 数据保存在全局结构体数组 stu[MAX] 中，n 记录当前人数；
 *      3. 函数命名与设计文档一致：inputStudent / showAll / printTable /
 *         modifyStudent / deletestudent / searchStudent / sortById ...
 *====================================================================*/

#define NOMINMAX

#include <cstdio>
#include <iostream>
#include <fstream>
#include <cstring>
#include <iomanip>
#include <windows.h>
#include <io.h>

using namespace std;

/*--------------------------------------------------------------------
 *  一、数据定义
 *------------------------------------------------------------------*/

const int MAX = 100;              /* 最多能登记的学生人数 */

struct Student
{
    char id[20];                  /* 学号 */
    char name[20];                /* 姓名 */
    int  age;                     /* 年龄 */
    char sex[6];                  /* 性别 */
    char birth[12];               /* 出生年月，写成 2001-03-15 */
    char addr[50];                /* 地址 */
    char phone[15];               /* 电话 */
    char email[40];               /* 邮箱 */
};

Student stu[MAX];                 /* 学生数组 */
int n = 0;                        /* 当前人数，也是下一个空位的下标 */

/*--------------------------------------------------------------------
 *  二、显示宽度工具
 *------------------------------------------------------------------
 *  控制台上一个汉字占 2 列，而 UTF-8 下一个汉字是 3 个字节，
 *  不能拿 strlen 当宽度，必须按编码自己算，表格的竖线才对齐。
 *------------------------------------------------------------------*/

int displayWidth(const string& s)
{
    int width = 0;
    size_t p = 0;
    while (p < s.size())
    {
        unsigned char ch = static_cast<unsigned char>(s[p]);
        if (ch < 0x80)      { width += 1; p += 1; }
        else if (ch < 0xE0) { width += 1; p += 2; }
        else if (ch < 0xF0) { width += 2; p += 3; }
        else                { width += 2; p += 4; }
    }
    return width;
}

string padRight(const string& s, int width)
{
    int gap = width - displayWidth(s);
    if (gap <= 0) return s;
    return s + string(static_cast<size_t>(gap), ' ');
}

string padLeft(const string& s, int width)
{
    int gap = width - displayWidth(s);
    if (gap <= 0) return s;
    return string(static_cast<size_t>(gap), ' ') + s;
}

string padCenter(const string& s, int width)
{
    int gap = width - displayWidth(s);
    if (gap <= 0) return s;
    int left = gap / 2;
    return string(static_cast<size_t>(left), ' ') + s +
           string(static_cast<size_t>(gap - left), ' ');
}

string repeatText(const string& piece, int count)
{
    string out;
    for (int k = 0; k < count; ++k) out += piece;
    return out;
}

string fitText(const string& s, int width)
{
    if (displayWidth(s) <= width) return s;
    string out;
    int used = 0;
    size_t p = 0;
    while (p < s.size())
    {
        unsigned char ch = static_cast<unsigned char>(s[p]);
        size_t step = (ch < 0x80) ? 1 : (ch < 0xE0 ? 2 : (ch < 0xF0 ? 3 : 4));
        int w = (ch < 0x80) ? 1 : 2;
        if (used + w > width - 2) break;
        out.append(s, p, step);
        used += w;
        p += step;
    }
    return out + "..";
}

/* 把 C 字符串转成 string，方便交给上面几个函数处理 */
string toText(const char* text)
{
    return string(text == nullptr ? "" : text);
}

/*--------------------------------------------------------------------
 *  三、控制台与输入工具
 *------------------------------------------------------------------*/

/* 清屏：只有标准输出连着控制台时才调用 cls，重定向时不写控制字符 */
void clearScreen()
{
    if (_isatty(_fileno(stdout)))
    {
        system("cls");
    }
}

/* 清掉 cin >> 之后残留的那个换行符，否则后面的 getline / getchar 会读到空行 */
void clearBuf()
{
    cin.clear();
    cin.ignore(1024, '\n');
}

/* 按回车返回菜单 */
void pauseAndReturn()
{
    cout << "\n按回车键返回菜单...";
    cin.clear();
    cin.get();          /* 读掉用户按下的那个回车 */
}

/*--------------------------------------------------------------------
 *  四、查找与显示
 *------------------------------------------------------------------*/

/* 按学号查找，返回下标；找不到返回 -1 */
int findById(const char* id)
{
    for (int k = 0; k < n; ++k)
    {
        if (strcmp(stu[k].id, id) == 0) return k;
    }
    return -1;
}

/* 按姓名查找，返回下标；找不到返回 -1（姓名可能重复，只返回第一个） */
int findByName(const char* name)
{
    for (int k = 0; k < n; ++k)
    {
        if (strcmp(stu[k].name, name) == 0) return k;
    }
    return -1;
}

/* 打印表格的横线 */
void printLine()
{
    cout << "+" << repeatText("-", 12) << "+" << repeatText("-", 12) << "+"
         << repeatText("-", 4)  << "+" << repeatText("-", 4)  << "+"
         << repeatText("-", 10) << "+" << repeatText("-", 13) << "+"
         << repeatText("-", 22) << "+\n";
}

/* 打印整张学生信息表（浏览、排序后都用它） */
void printTable()
{
    printLine();
    cout << "|" << padCenter("学号", 12)
         << "|" << padCenter("姓名", 12)
         << "|" << padCenter("年龄", 4)
         << "|" << padCenter("性别", 4)
         << "|" << padCenter("出生年月", 10)
         << "|" << padCenter("电话", 13)
         << "|" << padCenter("邮箱", 22) << "|\n";
    printLine();

    for (int k = 0; k < n; ++k)
    {
        char age[8] = { 0 };
        sprintf_s(age, sizeof(age), "%d", stu[k].age);
        cout << "|" << padRight(fitText(toText(stu[k].id), 12), 12)
             << "|" << padRight(fitText(toText(stu[k].name), 12), 12)
             << "|" << padLeft(age, 4)
             << "|" << padCenter(fitText(toText(stu[k].sex), 4), 4)
             << "|" << padLeft(fitText(toText(stu[k].birth), 10), 10)
             << "|" << padLeft(fitText(toText(stu[k].phone), 13), 13)
             << "|" << padRight(fitText(toText(stu[k].email), 22), 22) << "|\n";
    }
    printLine();
}

/* 打印一条学生记录的明细 */
void showOne(int pos)
{
    cout << "学号：" << stu[pos].id << "\n";
    cout << "姓名：" << stu[pos].name << "\n";
    cout << "年龄：" << stu[pos].age << "\n";
    cout << "性别：" << stu[pos].sex << "\n";
    cout << "出生年月：" << stu[pos].birth << "\n";
    cout << "地址：" << stu[pos].addr << "\n";
    cout << "电话：" << stu[pos].phone << "\n";
    cout << "邮箱：" << stu[pos].email << "\n";
}

/*--------------------------------------------------------------------
 *  五、录入与修改共用的数据读取
 *------------------------------------------------------------------*/

/* 依次读入一条记录的八个字段，写进 s。
   用 cin >> 读，字段之间有空白即可，读完后由调用者 clearBuf()。 */
void readStudentData(Student& s)
{
    cout << "学号：";
    cin >> s.id;
    cout << "姓名：";
    cin >> s.name;
    cout << "年龄：";
    cin >> s.age;
    cout << "性别：";
    cin >> s.sex;
    cout << "出生年月（如 2001-03-15）：";
    cin >> s.birth;
    cout << "地址：";
    cin >> s.addr;
    cout << "电话：";
    cin >> s.phone;
    cout << "E-mail：";
    cin >> s.email;
}

/*--------------------------------------------------------------------
 *  六、九个功能模块
 *------------------------------------------------------------------*/

/* 模块 1：录入学生信息（函数名与设计文档一致） */
void inputStudent()
{
    clearScreen();
    if (n >= MAX)
    {
        cout << "学生数量已满，无法继续录入！" << endl;
        pauseAndReturn();
        return;
    }
    cout << "=====录入学生信息=====" << endl;

    Student temp;
    readStudentData(temp);
    clearBuf();

    if (findById(temp.id) != -1)
    {
        cout << "该学号已经存在，本次录入取消。" << endl;
        pauseAndReturn();
        return;
    }

    stu[n] = temp;
    n++;
    cout << "录入成功，当前共有 " << n << " 位学生。" << endl;
    pauseAndReturn();
}

/* 模块 2：浏览学生信息 */
void showAll()
{
    clearScreen();
    if (n == 0)
    {
        cout << "目前还没有登记任何学生信息！" << endl;
        pauseAndReturn();
        return;
    }
    printTable();
    cout << "\t\t共有 " << n << " 位学生。" << endl;
    pauseAndReturn();
}

/* 模块 3：修改学生信息（先按学号找到，再整条重新录入） */
void modifyStudent()
{
    clearScreen();
    if (n == 0)
    {
        cout << "目前还没有登记任何学生信息！" << endl;
        pauseAndReturn();
        return;
    }

    char id[20] = { 0 };
    cout << "要修改的学号：";
    cin >> id;
    clearBuf();

    int pos = findById(id);
    if (pos == -1)
    {
        cout << "没有找到" << endl;
        pauseAndReturn();
        return;
    }

    cout << "当前信息：" << endl;
    showOne(pos);

    char oldId[20] = { 0 };
    strcpy_s(oldId, sizeof(oldId), stu[pos].id);

    cout << "=====请重新录入该学生信息=====" << endl;
    Student temp;
    strcpy_s(temp.id, sizeof(temp.id), stu[pos].id);
    strcpy_s(temp.name, sizeof(temp.name), stu[pos].name);
    temp.age = stu[pos].age;
    strcpy_s(temp.sex, sizeof(temp.sex), stu[pos].sex);
    strcpy_s(temp.birth, sizeof(temp.birth), stu[pos].birth);
    strcpy_s(temp.addr, sizeof(temp.addr), stu[pos].addr);
    strcpy_s(temp.phone, sizeof(temp.phone), stu[pos].phone);
    strcpy_s(temp.email, sizeof(temp.email), stu[pos].email);
    readStudentData(temp);
    clearBuf();

    if (strcmp(temp.id, oldId) != 0 && findById(temp.id) != -1)
    {
        cout << "该学号已被其他学生占用，本次修改取消。" << endl;
        pauseAndReturn();
        return;
    }

    stu[pos] = temp;
    cout << "修改成功" << endl;
    pauseAndReturn();
}

/* 模块 4：删除学生信息（找到后把后面的记录整体前移一位） */
void deletestudent()
{
    clearScreen();
    if (n == 0)
    {
        cout << "目前还没有登记任何学生信息！" << endl;
        pauseAndReturn();
        return;
    }

    char id[20] = { 0 };
    cout << "要删除的学号：";
    cin >> id;
    clearBuf();

    int pos = findById(id);
    if (pos == -1)
    {
        cout << "没有找到" << endl;
        pauseAndReturn();
        return;
    }

    for (int k = pos; k < n - 1; ++k)
    {
        stu[k] = stu[k + 1];
    }
    n--;
    memset(&stu[n], 0, sizeof(Student));

    cout << "删除成功" << endl;
    pauseAndReturn();
}

/* 模块 5：查询学生信息（按学号或按姓名） */
void searchStudent()
{
    clearScreen();
    if (n == 0)
    {
        cout << "没有信息" << endl;
        pauseAndReturn();
        return;
    }

    cout << "1. 按学号   2. 按姓名：";
    int op = 0;
    cin >> op;
    clearBuf();

    if (op == 1)
    {
        char id[20] = { 0 };
        cout << "输入学号：";
        cin >> id;
        clearBuf();
        int pos = findById(id);
        if (pos == -1)
        {
            cout << "未找到" << endl;
        }
        else
        {
            showOne(pos);
        }
    }
    else if (op == 2)
    {
        char name[20] = { 0 };
        cout << "输入姓名：";
        cin >> name;
        clearBuf();

        bool found = false;
        for (int k = 0; k < n; ++k)
        {
            if (strcmp(stu[k].name, name) == 0)
            {
                showOne(k);
                found = true;
            }
        }
        if (!found) cout << "未找到" << endl;
    }
    else
    {
        cout << "输入的编号无效" << endl;
    }
    pauseAndReturn();
}

/* 选排序方向：1 升序、2 降序，返回 true 表示升序 */
bool chooseOrder()
{
    cout << "1. 升序   2. 降序：";
    int op = 0;
    cin >> op;
    clearBuf();
    return op != 2;
}

/* 模块 6：按学号排序（选择排序） */
void sortById(bool ascending)
{
    for (int a = 0; a < n - 1; ++a)
    {
        int pick = a;
        for (int b = a + 1; b < n; ++b)
        {
            int cmp = strcmp(stu[b].id, stu[pick].id);
            if (ascending ? (cmp < 0) : (cmp > 0)) pick = b;
        }
        if (pick != a)
        {
            Student temp = stu[a];
            stu[a] = stu[pick];
            stu[pick] = temp;
        }
    }
}

/* 模块 7：按姓名排序（规则同学号） */
void sortByName(bool ascending)
{
    for (int a = 0; a < n - 1; ++a)
    {
        int pick = a;
        for (int b = a + 1; b < n; ++b)
        {
            int cmp = strcmp(stu[b].name, stu[pick].name);
            if (ascending ? (cmp < 0) : (cmp > 0)) pick = b;
        }
        if (pick != a)
        {
            Student temp = stu[a];
            stu[a] = stu[pick];
            stu[pick] = temp;
        }
    }
}

/* 模块 8：按生日排序。birth 存成 2001-03-15 这种定长格式，
   直接比字符串就等于先比年、再比月、再比日。 */
void sortByBirth(bool ascending)
{
    for (int a = 0; a < n - 1; ++a)
    {
        int pick = a;
        for (int b = a + 1; b < n; ++b)
        {
            int cmp = strcmp(stu[b].birth, stu[pick].birth);
            if (ascending ? (cmp < 0) : (cmp > 0)) pick = b;
        }
        if (pick != a)
        {
            Student temp = stu[a];
            stu[a] = stu[pick];
            stu[pick] = temp;
        }
    }
}

/* 排序模块的外壳：判空、选方向、调用排序、打印结果 */
void runSort(void (*sortFunction)(bool), const char* title)
{
    clearScreen();
    if (n == 0)
    {
        cout << "目前还没有登记任何学生信息！" << endl;
        pauseAndReturn();
        return;
    }

    cout << "=====" << title << "=====" << endl;
    bool ascending = chooseOrder();
    sortFunction(ascending);

    cout << "排序完成（" << (ascending ? "升序" : "降序") << "）：" << endl;
    printTable();
    pauseAndReturn();
}

/*--------------------------------------------------------------------
 *  七、菜单与主函数
 *------------------------------------------------------------------*/

/* 主菜单 */
void showMenu()
{
    clearScreen();
    cout << "+" << repeatText("-", 46) << "+" << endl;
    cout << "|" << padCenter("学生信息登记系统", 46) << "|" << endl;
    cout << "+" << repeatText("-", 46) << "+" << endl;
    cout << "|  " << padRight("0. 退出系统", 42) << "  |" << endl;
    cout << "|  " << padRight("1. 录入学生信息", 42) << "  |" << endl;
    cout << "|  " << padRight("2. 浏览学生信息", 42) << "  |" << endl;
    cout << "|  " << padRight("3. 修改学生信息", 42) << "  |" << endl;
    cout << "|  " << padRight("4. 删除学生信息", 42) << "  |" << endl;
    cout << "|  " << padRight("5. 查询学生信息", 42) << "  |" << endl;
    cout << "|  " << padRight("6. 按学号排序", 42) << "  |" << endl;
    cout << "|  " << padRight("7. 按姓名排序", 42) << "  |" << endl;
    cout << "|  " << padRight("8. 按生日排序", 42) << "  |" << endl;
    cout << "+" << repeatText("-", 46) << "+" << endl;
    cout << "请输入模块编号(0-8)：";
}

/* 按编号分发到对应的模块 */
void handleChoice(int choice)
{
    switch (choice)
    {
    case 1: inputStudent();                 break;
    case 2: showAll();                      break;
    case 3: modifyStudent();                break;
    case 4: deletestudent();                break;
    case 5: searchStudent();                break;
    case 6: runSort(sortById, "按学号排序");   break;
    case 7: runSort(sortByName, "按姓名排序"); break;
    case 8: runSort(sortByBirth, "按生日排序"); break;
    default:
        cout << "输入的模块编号无效！" << endl;
        pauseAndReturn();
        break;
    }
}

/* 主循环 */
void run()
{
    while (true)
    {
        showMenu();

        int choice = 0;
        cin >> choice;
        if (cin.eof())
        {
            cout << "\n输入已结束，程序退出。" << endl;
            return;
        }
        if (cin.fail())
        {
            cin.clear();
            clearBuf();
            continue;                   /* 输入的不是数字：重新显示菜单 */
        }
        clearBuf();

        if (choice < 0 || choice > 8)
        {
            cout << "输入的模块编号无效，请输入 0 到 8 之间的数字！" << endl;
            pauseAndReturn();
            continue;
        }
        if (choice == 0)
        {
            cout << "感谢使用学生信息登记系统，再见！" << endl;
            return;
        }
        handleChoice(choice);
    }
}

/* 程序入口 */
int main()
{
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);

    memset(stu, 0, sizeof(stu));
    n = 0;

    run();
    return 0;
}

