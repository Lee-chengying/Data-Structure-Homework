#include <iostream>
#include <cmath>

using namespace std;

template <class T> class Chain;

// 1. 節點類別 ChainNode
template <class T>
class ChainNode {
    friend class Chain<T>;
public:
    T data;
    ChainNode<T>* link;

    ChainNode() : link(nullptr) {}
    ChainNode(const T& d, ChainNode<T>* next = nullptr) : data(d), link(next) {}
};

// 2. 帶標頭節點的環狀串列 Chain (含 Available Lists)
template <class T>
class Chain {
private:
    ChainNode<T>* head;          // 標頭節點
    ChainNode<T>* last;          // 指向最後一個節點，方便 O(1) 尾端插入與回收
    static ChainNode<T>* av;     // Available-space list (節點回收桶)

public:
    // 從回收桶拿節點，空了才 new
    static ChainNode<T>* GetNode(const T& d) {
        ChainNode<T>* node;
        if (av != nullptr) {
            node = av;
            av = av->link;
            node->data = d;
            node->link = nullptr;
        } else {
            node = new ChainNode<T>(d);
        }
        return node;
    }

    // 歸還單一節點
    static void RetNode(ChainNode<T>*& node) {
        node->link = av;
        av = node;
        node = nullptr;
    }

    // 建構子：建立標頭節點並指向自己
    Chain(const T& headerData = T()) {
        head = GetNode(headerData);
        head->link = head;
        last = head;
    }

    // 解構子：O(1) 歸還整條環狀串列給 av
    ~Chain() {
        if (head != nullptr) {
            last->link = av;
            av = head;
            head = nullptr;
            last = nullptr;
        }
    }

    // 清空資料節點但保留 head
    void Clear() {
        if (head->link != head) {
            last->link = av;
            av = head->link;
            head->link = head;
            last = head;
        }
    }

    // 尾端插入：O(1)
    void InsertBack(const T& d) {
        ChainNode<T>* newNode = GetNode(d);
        newNode->link = head;
        last->link = newNode;
        last = newNode;
    }

    bool IsEmpty() const {
        return head->link == head;
    }

    // 3. 內部迭代器 ChainIterator
    class ChainIterator {
    private:
        ChainNode<T>* current;
    public:
        ChainIterator(ChainNode<T>* startNode = nullptr) : current(startNode) {}

        T& operator*() const { return current->data; }
        T* operator->() const { return &current->data; }

        ChainIterator& operator++() {
            current = current->link;
            return *this;
        }
        ChainIterator operator++(int) {
            ChainIterator old = *this;
            current = current->link;
            return old;
        }

        bool operator!=(const ChainIterator& right) const {
            return current != right.current;
        }
        bool operator==(const ChainIterator& right) const {
            return current == right.current;
        }
    };

    typedef ChainIterator iterator;

    ChainIterator Begin() const { return ChainIterator(head->link); }
    ChainIterator End() const { return ChainIterator(head); }
};

template <class T>
ChainNode<T>* Chain<T>::av = nullptr;

// 多項式的每一項 (整數係數與指數)
struct Term {
    int coef;
    int exp;
    Term(int c = 0, int e = 0) : coef(c), exp(e) {}
};

// 4. 多項式類別 Polynomial
class Polynomial {
private:
    Chain<Term> poly; // 標頭節點設為 exp = -1

public:
    // 預設建構子
    Polynomial() : poly(Term(0, -1)) {}

    // (c) 複製建構子
    Polynomial(const Polynomial& a) : poly(Term(0, -1)) {
        for (Chain<Term>::iterator it = a.poly.Begin(); it != a.poly.End(); ++it) {
            poly.InsertBack(*it);
        }
    }

    // (d) 指定運算子
    const Polynomial& operator=(const Polynomial& a) {
        if (this == &a) return *this; // 避免自我指定
        poly.Clear();
        for (Chain<Term>::iterator it = a.poly.Begin(); it != a.poly.End(); ++it) {
            poly.InsertBack(*it);
        }
        return *this;
    }

    // (e) 解構子：成員 poly 的 ~Chain() 會自動把所有節點歸還給 av
    ~Polynomial() {}

    // (a) 輸入運算子：格式 n c1 e1 c2 e2 ... cn en
    friend istream& operator>>(istream& is, Polynomial& x) {
        x.poly.Clear();
        int n;
        if (!(is >> n)) return is;
        for (int i = 0; i < n; i++) {
            int c, e;
            is >> c >> e;
            if (c != 0) {
                x.poly.InsertBack(Term(c, e));
            }
        }
        return is;
    }

    // (b) 輸出運算子：轉回外部表示法 n c1 e1 c2 e2 ... cn en
    friend ostream& operator<<(ostream& os, const Polynomial& x) {
        int count = 0;
        for (Chain<Term>::iterator it = x.poly.Begin(); it != x.poly.End(); ++it) {
            count++;
        }
        os << count;
        for (Chain<Term>::iterator it = x.poly.Begin(); it != x.poly.End(); ++it) {
            os << " " << it->coef << " " << it->exp;
        }
        return os;
    }

    // (f) 多項式加法
    Polynomial operator+(const Polynomial& b) const {
        Polynomial c;
        Chain<Term>::iterator ai = poly.Begin();
        Chain<Term>::iterator bi = b.poly.Begin();

        while (true) {
            if (ai->exp == bi->exp) {
                if (ai->exp == -1) break; // 兩邊都回到標頭節點，結束
                int sum = ai->coef + bi->coef;
                if (sum != 0) {
                    c.poly.InsertBack(Term(sum, ai->exp));
                }
                ++ai;
                ++bi;
            } else if (ai->exp < bi->exp) {
                c.poly.InsertBack(Term(bi->coef, bi->exp));
                ++bi;
            } else {
                c.poly.InsertBack(Term(ai->coef, ai->exp));
                ++ai;
            }
        }
        return c;
    }

    // (g) 多項式減法
    Polynomial operator-(const Polynomial& b) const {
        Polynomial c;
        Chain<Term>::iterator ai = poly.Begin();
        Chain<Term>::iterator bi = b.poly.Begin();

        while (true) {
            if (ai->exp == bi->exp) {
                if (ai->exp == -1) break;
                int diff = ai->coef - bi->coef;
                if (diff != 0) {
                    c.poly.InsertBack(Term(diff, ai->exp));
                }
                ++ai;
                ++bi;
            } else if (ai->exp < bi->exp) {
                c.poly.InsertBack(Term(-bi->coef, bi->exp));
                ++bi;
            } else {
                c.poly.InsertBack(Term(ai->coef, ai->exp));
                ++ai;
            }
        }
        return c;
    }

    // (h) 多項式乘法
    Polynomial operator*(const Polynomial& b) const {
        Polynomial result;
        for (Chain<Term>::iterator ai = poly.Begin(); ai != poly.End(); ++ai) {
            Polynomial temp;
            for (Chain<Term>::iterator bi = b.poly.Begin(); bi != b.poly.End(); ++bi) {
                int newCoef = ai->coef * bi->coef;
                int newExp = ai->exp + bi->exp;
                if (newCoef != 0) {
                    temp.poly.InsertBack(Term(newCoef, newExp));
                }
            }
            result = result + temp;
        }
        return result;
    }

    // (i) 多項式代入求值
    float Evaluate(float x) const {
        float sum = 0.0f;
        for (Chain<Term>::iterator it = poly.Begin(); it != poly.End(); ++it) {
            sum += it->coef * pow(x, it->exp);
        }
        return sum;
    }
};

int main() {
    Polynomial p1, p2;

    cout << "Enter Polynomial A (format: n c1 e1 c2 e2 ...): ";
    cin >> p1;
    cout << "Enter Polynomial B (format: n c1 e1 c2 e2 ...): ";
    cin >> p2;

    cout << "\nA = " << p1 << endl;
    cout << "B = " << p2 << endl;

    // 測試複製建構子與指定運算子
    Polynomial pCopy(p1);
    Polynomial pAssign;
    pAssign = p2;
    cout << "Copy of A = " << pCopy << endl;
    cout << "Assigned B = " << pAssign << endl;

    // 測試加、減、乘
    Polynomial pAdd = p1 + p2;
    Polynomial pSub = p1 - p2;
    Polynomial pMul = p1 * p2;

    cout << "A + B = " << pAdd << endl;
    cout << "A - B = " << pSub << endl;
    cout << "A * B = " << pMul << endl;

    // 測試求值
    float x;
    cout << "\nEnter x to evaluate A(x): ";
    cin >> x;
    cout << "A(" << x << ") = " << p1.Evaluate(x) << endl;

    return 0;
}