#include <iostream>
#include <cmath>
using namespace std;

template <class T> 
class Chain;

//節點類別 ChainNode
template <class T>
class ChainNode {
 friend class Chain<T>;
public:
 T data;
 ChainNode<T>* link;

 ChainNode() : link(nullptr) {}
 ChainNode(const T& d, ChainNode<T>* next = nullptr) : data(d), link(next) {}
};

//帶標頭節點的環狀串列 Chain 
template <class T>
class Chain {
private:
 ChainNode<T>* head;      // 標頭節點
 ChainNode<T>* last;       // 指向最後一個節點O(1) 尾端插入與回收
 static ChainNode<T>* av;  // Available-space list

public:
// 節點空了 new
static ChainNode<T>* GetNode(const T& d) {
 ChainNode<T>* node;
    if(av != nullptr) {
        node = av;
        av = av->link;
        node->data = d;
        node->link = nullptr;
    } 
    else {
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

// 建構子
Chain(const T& d = T()) {
 head = GetNode(d);
 head->link = head;
 last = head;
}
// 解構子
 ~Chain() {
  if(head != nullptr) {
        last->link = av;
        av = head;
        head = nullptr;
        last = nullptr;
    }
}

// 清空資料節點保留 head
void Clear() {
    if(head->link != head) {
        last->link = av;
        av = head->link;
        head->link = head;
        last = head;
    }
}

// 尾端插入：O(1)
void InsertBack(const T& d) {
 ChainNode<T>* t = GetNode(d);
 t->link = head;
 last->link = t;
 last = t;
}

bool IsEmpty() const {
    return head->link == head;
}

// ChainIterator
class ChainIterator {
private:
 ChainNode<T>* current;
public:
 ChainIterator(ChainNode<T>* p = nullptr) : current(p) {}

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

 bool operator!=(const ChainIterator& r) const {
    return current != r.current;
    }
 bool operator==(const ChainIterator& r) const {
    return current == r.current;
    }
};

typedef ChainIterator iterator;

ChainIterator Begin() const { return ChainIterator(head->link); }
ChainIterator End() const { return ChainIterator(head); }
};

template <class T>
ChainNode<T>* Chain<T>::av = nullptr;

// 整數係數與指數
struct Term {
 int coef;
 int exp;
 Term(int c = 0, int e = 0) : coef(c), exp(e) {}
};

//多項式類別 Polynomial
class Polynomial {
private:
 Chain<Term> poly; // 標頭節點設為 exp = -1

public:
    // 預設建構子
 Polynomial() : poly(Term(0, -1)) {}

    // 複製建構子
 Polynomial(const Polynomial& a) : poly(Term(0, -1)) {
    for(Chain<Term>::iterator it = a.poly.Begin(); it != a.poly.End(); ++it) {
        poly.InsertBack(*it);
        }
    }

// 指定運算子
const Polynomial& operator=(const Polynomial& a) {
   if(this == &a) return *this;
   poly.Clear();
   for(Chain<Term>::iterator it = a.poly.Begin(); it != a.poly.End(); ++it) {
       poly.InsertBack(*it);
   }
   return *this;
}
// 解構子
~Polynomial() {}

// 輸入運算子
friend istream& operator>>(istream& is, Polynomial& x) {
    x.poly.Clear();
    int n;
    is >> n;
    for(int i=0; i<n; i++) {
        int c, e;
        is >> c >> e;
        if(c != 0) {
            x.poly.InsertBack(Term(c, e));
        }
    }
    return is;
}

// 輸出運算子
friend ostream& operator<<(ostream& os, const Polynomial& x) {
    int n = 0;
    for(Chain<Term>::iterator it = x.poly.Begin(); it != x.poly.End(); ++it) {
        n++;
    }
    os << n;
    for(Chain<Term>::iterator it = x.poly.Begin(); it != x.poly.End(); ++it) {
        os << " " << it->coef << " " << it->exp;
    }
    return os;
}

// 多項式加法
Polynomial operator+(const Polynomial& b) const {
   Polynomial c;
   Chain<Term>::iterator ai = poly.Begin();
   Chain<Term>::iterator bi = b.poly.Begin();

   while(1) {
       if(ai->exp == bi->exp) {
           if(ai->exp == -1) break; // 回到標頭節點結束
           int s = ai->coef + bi->coef;
           if(s != 0) {
               c.poly.InsertBack(Term(s, ai->exp));
           }
           ++ai;
           ++bi;
       }
       else if(ai->exp < bi->exp) {
           c.poly.InsertBack(Term(bi->coef, bi->exp));
           ++bi;
       }
       else {
           c.poly.InsertBack(Term(ai->coef, ai->exp));
           ++ai;
       }
   }
   return c;
}

// 多項式減法
Polynomial operator-(const Polynomial& b) const {
    Polynomial c;
    Chain<Term>::iterator ai = poly.Begin();
    Chain<Term>::iterator bi = b.poly.Begin();

    while(1) {
        if(ai->exp == bi->exp) {
            if(ai->exp == -1) break;
            int s = ai->coef - bi->coef;
            if(s != 0) {
                c.poly.InsertBack(Term(s, ai->exp));
            }
            ++ai;
            ++bi;
        }
        else if(ai->exp < bi->exp) {
            c.poly.InsertBack(Term(-bi->coef, bi->exp));
            ++bi;
        }
        else {
            c.poly.InsertBack(Term(ai->coef, ai->exp));
            ++ai;
        }
    }
    return c;
}

// 多項式乘法
Polynomial operator*(const Polynomial& b) const {
    Polynomial ans;
    for(Chain<Term>::iterator ai = poly.Begin(); ai != poly.End(); ++ai) {
        Polynomial t;
        for(Chain<Term>::iterator bi = b.poly.Begin(); bi != b.poly.End(); ++bi) {
            int c = ai->coef * bi->coef;
            int e = ai->exp + bi->exp;
            if(c != 0) {
                t.poly.InsertBack(Term(c, e));
            }
        }
        ans = ans + t;
    }
    return ans;
}

// 代入求值
float Evaluate(float x) const {
   float sum = 0;
   for(Chain<Term>::iterator it = poly.Begin(); it != poly.End(); ++it) {
       sum += it->coef * pow(x, it->exp);
   }
   return sum;
}
};

int main() {
    Polynomial p1, p2;

    cout << "Input A: ";
    cin >> p1;
    cout << "Input B: ";
    cin >> p2;

    cout << "\nA = " << p1 << endl;
    cout << "B = " << p2 << endl;

    // 測試複製跟指定
    Polynomial p3(p1);
    Polynomial p4;
    p4 = p2;
    cout << "Copy A = " << p3 << endl;
    cout << "Assign B = " << p4 << endl;

    // 測試加減乘
    cout << "A + B = " << p1 + p2 << endl;
    cout << "A - B = " << p1 - p2 << endl;
    cout << "A * B = " << p1 * p2 << endl;

    // 測試求值
    float x;
    cout << "\nInput x: ";
    cin >> x;
    cout << "A(" << x << ") = " << p1.Evaluate(x) << endl;

    return 0;
}