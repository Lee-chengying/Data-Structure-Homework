# 41443114

作業三

> 註：這份報告的排版、文字整理有搭配 AI 製作

## 解題說明

### 問題描述
這次作業要用 C++ 寫一個多項式類別 `Polynomial`，底層規定要用**帶標頭節點的環狀鏈結串列（Circular Linked List with Header Node）**來存每一項的係數（`coef`）跟指數（`exp`），另外還要搭配 **Available-Space List** 來回收跟重複利用節點。

輸入跟輸出的格式固定是 $n, c_1, e_1, c_2, e_2, \dots, c_n, e_n$（$n$ 是項數，指數由大到小排）。程式要實作並測試九個功能：輸入（`>>`）、輸出（`<<`）、複製建構子、指定運算子（`=`）、解構子、加法（`+`）、減法（`-`）、乘法（`*`）還有代入求值（`Evaluate`）。

### 解題策略
基本上照著課本第四章的架構一步一步寫：
1. **`ChainNode<T>` 跟 `Chain<T>`**：先做出節點跟環狀串列。串列除了 `head` 之外多記一個 `last` 指向最後一個節點，這樣從尾端新增節點（`InsertBack`）不用每次都從頭找到尾，直接 $O(1)$ 接上去。
2. **Available Lists（`av`）**：在 `Chain<T>` 裡面放一個靜態指標 `av` 當回收池。要新節點時先看 `av` 裡面有沒有剩下的，有就直接拿來用（`GetNode`），沒有才 `new`；串列解構或清空時也是直接整串接回 `av`，不用一個一個 `delete`。
3. **`ChainIterator`**：寫在 `Chain<T>` 裡面的迭代器，用來從 `head->link` 走到 `head`，讓外面的 `Polynomial` 可以方便跑迴圈。
4. **`Polynomial`**：裡面包一個 `Chain<Term>`，把標頭節點的指數設成 `-1`。做加減法的時候用兩個迭代器同時往下走，只要兩邊都指回 `-1` 就結束；乘法則是拿 `a` 的每一項去乘 `b` 做出暫存多項式 `t`，再一直呼叫寫好的 `operator+` 加起來。

## 程式實作

```cpp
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
```

## 效能分析

假設多項式 $A$ 有 $m$ 項，多項式 $B$ 有 $n$ 項：

### 時間複雜度
* **輸入（`>>`）、輸出（`<<`）、複製建構子、`operator=`**：都要把整個串列跑過一遍，所以時間複雜度是 $O(m)$。
* **解構子跟 `Clear()`**：因為有 `last` 指標加上 `av` 回收池，整條串列直接接過去就好，不用跑迴圈一個個 `delete`，時間複雜度是 $O(1)$。
* **加法（`+`）跟減法（`-`）**：兩邊各從頭走到尾一次，最多比較 $m + n$ 次，時間複雜度是 $O(m + n)$。
* **乘法（`*`）**：外層跑 $m$ 次，內層生出最多 $n$ 項的暫存多項式 `t` 再跟 `ans` 相加。隨著 `ans` 越加越長，最壞情況下的時間複雜度會到 $O(m^2 n)$。
* **求值（`Evaluate`）**：把 $m$ 個節點走過一遍並用 `pow()` 算次方，時間複雜度是 $O(m)$。

### 空間複雜度
* **儲存多項式**：每一項一個節點加上標頭節點，空間複雜度是 $O(m)$。
* **加法跟減法**：結果最多有 $m + n$ 項，空間複雜度是 $O(m + n)$。
* **乘法**：結果最多會有 $m \times n$ 項，空間複雜度是 $O(mn)$。

### 實測執行時間
為了驗證上面算的複雜度，另外用 `<chrono>` 測了兩個連續降冪多項式（項數 $n = 100, 200, 400$）做加法與乘法的耗時（加法太快所以重複跑 1000 次取總時間）：

| 項數 ($n$) | 加法 1000 次耗時 (ms) | 乘法 1 次耗時 (ms) |
| :---: | :---: | :---: |
| 100 | 5.46 | 1.46 |
| 200 | 10.04 | 7.31 |
| 400 | 40.60 | 29.19 |

![效能實測截圖](./benchmark.png)

從數據可以看到，當 $n$ 從 100 變 200 時，加法時間大概成長為 2 倍，符合線性 $O(m+n)$ 的趨勢；而乘法因為這次測資都是連續次方，同類項合併後結果最多只有 $2n-1$ 項，所以 $n$ 從 200 變 400 時耗時成長約 4 倍（接近 $O(n^2)$）。另外因為有加 Available Lists 回收節點，乘法過程雖然一直建構跟銷毀暫存多項式，跑起來還是滿快的。

## 測試與驗證

用 Visual Studio 的編譯器（`cl`）編譯並測試，測資輸入：
* $A(x) = 3x^2 + 2x + 1$（輸入 `3 3 2 2 1 1 0`）
* $B(x) = 2x^2 - 2x + 4$（輸入 `3 2 2 -2 1 4 0`）
* 代入 $x = 2$ 測 `Evaluate`

```shell
$ cl /EHsc /utf-8 homework3\src\main.cpp /Fe:homework3\src\main.exe
$ .\homework3\src\main.exe
Input A: 3 3 2 2 1 1 0
Input B: 3 2 2 -2 1 4 0

A = 3 3 2 2 1 1 0
B = 3 2 2 -2 1 4 0
Copy A = 3 3 2 2 1 1 0
Assign B = 3 2 2 -2 1 4 0
A + B = 2 5 2 5 0
A - B = 3 1 2 4 1 -3 0
A * B = 5 6 4 -2 3 10 2 6 1 4 0

Input x: 2
A(2) = 17
```

**核對結果**：
* $A + B = 5x^2 + 5$，一次項的 $2x$ 跟 $-2x$ 剛好消掉，沒有印出係數 0 的項，輸出 `2 5 2 5 0` 正確。
* $A - B = x^2 + 4x - 3$，輸出 `3 1 2 4 1 -3 0` 正確。
* $A \times B = 6x^4 - 2x^3 + 10x^2 + 6x + 4$，輸出 `5 6 4 -2 3 10 2 6 1 4 0` 正確。
* $A(2) = 3(4) + 2(2) + 1 = 17$，正確。

## 申論及開發報告

### 1. 為什麼要用帶標頭節點的環狀鏈結串列
如果用一般的單向鏈結串列來寫多項式加減法，除了要一直判斷指標是不是 `nullptr` 之外，其中一條先走完後，外面還要再多寫兩個 `while` 迴圈把另一條剩下的項目補接上去，寫起來比較麻煩。

改成「環狀串列 + 標頭節點（`exp = -1`）」之後就順手很多。因為正常多項式的指數都大於等於 0，當其中一邊先走完回到標頭節點時，它的 `exp` 是 `-1`，一定比另一邊還沒走完的項目小，所以原本的 `if / else` 就會自動把剩下的項目接完，直到兩邊都指回 `-1` 才跳出 `while(1)`，程式碼短了不少也比較不容易漏掉邊界條件。

### 2. 加 `last` 指標跟 Available Lists 的好處
這次多實作了課本提到的 Available Lists（`av`），主要是因為多項式運算（特別是乘法）會一直產生跟銷毀暫存的 `Polynomial`。如果每次銷毀都要從頭到尾一個一個 `delete`，花的時間是 $O(n)$，一直跟系統要記憶體又還回去也比較慢。

多維護一個 `last` 指標後，有兩個明顯的好處：
1. `InsertBack` 直接從 `last` 往後接，只要 $O(1)$。
2. 解構子 `~Chain()` 跟 `Clear()` 只要改兩行指標（把 `last->link` 接到 `av`，再把 `av` 指過來），就能在 $O(1)$ 時間把整條串列收進 `av` 裡面，下次要新節點時直接從 `av` 拿來用，省掉很多重複 `new` / `delete` 的時間。

### 3. 跟作業二（動態陣列）的比較與心得
上次作業二是用動態陣列存多項式，優點是寫起來比較直覺、記憶體是連續的，但只要陣列滿了就得重新 `new` 一塊兩倍大的空間再把舊資料全部搬過去；這次作業三改用鏈結串列，完全不用管容量夠不夠的問題，項數再多就是一直往後接節點就好。

不過換成指標之後確實比較容易出錯，像 `operator=` 一定要先判斷 `if(this == &a)`，不然如果不小心寫到 `p1 = p1` 會先 `Clear()` 把自己清空；還有因為上學期標頭檔有限制不能用 `<map>`，乘法原本在想怎麼合併同類項，後來發現 `b` 本身就是降冪排好的，拿 `a` 的一項去乘 `b` 得到的暫存多項式 `t` 也是降冪，直接丟進寫好的 `operator+` 累加起來就好，這樣寫起來簡單很多，也符合標頭檔規定。

![嘻嘻](./meme.jpg)