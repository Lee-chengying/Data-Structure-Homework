#include "SparseMatrix.h"

#include <fstream>
#include <iostream>
#include <limits> // 清 cin 用
#include <sstream> // 把字串當 cin/cout 用
#include <stdexcept>
#include <string>

using namespace std;

bool loadFromFile(Matrix& m, const string& path) {
    ifstream fin(path);
    if (!fin) {
        cout << "開檔失敗：" << path << "\n";
        return false;
    }
    if (!(fin >> m)) {
        cout << "檔案格式錯誤，保留原本的矩陣\n";
        return false;
    }
    return true;
}

bool inputDense(Matrix& m) {
    int r, c;
    cout << "輸入列數 行數：";
    if (!(cin >> r >> c) || r < 1 || c < 1) {
        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
        cout << "維度輸入錯誤\n";
        return false;
    }

    ostringstream oss;
    oss << r << " " << c << "\n";
    cout << "輸入 " << r << "x" << c << " 矩陣內容：\n";
    for (int i = 0; i < r; i++) {
        for (int j = 0; j < c; j++) {
            long long v;
            if (!(cin >> v)) {
                cin.clear();
                cin.ignore(numeric_limits<streamsize>::max(), '\n');
                cout << "數值輸入錯誤\n";
                return false;
            }
            if (v != 0) oss << i << " " << j << " " << v << "\n";
        }
    }

    // 轉成文字丟給 >> 建表，不用再寫一份
    istringstream iss(oss.str());
    return static_cast<bool>(iss >> m);
}

void showMatrix(const string& name, const Matrix& m) {
    cout << "--- " << name << " ---\n";
    if (m.empty()) {
        cout << "(尚未輸入)\n";
        return;
    }
    cout << "[三元組格式 operator<<]\n" << m;
    cout << "[表格格式 printTable]\n";
    m.printTable();
}

int main() {
    // 多包一層大括號，讓 A、B、C 在 freeAv 前先解構
    {
        Matrix A, B, C;
        int choice;
        string path;

        while (true) {
            cout << "\n1. 讀檔輸入 A  2. 讀檔輸入 B\n"
                 << "3. 鍵盤輸入 A  4. 鍵盤輸入 B\n"
                 << "5. 顯示 A、B   6. A + B   7. A - B\n"
                 << "8. A * B       9. A 轉置  10. 測複製與指派\n"
                 << "11. 查看 av 統計          0. 離開\n"
                 << "選項：";

            if (!(cin >> choice) || choice == 0) break;

            try {
                switch (choice) {
                    case 1:
                        cout << "檔名：";
                        cin >> path;
                        if (loadFromFile(A, path)) showMatrix("A", A);
                        break;
                    case 2:
                        cout << "檔名：";
                        cin >> path;
                        if (loadFromFile(B, path)) showMatrix("B", B);
                        break;
                    case 3:
                        if (inputDense(A)) showMatrix("A", A);
                        break;
                    case 4:
                        if (inputDense(B)) showMatrix("B", B);
                        break;
                    case 5:
                        showMatrix("A", A);
                        showMatrix("B", B);
                        break;
                    case 6:
                        C = A + B;
                        showMatrix("A + B", C);
                        break;
                    case 7:
                        C = A - B;
                        showMatrix("A - B", C);
                        break;
                    case 8:
                        C = A * B;
                        showMatrix("A * B", C);
                        break;
                    case 9:
                        C = A.Transpose();
                        showMatrix("A^T", C);
                        break;
                    case 10: {
                        // 加大括號才能在 switch 裡宣告變數
                        Matrix D(A);
                        Matrix E;
                        E = A;
                        A = A; // 自我指派測試
                        showMatrix("Copy D(A)", D);
                        showMatrix("Assign E=A", E);
                        break;
                    }
                    case 11:
                        Matrix::printStats();
                        break;
                    default:
                        cout << "無效選項\n";
                        break;
                }
            } catch (const exception& e) {
                cout << "錯誤：" << e.what() << "\n";
            }
        }
    } // 節點在這裡全回 av

    Matrix::freeAv();
    return 0;
}