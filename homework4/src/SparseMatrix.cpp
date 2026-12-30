#include "SparseMatrix.h"

#include <algorithm>
#include <sstream>
#include <stdexcept>
#include <string>
#include <utility>

using namespace std;

MatrixNode* Matrix::av = nullptr;
long long Matrix::newCnt = 0;
long long Matrix::reuseCnt = 0;

MatrixNode::MatrixNode(bool h, int r, int c, long long v)
    : down(nullptr), right(nullptr), isHead(h) {
    if (h) {
        // 表頭先指回自己，空列空行才不會斷
        right = down = next = this;
    } else {
        data = {r, c, v};
    }
}

MatrixNode* Matrix::getNode(bool h, int r, int c, long long v) {
    // av 有節點就重用，沒了才 new
    if (av != nullptr) {
        MatrixNode* node = av;
        av = av->right;
        reuseCnt++;

        node->isHead = h;
        if (h) {
            node->right = node->down = node->next = node;
        } else {
            node->right = node->down = nullptr;
            node->data = {r, c, v};
        }
        return node;
    }

    newCnt++;
    return new MatrixNode(h, r, c, v);
}

// 建表頭環跟 colTail，colTail 記每行目前接到哪
void Matrix::initEmpty(int rows, int cols, MatrixNode**& arr, MatrixNode**& colTail) {
    int p = max(rows, cols);
    headNode = getNode(false, rows, cols, 0);
    arr = new MatrixNode*[p];
    colTail = new MatrixNode*[cols];

    for (int i = 0; i < p; i++) arr[i] = getNode(true);
    for (int j = 0; j < cols; j++) colTail[j] = arr[j];
    for (int i = 0; i < p - 1; i++) arr[i]->next = arr[i + 1];
    arr[p - 1]->next = headNode;
    headNode->right = arr[0];
}

void Matrix::clear() {
    if (!headNode) return;

    // 每列本來就是環狀，整列直接接回 av
    MatrixNode* x = headNode->right;
    headNode->right = av;
    av = headNode;

    while (x != headNode) {
        MatrixNode* y = x->right;
        MatrixNode* nextHead = x->next; // 先存下一個表頭
        x->right = av;
        av = y;
        x = nextHead;
    }

    headNode = nullptr;
}

void Matrix::copyFrom(const Matrix& src) {
    if (!src.headNode) {
        headNode = nullptr;
        return;
    }

    int rows = src.headNode->data.row;
    int cols = src.headNode->data.col;
    MatrixNode** arr = nullptr;
    MatrixNode** colTail = nullptr;
    initEmpty(rows, cols, arr, colTail);

    MatrixNode* srcRow = src.headNode->right;
    for (int r = 0; r < rows; r++) {
        MatrixNode* srcCur = srcRow->right;
        MatrixNode* rowTail = arr[r];
        while (srcCur != srcRow) {
            int c = srcCur->data.col;
            MatrixNode* node = getNode(false, srcCur->data.row, c, srcCur->data.val);
            node->right = arr[r];
            rowTail->right = node;
            rowTail = node;

            colTail[c]->down = node;
            colTail[c] = node;
            srcCur = srcCur->right;
        }
        srcRow = srcRow->next;
    }

    for (int j = 0; j < cols; j++) colTail[j]->down = arr[j];
    headNode->data.val = src.headNode->data.val;

    delete[] arr;
    delete[] colTail;
}

Matrix::Matrix(const Matrix& a) : headNode(nullptr) {
    copyFrom(a);
}

Matrix& Matrix::operator=(const Matrix& a) {
    if (this != &a) {
        // 先複製再交換，離開 if 後舊節點會跟著 tmp 回 av
        Matrix tmp(a);
        swap(headNode, tmp.headNode);
    }
    return *this;
}

Matrix::~Matrix() {
    clear();
}

Matrix Matrix::combine(const Matrix& b, bool isSub) const {
    if (!headNode || !b.headNode) {
        throw invalid_argument("矩陣尚未初始化");
    }
    int rows = headNode->data.row;
    int cols = headNode->data.col;
    if (rows != b.headNode->data.row || cols != b.headNode->data.col) {
        throw invalid_argument("矩陣維度不符，無法加減");
    }

    Matrix res;
    MatrixNode** arr = nullptr;
    MatrixNode** colTail = nullptr;
    res.initEmpty(rows, cols, arr, colTail);

    long long total = 0;
    MatrixNode* aRow = headNode->right;
    MatrixNode* bRow = b.headNode->right;

    for (int r = 0; r < rows; r++) {
        MatrixNode* aCur = aRow->right;
        MatrixNode* bCur = bRow->right;
        MatrixNode* rowTail = arr[r];

        while (aCur != aRow || bCur != bRow) {
            // 哪邊先走完就把行號當 cols，讓另一邊先插
            int aCol = (aCur != aRow) ? aCur->data.col : cols;
            int bCol = (bCur != bRow) ? bCur->data.col : cols;
            int col = 0;
            long long val = 0;

            if (aCol < bCol) {
                col = aCol;
                val = aCur->data.val;
                aCur = aCur->right;
            } else if (aCol > bCol) {
                col = bCol;
                val = isSub ? -bCur->data.val : bCur->data.val;
                bCur = bCur->right;
            } else {
                col = aCol;
                val = isSub ? (aCur->data.val - bCur->data.val)
                            : (aCur->data.val + bCur->data.val);
                aCur = aCur->right;
                bCur = bCur->right;
            }

            if (val != 0) {
                MatrixNode* node = getNode(false, r, col, val);
                node->right = arr[r];
                rowTail->right = node;
                rowTail = node;

                colTail[col]->down = node;
                colTail[col] = node;
                total++;
            }
        }
        aRow = aRow->next;
        bRow = bRow->next;
    }

    for (int j = 0; j < cols; j++) colTail[j]->down = arr[j];
    res.headNode->data.val = total;

    delete[] arr;
    delete[] colTail;
    return res;
}

Matrix Matrix::operator+(const Matrix& b) const {
    return combine(b, false);
}

Matrix Matrix::operator-(const Matrix& b) const {
    return combine(b, true);
}

Matrix Matrix::operator*(const Matrix& b) const {
    if (!headNode || !b.headNode) {
        throw invalid_argument("矩陣尚未初始化");
    }
    int aRows = headNode->data.row;
    int aCols = headNode->data.col;
    int bRows = b.headNode->data.row;
    int bCols = b.headNode->data.col;
    if (aCols != bRows) {
        throw invalid_argument("矩陣維度不符，無法相乘");
    }

    Matrix res;
    MatrixNode** arr = nullptr;
    MatrixNode** colTail = nullptr;
    res.initEmpty(aRows, bCols, arr, colTail);

    if (headNode->data.val == 0 || b.headNode->data.val == 0) {
        delete[] arr;
        delete[] colTail;
        return res;
    }

    // 存 B 每列表頭，後面直接跳第 k 列
    MatrixNode** bRowPtr = new MatrixNode*[bRows];
    MatrixNode* tmpHead = b.headNode->right;
    for (int r = 0; r < bRows; r++) {
        bRowPtr[r] = tmpHead;
        tmpHead = tmpHead->next;
    }

    long long* sum = new long long[bCols]();
    int* mark = new int[bCols]; // 記這欄在第 r 列用過沒
    int* used = new int[bCols]; // 只記有累加到的欄號
    fill_n(mark, bCols, -1);

    long long total = 0;
    MatrixNode* aRow = headNode->right;
    for (int r = 0; r < aRows; r++) {
        MatrixNode* aCur = aRow->right;
        if (aCur == aRow) {
            aRow = aRow->next;
            continue;
        }

        int usedCnt = 0;
        while (aCur != aRow) {
            int k = aCur->data.col;
            long long aVal = aCur->data.val;
            MatrixNode* bHead = bRowPtr[k];
            MatrixNode* bCur = bHead->right;

            while (bCur != bHead) {
                int c = bCur->data.col;
                if (mark[c] != r) {
                    mark[c] = r;
                    used[usedCnt++] = c;
                    sum[c] = 0;
                }
                sum[c] += aVal * bCur->data.val;
                bCur = bCur->right;
            }
            aCur = aCur->right;
        }

        sort(used, used + usedCnt);
        MatrixNode* rowTail = arr[r];
        for (int i = 0; i < usedCnt; i++) {
            int c = used[i];
            if (sum[c] != 0) {
                MatrixNode* node = getNode(false, r, c, sum[c]);
                node->right = arr[r];
                rowTail->right = node;
                rowTail = node;

                colTail[c]->down = node;
                colTail[c] = node;
                total++;
            }
        }
        aRow = aRow->next;
    }

    for (int j = 0; j < bCols; j++) colTail[j]->down = arr[j];
    res.headNode->data.val = total;

    delete[] bRowPtr;
    delete[] sum;
    delete[] mark;
    delete[] used;
    delete[] arr;
    delete[] colTail;
    return res;
}

Matrix Matrix::Transpose() const {
    Matrix res;
    if (!headNode) return res;

    int newRows = headNode->data.col;
    int newCols = headNode->data.row;
    MatrixNode** arr = nullptr;
    MatrixNode** colTail = nullptr;
    res.initEmpty(newRows, newCols, arr, colTail);

    // 沿 down 走，列號本來就遞增不用排
    MatrixNode* srcCol = headNode->right;
    for (int c = 0; c < newRows; c++) {
        MatrixNode* srcCur = srcCol->down;
        MatrixNode* rowTail = arr[c];
        while (srcCur != srcCol) {
            int newC = srcCur->data.row;
            MatrixNode* node = getNode(false, c, newC, srcCur->data.val);
            node->right = arr[c];
            rowTail->right = node;
            rowTail = node;

            colTail[newC]->down = node;
            colTail[newC] = node;
            srcCur = srcCur->down;
        }
        srcCol = srcCol->next;
    }

    for (int j = 0; j < newCols; j++) colTail[j]->down = arr[j];
    res.headNode->data.val = headNode->data.val;

    delete[] arr;
    delete[] colTail;
    return res;
}

void Matrix::printTable(ostream& os) const {
    if (!headNode) {
        os << "(empty)\n";
        return;
    }
    int rows = headNode->data.row;
    int cols = headNode->data.col;
    // 太大就略過，不然讀 huge_sparse 會卡住
    if (rows > 20 || cols > 20) {
        os << "(維度 " << rows << "x" << cols << "，略過表格顯示)\n";
        return;
    }
    MatrixNode* rowHead = headNode->right;
    for (int r = 0; r < rows; r++) {
        MatrixNode* cur = rowHead->right;
        for (int c = 0; c < cols; c++) {
            if (cur != rowHead && cur->data.col == c) {
                os << cur->data.val;
                cur = cur->right;
            } else {
                os << 0;
            }
            os << (c + 1 < cols ? "\t" : "\n");
        }
        rowHead = rowHead->next;
    }
}

void Matrix::freeAv() {
    while (av != nullptr) {
        MatrixNode* tmp = av->right;
        delete av;
        av = tmp;
    }
}

void Matrix::resetStats() {
    newCnt = 0;
    reuseCnt = 0;
}

void Matrix::printStats(ostream& os) {
    os << "[av] new=" << newCnt << ", reuse=" << reuseCnt << "\n";
}

istream& operator>>(istream& is, Matrix& m) {
    string line;
    if (!getline(is >> ws, line)) {
        is.setstate(ios::failbit);
        return is;
    }

    istringstream headSs(line);
    int rows, cols;
    char extra;
    if (!(headSs >> rows >> cols) || (headSs >> extra) || rows < 1 || cols < 1) {
        is.setstate(ios::failbit);
        return is;
    }

    // 先建在 tmp，整份沒錯才換給 m
    Matrix tmp;
    MatrixNode** arr = nullptr;
    MatrixNode** colTail = nullptr;
    tmp.initEmpty(rows, cols, arr, colTail);

    int lastR = -1, lastC = -1, curR = 0;
    long long cnt = 0;
    MatrixNode* rowTail = arr[0];

    while (getline(is, line)) {
        istringstream rowSs(line);
        if ((rowSs >> ws).eof()) continue;

        int r, c;
        long long v;
        if (!(rowSs >> r >> c >> v) || (rowSs >> extra) ||
            r < 0 || r >= rows || c < 0 || c >= cols ||
            r < lastR || (r == lastR && c <= lastC)) {
            delete[] arr;
            delete[] colTail;
            is.setstate(ios::failbit);
            return is;
        }

        lastR = r;
        lastC = c;
        if (v == 0) continue; // 零值檢查完順序就跳過

        if (r > curR) {
            curR = r;
            rowTail = arr[curR];
        }
        MatrixNode* node = Matrix::getNode(false, r, c, v);
        node->right = arr[curR];
        rowTail->right = node;
        rowTail = node;

        colTail[c]->down = node;
        colTail[c] = node;
        cnt++;
    }

    if (is.bad()) {
        delete[] arr;
        delete[] colTail;
        is.setstate(ios::failbit);
        return is;
    }

    for (int j = 0; j < cols; j++) colTail[j]->down = arr[j];
    tmp.headNode->data.val = cnt;
    delete[] arr;
    delete[] colTail;

    swap(m.headNode, tmp.headNode);
    is.clear(ios::eofbit); // 讀到檔尾不算失敗
    return is;
}

ostream& operator<<(ostream& os, const Matrix& m) {
    if (!m.headNode) return os;
    os << m.headNode->data.row << " " << m.headNode->data.col << "\n";
    MatrixNode* rowHead = m.headNode->right;
    for (int r = 0; r < m.headNode->data.row; r++) {
        MatrixNode* cur = rowHead->right;
        while (cur != rowHead) {
            os << cur->data.row << " " << cur->data.col << " " << cur->data.val << "\n";
            cur = cur->right;
        }
        rowHead = rowHead->next;
    }
    return os;
}