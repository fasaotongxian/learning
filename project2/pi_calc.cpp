/*
 * 实验二：圆周率的数值计算方法
 * 比较5种方法的速度和精度，结果按level_acc从高到低排序输出到文件
 * 编译: g++ -std=c++17 -O2 pi_calc.cpp -o pi_calc
 * 运行: pi_calc [循环次数, 默认5, 最小5]
 */

#include <iostream>
#include <fstream>
#include <cmath>
#include <chrono>
#include <random>
#include <iomanip>
#include <vector>
#include <algorithm>
#include <string>

using namespace std;
using namespace chrono;

// 圆周率参考值 (硬编码, 不使用acos等库函数计算)
const double PI_REF = 3.14159265358979323846;

// 精度: level_acc = -log10(|计算值 - 参考π|)
double accuracy(double computed) {
    double err = fabs(computed - PI_REF);
    if (err < 1e-300) return 300.0; // 避免log10(0)
    return -log10(err);
}

// ------------------------------------------------------------
// 方法1: 蒙特卡洛法
// 在正方形[-1,1]×[-1,1]内随机撒点，圆内点数/总点数 ≈ π/4
// 循环次数 = 点数/1000
// ------------------------------------------------------------
double monte_carlo(int cycles, double &time_ms) {
    int n = cycles * 1000;
    mt19937 rng(42);
    uniform_real_distribution<double> dist(-1.0, 1.0);

    auto t0 = high_resolution_clock::now();

    long long inside = 0;
    for (int i = 0; i < n; i++) {
        double x = dist(rng);
        double y = dist(rng);
        if (x * x + y * y <= 1.0) inside++;
    }

    auto t1 = high_resolution_clock::now();
    time_ms = duration<double, milli>(t1 - t0).count();

    return 4.0 * inside / n;
}

// ------------------------------------------------------------
// 方法2: 割圆法
// 用圆内接正多边形面积逼近圆面积
// S(3·2^n) = S(3·2^{n-1}) / cos(60° / 2^{n-1})
// n=1时为正六边形, 循环次数=n
// ------------------------------------------------------------
double polygon(int cycles, double &time_ms) {
    auto t0 = high_resolution_clock::now();

    double sides = 6.0;                       // 从正六边形开始
    double area = 1.5 * sqrt(3.0);            // 正六边形面积 (R=1)

    for (int i = 2; i <= cycles; i++) {
        // 角度: π/sides 弧度 = 180°/sides 度
        area /= cos(PI_REF / sides);          // 边数加倍, 面积更新
        sides *= 2.0;
    }

    auto t1 = high_resolution_clock::now();
    time_ms = duration<double, milli>(t1 - t0).count();

    return area; // 逼近π
}

// ------------------------------------------------------------
// arctan的泰勒展开辅助函数
// arctan(x) = x - x^3/3 + x^5/5 - x^7/7 + ...
// ------------------------------------------------------------
double arctan_taylor(double x, int terms) {
    double sum = 0.0;
    double xpow = x;
    double x2 = x * x;
    for (int i = 0; i < terms; i++) {
        double term = xpow / (2.0 * i + 1.0);
        if (i % 2 == 0) sum += term;
        else            sum -= term;
        xpow *= x2;
    }
    return sum;
}

// ------------------------------------------------------------
// 方法3: 无穷级数法 (格雷戈里-莱布尼茨级数)
// π/4 = 1 - 1/3 + 1/5 - 1/7 + ...
// 循环次数 = 项数
// ------------------------------------------------------------
double gregory_leibniz(int cycles, double &time_ms) {
    auto t0 = high_resolution_clock::now();

    double sum = 0.0;
    for (int i = 0; i < cycles; i++) {
        double term = 1.0 / (2.0 * i + 1.0);
        if (i % 2 == 0) sum += term;
        else            sum -= term;
    }

    auto t1 = high_resolution_clock::now();
    time_ms = duration<double, milli>(t1 - t0).count();

    return 4.0 * sum;
}

// ------------------------------------------------------------
// 方法4: 梅钦法
// π = 16·arctan(1/5) - 4·arctan(1/239)
// 循环次数 = arctan展开的项数
// ------------------------------------------------------------
double machin(int cycles, double &time_ms) {
    auto t0 = high_resolution_clock::now();

    double a1 = arctan_taylor(1.0 / 5.0, cycles);
    double a2 = arctan_taylor(1.0 / 239.0, cycles);
    double pi = 16.0 * a1 - 4.0 * a2;

    auto t1 = high_resolution_clock::now();
    time_ms = duration<double, milli>(t1 - t0).count();

    return pi;
}

// ------------------------------------------------------------
// 方法5: 拉马努金法
// 1/π = 12·Σ(-1)^m·(6m)!·(545140134m+13591409)
//           / [(3m)!·(m!)^3·640320^(3m+3/2)]
// 循环次数 = m的最大值(项数)
// 使用递推关系避免大数溢出
// ------------------------------------------------------------
double ramanujan(int cycles, double &time_ms) {
    auto t0 = high_resolution_clock::now();

    const double A = 545140134.0;
    const double B = 13591409.0;
    const double C = 640320.0;
    const double C3 = C * C * C;              // 640320^3

    // m=0 的项: T(0) = B / C^(3/2)
    double term = B / (C * sqrt(C));
    double sum = term;

    // 递推: T(m) = T(m-1) * ratio
    for (int m = 1; m < cycles; m++) {
        // 分子: (6m-5)(6m-4)(6m-3)(6m-2)(6m-1)(6m)
        double num = 1.0;
        for (int j = -5; j <= 0; j++)
            num *= (6.0 * m + j);

        // 分母: (3m-2)(3m-1)(3m) * m^3
        double den = 1.0;
        for (int j = -2; j <= 0; j++)
            den *= (3.0 * m + j);
        den *= (double)m * m * m;

        double ratio = num / den / C3;

        term *= -ratio;                        // (-1)^m 因子
        term *= (A * m + B) / (A * (m - 1) + B); // 线性项比例

        sum += term;
    }

    double pi = 1.0 / (12.0 * sum);

    auto t1 = high_resolution_clock::now();
    time_ms = duration<double, milli>(t1 - t0).count();

    return pi;
}

// 储存结果的结构体
struct Result {
    string name;
    double pi;
    double acc;
    double time_ms;
};

int main(int argc, char *argv[]) {
    // 读取循环次数 (命令行参数或默认5)
    int cycles = 5;
    if (argc > 1) cycles = atoi(argv[1]);
    if (cycles < 5) cycles = 5;

    cout << fixed << setprecision(10);
    cout << "=== 圆周率计算方法比较 ===" << endl;
    cout << "循环次数: " << cycles << endl;
    cout << "参考值 PI = " << PI_REF << endl << endl;

    // 运行5种方法
    vector<Result> results;

    double pi_val, t;

    pi_val = monte_carlo(cycles, t);
    results.push_back({"蒙特卡洛法", pi_val, accuracy(pi_val), t});

    pi_val = polygon(cycles, t);
    results.push_back({"割圆法", pi_val, accuracy(pi_val), t});

    pi_val = gregory_leibniz(cycles, t);
    results.push_back({"格雷戈里-莱布尼茨级数", pi_val, accuracy(pi_val), t});

    pi_val = machin(cycles, t);
    results.push_back({"梅钦法", pi_val, accuracy(pi_val), t});

    pi_val = ramanujan(cycles, t);
    results.push_back({"拉马努金法", pi_val, accuracy(pi_val), t});

    // 按level_acc从高到低排序
    sort(results.begin(), results.end(),
         [](const Result &a, const Result &b) {
             return a.acc > b.acc;
         });

    // 输出到屏幕
    cout << "结果 (按精度降序):" << endl;
    for (const auto &r : results) {
        cout << r.name << " " << r.pi << " " << r.acc << " " << r.time_ms << "ms" << endl;
    }

    // 写入文件
    string filename = "pi_result_" + to_string(cycles) + ".txt";
    ofstream fout(filename);
    fout << fixed << setprecision(10); // 保留10位小数
    for (const auto &r : results) {
        fout << r.name << " " << r.pi << " " << r.acc << " " << r.time_ms << endl;
    }
    fout.close();

    cout << endl << "结果已保存至: " << filename << endl;

    return 0;
}
