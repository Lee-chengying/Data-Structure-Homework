#include "../src/SparseMatrix.h"

#include <chrono>
#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <random>
#include <sstream>
#include <string>
#include <vector>

using namespace std;

using Grid = vector<vector<long long>>;

Matrix gridToMatrix(const Grid& g) {
    int rows = static_cast<int>(g.size());
    int cols = static_cast<int>(g[0].size());
    ostringstream oss;
    oss << rows << " " << cols << "\n";
    for (int r = 0; r < rows; r++) {
        for (int c = 0; c < cols; c++) {
            if (g[r][c] != 0) {
                oss << r << " " << c << " " << g[r][c] << "\n";
            }
        }
    }
    istringstream iss(oss.str());
    Matrix m;
    if (!(iss >> m)) {
        cerr << "gridToMatrix failed\n";
        exit(1);
    }
    return m;
}

// 轉回二維順便檢查沒偷印 0 跟順序對不對
Grid matrixToGrid(const Matrix& m, int expectRows, int expectCols, bool& ok) {
    ok = false;
    ostringstream oss;
    oss << m;
    istringstream iss(oss.str());

    int rows, cols;
    if (!(iss >> rows >> cols) || rows != expectRows || cols != expectCols) {
        return {};
    }

    Grid g(rows, vector<long long>(cols, 0));
    int r, c;
    long long v;
    int lastR = -1, lastC = -1;
    while (iss >> r >> c >> v) {
        if (v == 0 || r < 0 || r >= rows || c < 0 || c >= cols) return {};
        if (r < lastR || (r == lastR && c <= lastC)) return {};
        g[r][c] = v;
        lastR = r;
        lastC = c;
    }
    if (!iss.eof()) return {};
    ok = true;
    return g;
}

Grid randomGrid(int rows, int cols, double density, mt19937& rng) {
    uniform_real_distribution<double> prob(0.0, 1.0);
    uniform_int_distribution<int> valDist(-5, 5);
    Grid g(rows, vector<long long>(cols, 0));
    for (int r = 0; r < rows; r++) {
        for (int c = 0; c < cols; c++) {
            if (prob(rng) < density) {
                int v = valDist(rng);
                if (v == 0) v = 1; // 抽到 0 改 1，不然密度會不準
                g[r][c] = v;
            }
        }
    }
    return g;
}

void runCorrectnessTest() {
    mt19937 rng(20261229); // 固定種子，重跑題目都一樣
    uniform_int_distribution<int> dimDist(1, 10);
    uniform_real_distribution<double> densDist(0.0, 0.5);

    const int cases = 200;
    for (int t = 0; t < cases; t++) {
        int m = dimDist(rng);
        int n = dimDist(rng);
        int k = dimDist(rng);
        double d = (t % 10 == 0) ? 0.0 : densDist(rng); // 每 10 組測全零

        Grid gA = randomGrid(m, n, d, rng);
        Grid gB = randomGrid(m, n, d, rng);
        Grid gD = randomGrid(n, k, d, rng);

        Matrix A = gridToMatrix(gA);
        Matrix B = gridToMatrix(gB);
        Matrix D = gridToMatrix(gD);

        Grid expAdd(m, vector<long long>(n, 0));
        Grid expSub(m, vector<long long>(n, 0));
        Grid expTrans(n, vector<long long>(m, 0));
        Grid expMul(m, vector<long long>(k, 0));

        for (int r = 0; r < m; r++) {
            for (int c = 0; c < n; c++) {
                expAdd[r][c] = gA[r][c] + gB[r][c];
                expSub[r][c] = gA[r][c] - gB[r][c];
                expTrans[c][r] = gA[r][c];
            }
        }
        for (int r = 0; r < m; r++) {
            for (int mid = 0; mid < n; mid++) {
                if (gA[r][mid] == 0) continue;
                for (int c = 0; c < k; c++) {
                    expMul[r][c] += gA[r][mid] * gD[mid][c];
                }
            }
        }

        bool ok = false;
        Matrix resAdd = A + B;
        if (matrixToGrid(resAdd, m, n, ok) != expAdd || !ok) {
            cout << "[FAIL] add at case " << t << "\n";
            return;
        }
        Matrix resSub = A - B;
        if (matrixToGrid(resSub, m, n, ok) != expSub || !ok) {
            cout << "[FAIL] sub at case " << t << "\n";
            return;
        }
        Matrix resTrans = A.Transpose();
        if (matrixToGrid(resTrans, n, m, ok) != expTrans || !ok) {
            cout << "[FAIL] transpose at case " << t << "\n";
            return;
        }
        Matrix resMul = A * D;
        if (matrixToGrid(resMul, m, k, ok) != expMul || !ok) {
            cout << "[FAIL] mul at case " << t << "\n";
            return;
        }

        Matrix cp(A);
        Matrix asgn;
        asgn = A;
        asgn = asgn; // 自我指派
        if (matrixToGrid(cp, m, n, ok) != gA || !ok ||
            matrixToGrid(asgn, m, n, ok) != gA || !ok) {
            cout << "[FAIL] copy/assign at case " << t << "\n";
            return;
        }
    }

    // 確認讀錯不會蓋掉原本的矩陣
    Grid orig = {{1, 0}, {0, 7}};
    Matrix M = gridToMatrix(orig);
    vector<string> badInputs = {
        "0 2\n",
        "2 2\n0 2 5\n", // 越界
        "2 2\n1 0 3\n0 1 4\n", // 順序錯
        "2 2\n0 0 3\n0 0 4\n", // 重複
        "2 2\n0 0 abc\n" // 非數字
    };
    for (size_t i = 0; i < badInputs.size(); i++) {
        istringstream bad(badInputs[i]);
        bool ok = false;
        if ((bad >> M) || matrixToGrid(M, 2, 2, ok) != orig || !ok) {
            cout << "[FAIL] invalid input recovery at " << i << "\n";
            return;
        }
    }

    cout << "[PASS] " << cases << " random cases + " << badInputs.size() << " invalid cases\n";
}

void runAvReuseTest() {
    mt19937 rng(42);
    Matrix A = gridToMatrix(randomGrid(10, 10, 0.3, rng));
    Matrix B = gridToMatrix(randomGrid(10, 10, 0.3, rng));
    Matrix C;

    // 先暖機讓 av 有舊節點
    for (int i = 0; i < 3; i++) {
        C = A + B;
        C = A - B;
        C = A * B;
        C = A.Transpose();
    }

    Matrix::resetStats();
    const int loops = 1000;
    for (int i = 0; i < loops; i++) {
        C = A + B;
        C = A - B;
        C = A * B;
        C = A.Transpose();
    }
    cout << "[av Reuse Test] after " << loops << " loops: ";
    Matrix::printStats();
}

template <typename Fn>
double measureMs(Fn fn, int repeats, volatile int& sink) {
    auto start = chrono::steady_clock::now();
    for (int i = 0; i < repeats; i++) {
        Matrix r = fn();
        sink += r.empty() ? 0 : 1; // 防編譯器以為沒用到直接跳過
    }
    auto end = chrono::steady_clock::now();
    chrono::duration<double, milli> diff = end - start;
    return diff.count() / repeats;
}

void runBenchmark() {
    mt19937 rng(2026);
    int sizes[] = {100, 200, 400};
    int reps[] = {100, 30, 10};
    double density = 0.05;
    volatile int sink = 0;

    cout << "\n[Benchmark] density=" << density * 100 << "% (avg ms/op)\n";
    cout << left << setw(8) << "Size"
         << setw(12) << "Add(ms)"
         << setw(12) << "Sub(ms)"
         << setw(12) << "Mul(ms)"
         << setw(12) << "Trans(ms)" << "\n";

    cout << fixed << setprecision(4);
    for (int idx = 0; idx < 3; idx++) {
        int n = sizes[idx];
        int rep = reps[idx];
        Matrix A = gridToMatrix(randomGrid(n, n, density, rng));
        Matrix B = gridToMatrix(randomGrid(n, n, density, rng));
        Matrix C;

        // 先跑一輪避開冷啟動
        C = A + B;
        C = A - B;
        C = A * B;
        C = A.Transpose();

        double tAdd = measureMs([&]() { return A + B; }, rep, sink);
        double tSub = measureMs([&]() { return A - B; }, rep, sink);
        double tMul = measureMs([&]() { return A * B; }, rep, sink);
        double tTr  = measureMs([&]() { return A.Transpose(); }, rep, sink);

        cout << left << setw(8) << n
             << setw(12) << tAdd
             << setw(12) << tSub
             << setw(12) << tMul
             << setw(12) << tTr << "\n";
    }
    (void)sink; // 消掉 unused 警告
}

int main() {
    {
        runCorrectnessTest();
        runAvReuseTest();
        runBenchmark();
    }
    Matrix::freeAv();
    return 0;
}