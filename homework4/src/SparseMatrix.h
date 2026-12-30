#ifndef SPARSE_MATRIX_H
#define SPARSE_MATRIX_H

#include <iostream>

struct Triple {
    int row;
    int col;
    long long val; // 乘法容易爆 int
};

class Matrix;

class MatrixNode {
    friend class Matrix;
    friend std::istream& operator>>(std::istream& is, Matrix& m);
    friend std::ostream& operator<<(std::ostream& os, const Matrix& m);

private:
    MatrixNode* down;
    MatrixNode* right;
    bool isHead; // true 是行列的表頭，false 是總表頭或資料節點

    // 表頭只用 next，資料跟總表頭只用 data，省空間
    union {
        MatrixNode* next;
        Triple data;
    };

    MatrixNode(bool h, int r = 0, int c = 0, long long v = 0);
};

class Matrix {
    friend std::istream& operator>>(std::istream& is, Matrix& m);
    friend std::ostream& operator<<(std::ostream& os, const Matrix& m);

private:
    static MatrixNode* av; // 可用空間串列，用 right 串
    static long long newCnt;
    static long long reuseCnt;

    MatrixNode* headNode;

    static MatrixNode* getNode(bool h, int r = 0, int c = 0, long long v = 0);
    void initEmpty(int rows, int cols, MatrixNode**& arr, MatrixNode**& colTail);
    void clear();
    void copyFrom(const Matrix& src);
    Matrix combine(const Matrix& b, bool isSub) const;

public:
    Matrix() : headNode(nullptr) {}
    Matrix(const Matrix& a);
    Matrix& operator=(const Matrix& a); // 題目尾端多印 const，拿掉才能改自己
    ~Matrix();

    Matrix operator+(const Matrix& b) const;
    Matrix operator-(const Matrix& b) const;
    Matrix operator*(const Matrix& b) const;
    Matrix Transpose() const; // 題目多打一對 ()

    bool empty() const { return headNode == nullptr; }
    void printTable(std::ostream& os = std::cout) const;

    static void freeAv();
    static void resetStats();
    static void printStats(std::ostream& os = std::cout);
};

#endif