/*
 * 简易机器翻译器
 * 功能流程：
 *   1. 从 dict.txt 读取字典（数字/字母  数值映射）
 *   2. 从 input.txt 读取原始符号串，按字典转换后用链表存储
 *   3. 针对转换后的符号串进行六种计算并替换
 *   4. 对空格分隔的数据进行排序
 *   5. 将排序结果格式化写入 output.txt
 *
 * 计算规则：
 *   [a, b]  : a和b的最小公倍数
 *   {a, b}  : a和b的最大公约数
 *   (a/b/c) : a年b月c日是星期几
 *   (a, b)  : 组合数 C(a,b)
 *   <a, b>  : 员工周工资（含加班规则）
 *   (a)     :a的阶乘
 */

#include <iostream>
#include <fstream>
#include <string>
#include <map>
#include <vector>
#include <algorithm>
#include <sstream>
#include <cctype>
#include <climits>
using namespace std;

// ==================== 链表结构 ====================

struct Node {
    string data;    // 节点数据
    Node* next;     // 后继指针
    Node(const string& d) : data(d), next(nullptr) {}
};

// 链表类：管理转换后的符号串
class LinkedList {
private:
    Node* head;
    Node* tail;

public:
    LinkedList() : head(nullptr), tail(nullptr) {}

    ~LinkedList() {
        Node* curr = head;
        while (curr) {
            Node* tmp = curr;
            curr = curr->next;
            delete tmp;
        }
    }

    // 尾部添加节点
    void append(const string& data) {
        Node* node = new Node(data);
        if (!head) {
            head = tail = node;
        } else {
            tail->next = node;
            tail = node;
        }
    }

    // 获取头节点
    Node* getHead() const { return head; }

    // 将链表中所有节点的数据收集到vector
    vector<string> collectData() const {
        vector<string> result;
        Node* curr = head;
        while (curr) {
            result.push_back(curr->data);
            curr = curr->next;
        }
        return result;
    }

    // 遍历链表，对每个节点应用处理函数
    void processEach(void (*func)(Node*)) {
        Node* curr = head;
        while (curr) {
            func(curr);
            curr = curr->next;
        }
    }
};

// ==================== 工具函数 ====================

// 判断字符是否为括号或计算符号
bool isOperator(char c) {
    return c == '(' || c == ')' || c == '[' || c == ']' ||
           c == '{' || c == '}' || c == '<' || c == '>' ||
           c == ',' || c == '/';
}

// 从字符串中解析整数
long long parseNumber(const string& s, size_t& pos) {
    while (pos < s.length() && !isdigit(s[pos])) pos++;
    long long num = 0;
    while (pos < s.length() && isdigit(s[pos])) {
        num = num * 10 + (s[pos] - '0');
        pos++;
    }
    return num;
}

// ==================== 数学计算函数 ====================

// 最大公约数（欧几里得算法）
long long gcd(long long a, long long b) {
    a = abs(a); b = abs(b);
    while (b) {
        long long t = b;
        b = a % b;
        a = t;
    }
    return a;
}

// 最小公倍数
long long lcm(long long a, long long b) {
    if (a == 0 || b == 0) return 0;
    return a / gcd(a, b) * b;
}

// 阶乘
long long factorial(long long n) {
    if (n < 0) return 0;
    if (n <= 1) return 1;
    long long result = 1;
    for (long long i = 2; i <= n; i++) {
        result *= i;
    }
    return result;
}

// 组合数 C(n, k) = n! / (k! * (n-k)!)
long long combination(long long n, long long k) {
    if (k < 0 || k > n) return 0;
    if (k == 0 || k == n) return 1;
    // 使用乘法形式避免大数溢出：C(n,k) = ∏(n-k+i)/i
    k = min(k, n - k);
    long long result = 1;
    for (long long i = 1; i <= k; i++) {
        result = result * (n - k + i) / i;
    }
    return result;
}

// 判断是否为闰年（公历规则）
bool isLeapYear(long long year) {
    if (year % 400 == 0) return true;
    if (year % 100 == 0) return false;
    return year % 4 == 0;
}

// 获取某月的天数
int daysInMonth(long long year, int month) {
    static const int days[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    if (month == 2 && isLeapYear(year)) return 29;
    return days[month - 1];
}

// 计算给定日期是星期几（公元1年1月1日是星期一，返回1~7）
int dayOfWeek(long long year, int month, int day) {
    // 计算从公元1年1月1日到目标日期的总天数
    long long totalDays = 0;

    // 加上整年的天数（year - 1 年）
    for (long long y = 1; y < year; y++) {
        totalDays += isLeapYear(y) ? 366 : 365;
    }

    // 加上当年已过月份的天数
    for (int m = 1; m < month; m++) {
        totalDays += daysInMonth(year, m);
    }

    // 加上当月已过天数
    totalDays += (day - 1);

    // 公元1年1月1日是星期一 → 返回值1
    return (int)(totalDays % 7) + 1;
}

// 计算员工周工资
// 规则：时间<=0或>168(一周总小时数)输出0
//       >60小时：超出60部分按3倍工资
//       40~60小时：超出40部分按1.5倍工资
//       <=40小时：正常工资
long long calculateSalary(long long hours, long long hourlyWage) {
    if (hours < 0 || hours > 168) return 0;
    if (hours <= 0) return 0;

    long long salary = 0;
    if (hours > 60) {
        salary += 40 * hourlyWage;                    // 前40小时正常
        salary += 20 * hourlyWage * 3 / 2;            // 40~60小时1.5倍（20小时）
        salary += (hours - 60) * hourlyWage * 3;      // 超过60小时3倍
    } else if (hours > 40) {
        salary += 40 * hourlyWage;                    // 前40小时正常
        salary += (hours - 40) * hourlyWage * 3 / 2;  // 超出40小时1.5倍
    } else {
        salary += hours * hourlyWage;                 // 全部正常
    }
    return salary;
}

// ==================== 模式匹配与计算 ====================
string tryCompute(const string& token) {
    if (token.empty()) return "";

    size_t len = token.length();
    char first = token[0];
    char last = token[len - 1];

    //[a, b] 最小公倍数
    if (first == '[' && last == ']') {
        // 提取中间部分
        string inner = token.substr(1, len - 2);
        size_t commaPos = inner.find(',');
        if (commaPos != string::npos) {
            long long a = stoll(inner.substr(0, commaPos));
            long long b = stoll(inner.substr(commaPos + 1));
            return to_string(lcm(a, b));
        }
    }

    //{a, b} 最大公约数
    if (first == '{' && last == '}') {
        string inner = token.substr(1, len - 2);
        size_t commaPos = inner.find(',');
        if (commaPos != string::npos) {
            long long a = stoll(inner.substr(0, commaPos));
            long long b = stoll(inner.substr(commaPos + 1));
            return to_string(gcd(a, b));
        }
    }

    //(a/b/c) 日期→星期几
    if (first == '(' && last == ')') {
        string inner = token.substr(1, len - 2);
        // 包含 '/' 表示日期格式
        if (inner.find('/') != string::npos) {
            size_t slash1 = inner.find('/');
            size_t slash2 = inner.find('/', slash1 + 1);
            if (slash1 != string::npos && slash2 != string::npos) {
                long long year  = stoll(inner.substr(0, slash1));
                int month        = stoi(inner.substr(slash1 + 1, slash2 - slash1 - 1));
                int day          = stoi(inner.substr(slash2 + 1));
                return to_string(dayOfWeek(year, month, day));
            }
        }
        //(a, b) 组合数
        if (inner.find(',') != string::npos) {
            size_t commaPos = inner.find(',');
            long long n = stoll(inner.substr(0, commaPos));
            long long k = stoll(inner.substr(commaPos + 1));
            return to_string(combination(n, k));
        }
        //(a) 阶乘
        if (inner.find(',') == string::npos && inner.find('/') == string::npos) {
            long long n = stoll(inner);
            return to_string(factorial(n));
        }
    }

    //<a, b> 员工工资
    if (first == '<' && last == '>') {
        string inner = token.substr(1, len - 2);
        size_t commaPos = inner.find(',');
        if (commaPos != string::npos) {
            long long hours = stoll(inner.substr(0, commaPos));
            long long wage  = stoll(inner.substr(commaPos + 1));
            return to_string(calculateSalary(hours, wage));
        }
    }

    // 不匹配任何模式
    return "";
}

// ==================== 字典读取与符号转换 ====================

// 从dict.txt读取映射表
map<char, string> buildDict(const string& filename) {
    map<char, string> dict;
    ifstream fin(filename);
    if (!fin.is_open()) {
        cerr << "错误：无法打开字典文件 " << filename << endl;
        return dict;
    }

    string key, value;
    while (fin >> key >> value) {
        if (!key.empty()) {
            dict[key[0]] = value;
        }
    }
    fin.close();

    cout << "字典加载完成，共 " << dict.size() << " 条映射：" << endl;
    for (auto& kv : dict) {
        cout << "  '" << kv.first << "' → \"" << kv.second << "\"" << endl;
    }
    return dict;
}

// 根据字典转换单个token中的每个字符
string convertToken(const string& token, const map<char, string>& dict) {
    string result;
    for (char c : token) {
        auto it = dict.find(c);
        if (it != dict.end()) {
            // 字典中有映射 → 使用映射值
            result += it->second;
        } else {
            // 无映射（括号、运算符或未定义的数字/字母）→ 保持原样
            result += c;
        }
    }
    return result;
}

// 读取input.txt，按字典转换，存入链表
LinkedList* readAndConvert(const string& filename, const map<char, string>& dict) {
    ifstream fin(filename);
    if (!fin.is_open()) {
        cerr << "错误：无法打开输入文件 " << filename << endl;
        return nullptr;
    }

    // 读取整行
    string line;
    getline(fin, line);
    fin.close();

    cout << "\n原始输入: " << line << endl;

    // 按空格分割
    LinkedList* list = new LinkedList();
    istringstream iss(line);
    string token;

    cout << "转换过程:" << endl;
    while (iss >> token) {
        string converted = convertToken(token, dict);
        cout << "  \"" << token << "\" → \"" << converted << "\"" << endl;
        list->append(converted);
    }

    return list;
}

// ==================== 链表处理（计算与替换） ====================

// 遍历链表，对每个节点尝试模式匹配并计算
void processNode(Node* node) {
    if (!node) return;
    string result = tryCompute(node->data);
    if (!result.empty()) {
        cout << "  计算: \"" << node->data << "\" → " << result << endl;
        node->data = result;
    }
}

// ==================== 排序与输出 ====================

// 将链表数据按数值排序后写入文件
void sortAndWrite(LinkedList* list, const string& filename) {
    // 收集所有节点数据
    vector<string> rawData = list->collectData();

    // 转换为整数进行数值排序
    vector<long long> numbers;
    for (const string& s : rawData) {
        numbers.push_back(stoll(s));
    }

    // 排序
    sort(numbers.begin(), numbers.end());

    // 写入文件
    ofstream fout(filename);
    if (!fout.is_open()) {
        cerr << "错误：无法创建输出文件 " << filename << endl;
        return;
    }

    fout << "排序结果 (" << numbers.size() << " 个数据项):" << endl;

    cout << "\n排序结果: ";
    for (size_t i = 0; i < numbers.size(); i++) {
        fout << numbers[i];
        cout << numbers[i];
        if (i < numbers.size() - 1) {
            fout << " ";
            cout << " ";
        }
    }
    fout << endl;
    cout << endl;

    fout.close();

    cout << "\n结果已写入 " << filename << endl;
}

// ==================== 主函数 ====================

int main() {
    // 1. 读取字典
    cout << "\n[步骤1] 读取字典文件 dict.txt" << endl;
    map<char, string> dict = buildDict("dict.txt");

    // 2. 读取输入文件并转换，存入链表
    cout << "\n[步骤2] 读取输入文件并转换符号，存入链表" << endl;
    LinkedList* list = readAndConvert("input.txt", dict);
    if (!list) {
        cerr << "程序终止：无法读取输入文件。" << endl;
        return 1;
    }

    // 3. 对链表中的符号串进行计算与替换
    cout << "\n[步骤3] 模式匹配与计算" << endl;
    list->processEach(processNode);

    // 打印处理后的链表内容
    cout << "\n处理后的链表内容: ";
    vector<string> processed = list->collectData();
    for (size_t i = 0; i < processed.size(); i++) {
        cout << processed[i];
        if (i < processed.size() - 1) cout << " ";
    }
    cout << endl;

    // 4. 排序并写入文件
    cout << "\n[步骤4] 排序并写入 output.txt" << endl;
    sortAndWrite(list, "output.txt");

    // 5. 清理
    delete list;
    cout << "  处理完成！" << endl;
    return 0;
}
