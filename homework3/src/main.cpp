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
    // 從回收桶拿節點，如果空了才 new 一個新的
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

    // 把單一節點歸還給回收桶
    static void RetNode(ChainNode<T>*& node) {
        node->link = av;
        av = node;
        node = nullptr;
    }

    // 建構子：建立標頭節點並讓它指向自己
    Chain(const T& headerData = T()) {
        head = GetNode(headerData);
        head->link = head;
        last = head;
    }

    // 解構子：O(1) 時間把整條環狀串列(含 head)歸還給 av
    ~Chain() {
        if (head != nullptr) {
            last->link = av;
            av = head;
            head = nullptr;
            last = nullptr;
        }
    }

    // 清空資料節點，但保留 head 節點 (給 operator= 和 operator>> 用)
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

// 初始化靜態成員 av
template <class T>
ChainNode<T>* Chain<T>::av = nullptr;

// 階段一測試：確認 Chain、ChainIterator 與 Available Lists 正常運作
int main() {
    Chain<int> list;
    list.InsertBack(10);
    list.InsertBack(20);
    list.InsertBack(30);

    cout << "Chain 內容測試: ";
    for (Chain<int>::iterator it = list.Begin(); it != list.End(); ++it) {
        cout << *it << " ";
    }
    cout << endl;

    return 0;
}