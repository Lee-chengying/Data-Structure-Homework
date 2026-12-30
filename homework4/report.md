# 41443114

姓名：李承穎  
學號：41443114  
系所：國立虎尾科技大學資訊工程系

## 解題說明

本次作業實作課本第 4 章 Exercise 8，並依照 Exercise 6 指定的介面與輸入輸出格式，以「多表頭正交鏈結串列」（multi-header orthogonal linked list）完成稀疏矩陣的讀寫、深層複製、指派、可用空間回收、加法、減法、乘法與轉置。

### 資料結構設計

如果用一般二維陣列存稀疏矩陣，大部分格子都是 0，會浪費很多空間；改用正交鏈結串列後，只為非零元素建節點，每顆節點同時掛在「列」和「行」兩條環狀串列上：

- **總表頭 `headNode`**：`data` 欄位記 `{列數, 行數, 非零項數}`，`headNode->right` 指向第一個表頭 `arr[0]`。
- **共用表頭 `arr[0..p-1]`**：開 `p = max(列數, 行數)` 個表頭節點，第 `i` 個表頭同時管第 `i` 列的 `right` 環與第 `i` 行的 `down` 環；表頭彼此用 `next` 串成一圈，最後一個 `arr[p-1]->next` 指回 `headNode`。
- **節點共用空間**：表頭節點只會用到 `next`，總表頭跟資料節點只會用到 `{row, col, val}`，不會同時用到，所以放進 `union` 共用記憶體。
- **建構輔助陣列 `colTail[]`**：讀檔或運算建新矩陣時，另外開一個 `colTail[cols]` 記每一行目前的最後一顆節點，插完再統一把 `colTail[j]->down` 接回 `arr[j]` 關環，免得建構時還要借用 `next` 欄位，看得比較亂。

以 `test/fixed/A.dat`（3×3，非零項數 5）為例，結構大概長這樣：

```text
Matrix A:
1  0  3
0  5  0
7  0  9

headNode (3, 3, 5)
   │ (right)
   ▼
  [H0] ──right──> (0,0,1) ──right──> (0,2,3) ──(回 H0)
   │ (next)          │ (down)           │ (down)
   ▼                 ▼                  ▼
  [H1] ──right──> (1,1,5) ──(回 H1)     │
   │ (next)          │ (down 回 H1)     │
   ▼                 │                  │
  [H2] ──right──> (2,0,7) ──right──> (2,2,9) ──(回 H2)
   │                 │ (down 回 H0)     │ (down 回 H2)
   └──next──> headNode
```

### 課本題目勘誤說明

寫之前對了一下題目原文，發現三處前後不一致或打錯的地方，程式裡已經統一改掉：

1. **指標名稱不一**：題文前段寫 `rowLink`、`colLink`，後段跟圖示改成 `right`、`down`，本程式統一用 `right` 和 `down`。
2. **`operator=` 誤加 `const`**：Exercise 6(d) 寫成 `const Matrix& Matrix::operator=(const Matrix& a) const`，但指派運算子必須改 `*this`，所以拿掉尾端 `const`，回傳型別也改成 `Matrix&`。
3. **`Transpose` 多印括號**：Exercise 6(i) 寫成 `Transpose() () const`，改成 `Transpose() const`。

## 程式實作

程式拆成三個檔案，比較好維護也方便上台分開講：

- `src/SparseMatrix.h`：`Triple`、`MatrixNode` 與 `Matrix` 類別宣告。
- `src/SparseMatrix.cpp`：可用空間串列、建構／解構、深層複製、讀寫與四則／轉置實作。
- `src/main.cpp`：互動式 Demo 選單，支援讀檔與鍵盤表格輸入。

另外 `test/bench.cpp` 用來做隨機矩陣對拍、`av` 重用驗證與效能計時。

### 1. 節點定義與 `union`

```cpp
struct Triple {
    int row;
    int col;
    long long val; // 乘法容易爆 int，直接用 long long
};

class MatrixNode {
private:
    MatrixNode* down;   // 同一行往下走
    MatrixNode* right;  // 同一列往右走
    bool isHead;        // true 是行列的表頭，false 是總表頭或資料節點

    union {
        MatrixNode* next;
        Triple data;
    };
};
```

非零元素的值改用 `long long`，避免數字大一點相乘或累加時爆掉 32 位元 `int`。

### 2. 可用空間串列 `av`（取得與整列回收）

`av` 用 `right` 指標把釋放的節點串成單向鏈結串列。要新節點時都叫 `getNode()`，先從 `av` 頭部拿出來重用，空了才去呼叫 `new`；同時用 `newCnt` 和 `reuseCnt` 記次數，方便確認回收到底有沒有生效。

```cpp
MatrixNode* Matrix::getNode(bool h, int r, int c, long long v) {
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
```

解構與清空 `clear()` 利用每一列本來就是環狀串列的特性，只要把表頭 `x` 當尾端接到舊的 `av`，再把 `av` 改指 `x->right`（這一列第一個非零節點；空列就是 `x` 自己），就能整列直接掛回去，不用一顆一顆走：

```cpp
void Matrix::clear() {
    if (!headNode) return;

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
```

程式結束前（等所有 `Matrix` 離開大括號解構完），會在 `main()` 呼叫 `Matrix::freeAv()` 把 `av` 裡剩下的節點全部 `delete` 掉。

### 3. 複製建構與 `operator=`（Copy-and-Swap）

`copyFrom()` 會逐列走訪來源矩陣做深層複製；`operator=` 先複製一份到暫存 `tmp`，再交換 `headNode` 指標。這樣自我指派（`A = A`）不會出事，離開 `if` 之後舊節點也會跟著 `tmp` 的解構子自動回到 `av`，不用自己手動呼叫解構子。

```cpp
Matrix& Matrix::operator=(const Matrix& a) {
    if (this != &a) {
        Matrix tmp(a);
        swap(headNode, tmp.headNode);
    }
    return *this;
}
```

### 4. 輸入輸出格式（Ex 6(a) / Ex 6(b)）

- **`operator>>`**：第一行讀 `rows cols`，後面逐行讀 `row col val` 直到檔尾（略過空行）。會檢查維度有沒有 >= 1、行尾有沒有多餘字元、座標有沒有越界、是不是嚴格照 `(row, col)` 遞增（擋掉沒排序或重複座標）；值為 `0` 的項在檢查完順序後跳過。整份資料先建在暫存 `Matrix tmp` 裡，全部通過才用 `swap(m.headNode, tmp.headNode)` 交給目標矩陣，讀到一半壞掉也不會蓋掉原本資料。
- **`operator<<`**：只輸出 `rows cols` 和所有非零三元組 `(row, col, val)`，遇到 10000×10000 這種超稀疏矩陣也不會印爆。
- **`printTable()`**：給選單展示小矩陣用；超過 `20×20` 就直接提示略過表格顯示，免得上台讀大矩陣時把視窗卡住。

### 5. 加減法與轉置

- **加法與減法**：共用 `combine(b, isSub)`，逐列用 `aCur`、`bCur` 雙指標合併，哪邊先走完就把欄號當作 `cols`，讓另一邊先接上；同位置加減完變成 `0` 就不建節點。
- **轉置 `Transpose()`**：沿著原本的 `down` 指標一行一行往下走，遇到的原本 `row` 本來就是遞增順序，直接變成新矩陣那一列的 `col` 順序，不用再額外排序。

### 6. 矩陣乘法（按列累加）

乘法不用兩層迴圈硬掃每個 `(r, c)` 做內積，改成按列累加：

1. 先把右矩陣 `B` 每一列的表頭放進 `bRowPtr[bRows]`，遇到 `A` 的 `(r, k, aVal)` 就能 O(1) 跳進 `B` 的第 `k` 列。
2. 跳過 `A` 的空列；有東西的列就走訪 `B` 第 `k` 列的非零項 `(k, c, bVal)`，累加到 `sum[c]`。
3. 用 `mark[c] != r` 記第 `c` 欄這列有沒有出現過，有碰到的欄號放進 `used[]`。這樣不用每列都把整條 `bCols` 歸零，最後只要排 `used[0..usedCnt-1]`，結果不是 0 再依序接進 `res`。

### 編譯與執行

在 Windows 11 用 Qt 附的 MinGW-w64 GCC 13.1（`C:\Qt\Tools\mingw1310_64\bin`），加 `-fexec-charset=CP950` 配合 PowerShell 預設字碼頁避免中文亂碼，再加 `-static` 靜態連結，減少帶去學校電腦報告時缺 `.dll` 的狀況：

```powershell
chcp 950
g++ -std=c++17 -O2 -Wall -Wextra -Wpedantic -static -fexec-charset=CP950 src\SparseMatrix.cpp src\main.cpp -o matrix.exe
.\matrix.exe
```

## 效能分析

### 符號定義

單一矩陣維度為 m×n、非零項數為 t，令 p = max(m, n)。做乘法 A(m×n) × B(n×k) 時，非零項數分別記為 ta、tb、tc；P 為實際執行的純量乘法次數（也就是 A 每個非零項 A[r, k] 對應到 B 第 k 列非零項數的總和）；ui 為算第 i 列時累加過的不同欄號數。

### 各函式複雜度與推導

| 函式 | 時間複雜度 | 空間複雜度 | 說明 |
| --- | --- | --- | --- |
| `getNode` | O(1) | O(1) | 優先從 `av` 頭部取出重用 |
| `initEmpty` | O(p + n) | O(p + n) | 建 p 個表頭與暫存 `colTail[n]` |
| `operator>>` | O(p + t) | O(p + t) | 建表頭後逐筆尾插 t 項（不含字串解析長度） |
| `operator<<` | O(m + t) | O(1) | 走訪 m 個列表頭，只輸出非零項 |
| `printTable` | O(m × n) | O(1) | 限 20×20 以內展示用 |
| Copy 建構 | O(p + t) | O(p + t) | 深層複製所有表頭與節點 |
| `operator=` | O(p_old + pa + ta) | O(pa + ta) | 先複製右值再交換，舊節點隨暫存物件回收 |
| `~Matrix` / `clear` | O(p) | O(1) | 每列環狀串列直接掛回 `av` |
| `operator+` / `-` | O(p + ta + tb) | O(p + tc) | 逐列雙指標合併，抵銷成 0 不建節點 |
| `operator*` | O(m + n + k + ta + P + Σ ui log(ui + 1)) | O(max(m, k) + n + tc) | 跳過空列，每列只排序有碰到的欄號 |
| `Transpose` | O(p + t) | O(p + t) | 沿 `down` 走訪，列號自然遞增不用排序 |

### 理論估算：多表頭 vs. Ex 6 單一共同表頭 vs. 二維陣列

| 比較項目 | 多表頭正交串列（本次實作 / Q8） | 單一共同表頭＋維度節點（Ex 6） | 一般二維陣列（`long long`） |
| --- | --- | --- | --- |
| 額外標頭節點 | max(m, n) + 1 個 | 2 個 | 無 |
| 輸出 `operator<<` | O(m + t)，需掃空列表頭 | O(t + 1)，只走非零項 | O(m × n) |
| 依列 / 依行切入 | 可直接從表頭陣列切入 | 需從頭掃描或另建索引 | O(1) 隨機存取 |
| 回收速度 | O(p) 整列掛回 `av` | 需走訪串列逐顆收回 | 一次釋放整塊陣列 |
| 10000×10000、`nnz = 2` 估算 | 約 `390.7 KiB`（10003 個節點） | 約 `160 bytes`（4 個節點） | 約 `762.9 MiB`（1 億格） |

### 實測時間（`test/bench.cpp`，密度固定 5%）

環境：Windows 11，Qt MinGW GCC 13.1（`-O2`），使用 `std::chrono::steady_clock`，每種規模暖機 1 輪後取平均耗時（100×100 跑 100 次、200×200 跑 30 次、400×400 跑 10 次）：

| Size (n×n) | 預期非零項 (t) | Add (ms) | Sub (ms) | Mul (ms) | Trans (ms) |
| ---: | ---: | ---: | ---: | ---: | ---: |
| 100 | ~500 | 0.0086 | 0.0087 | 0.0604 | 0.0044 |
| 200 | ~2,000 | 0.0519 | 0.0536 | 0.8016 | 0.0252 |
| 400 | ~8,000 | 0.2459 | 0.2760 | 7.4897 | 0.1322 |

邊長放大 2 倍時的實際倍率：

| 運算 | 100 → 200 倍率 | 200 → 400 倍率 | 趨勢說明 |
| --- | ---: | ---: | --- |
| `Add` | 6.03x | 4.74x | 密度固定時 t 與 n² 成正比，理論約 4x，多出的部分來自指標跳躍的快取影響 |
| `Sub` | 6.16x | 5.15x | 與 `Add` 共用 `combine()`，成長趨勢一致 |
| `Trans` | 5.73x | 5.25x | 只掃描單一矩陣，耗時約為 `Add`/`Sub` 的一半 |
| `Mul` | 13.27x | 9.34x | 密度固定時 P 與 n³ 成正比，理論約 8x，加上每列排序與記憶體跳躍 |

![Benchmark](./figs/benchmark.svg)

## 測試與驗證

### 1. 自動化測試（`test/bench.cpp`）

使用 `g++ -std=c++17 -O2 -Wall -Wextra -Wpedantic -fexec-charset=CP950 src\SparseMatrix.cpp test\bench.cpp -o bench.exe` 編譯，零錯誤、零警告，執行結果如下：

```text
[PASS] 200 random cases + 5 invalid cases
[av Reuse Test] after 1000 loops: [av] new=0, reuse=456000

[Benchmark] density=5% (avg ms/op)
Size    Add(ms)     Sub(ms)     Mul(ms)     Trans(ms)
100     0.0086      0.0087      0.0604      0.0044
200     0.0519      0.0536      0.8016      0.0252
400     0.2459      0.2760      7.4897      0.1322
```

- **隨機對拍**：生出 `200` 組隨機非方陣（1×1～10×10，每 10 組包含一次全零矩陣），跟二維陣列標準答案逐格對 `+`、`-`、`*`、`Transpose`、複製建構跟自我指派 `asgn = asgn`，順便確認 `operator<<` 沒有偷印 0 且順序遞增。
- **錯誤恢復**：測 5 組寫壞的輸入（維度為 0、欄索引越界、未排序、重複座標、非法字元），確定全部有擋下來，而且原本的矩陣內容沒被蓋掉。
- **`av` 重用驗證**：10×10、密度 30% 的矩陣先暖機 3 輪，歸零計數後連跑 1,000 輪加減乘跟轉置，`new=0` 且 `reuse=456000`，暖機後就沒有再跟系統 `new` 過任何節點。

### 2. 固定測資檔清單（`test/`）

| 路徑 | 用途 | 驗證重點 / 預期非零三元組 |
| --- | --- | --- |
| `test/fixed/A.dat` | 3×3 基本矩陣 A | `(0,0,1) (0,2,3) (1,1,5) (2,0,7) (2,2,9)` |
| `test/fixed/B.dat` | 3×3 基本矩陣 B | `A+B` 僅剩 4 項：`(0,1,2) (0,2,3) (1,2,4) (2,2,18)`；`A-B` 剩 6 項 |
| `test/fixed/rect_A.dat` | 2×3 非方陣 | 轉置後變 3×2：`(0,0,2) (1,1,3) (2,0,1)` |
| `test/fixed/rect_B.dat` | 3×2 非方陣 | `rect_A * rect_B` 為 2×2：`(0,0,16) (1,1,15)` |
| `test/invalid/bad_order.dat` | 座標未排序 | 回傳格式錯誤，保留原本矩陣 |
| `test/invalid/out_of_range.dat` | 欄索引越界 | 回傳格式錯誤，保留原本矩陣 |
| `test/boundary/zero_3x3.dat` | 3×3 全零矩陣 | 可正常讀寫與運算，不配置資料節點 |
| `test/boundary/huge_sparse.dat` | 10000×10000（2 項） | `operator<<` 只印 3 行，`printTable()` 觸發保護略過顯示 |

另外 `A * B` 算出來有 8 筆非零項：`(0,0,-22) (0,1,2) (0,2,27) (1,1,-25) (1,2,20) (2,0,-70) (2,1,14) (2,2,81)`。

## 申論及開發報告

這次從頭把正交鏈結串列寫起來，最常卡住的地方還是在關環。建完列跟行之後只要漏掉一處 `colTail[j]->down` 接回 `arr[j]`，或是 `clear()` 在改 `x->right` 之前沒先把 `x->next` 記下來，跑起來不是卡死在迴圈裡就是找不到下一列。後來乾脆把建立空表頭環跟 `colTail[]` 拉出來寫成 `initEmpty()`，每個需要建新矩陣的函式都共用這一段，收尾統一關環，除錯就快不少。讀檔的 `operator>>` 也照著一樣的想法，先建在暫存 `tmp` 裡，等維度、越界、順序跟重複座標都確定沒問題才用 `swap` 換給原本的矩陣，不然測試 `bad_order.dat` 那種爛檔案時，原本好好的 `A` 會直接被弄壞。

環境設定也花了一點時間。這台電腦原本沒把 `g++` 加進 `PATH`，查了一下才改用 Qt 附的 `C:\Qt\Tools\mingw1310_64\bin`（GCC 13.1）來編。結果剛編完在 PowerShell 5.1 跑的時候，中文選單跳亂碼還停在第一行，本來以為程式寫炸了，把輸出導去檔案看才確定程式沒問題，純粹是 UTF-8 跟 PowerShell 預設的 CP950 不合，後來編譯加上 `-fexec-charset=CP950` 再配 `chcp 950` 才正常。怕帶去學校電腦報告少 `.dll`，也順手加了 `-static`，並補了一個 `.gitignore`（存成無 BOM 的 ASCII 格式）擋掉 `*.exe`，免得把執行檔一起推上 GitHub。

實際跑完 `bench.cpp` 之後，才發現有些地方跟動手前想的不太一樣。拿 `huge_sparse.dat`（10000×10000、只有 2 筆非零項）來估，二維陣列存 `long long` 大概要 762.9 MiB，多表頭正交串列以 64 位元環境每顆節點約 40 bytes 粗算（未含配置器本身的管理開銷）只要約 390.7 KiB，空間省超多；但攤開來看，裡面一萬顆表頭幾乎都是空的，真正裝資料的節點只有兩顆。遇到這種幾乎全空的超大型矩陣，用 Exercise 6 那種只有兩個表頭的版本（約 160 bytes）會更省；多表頭比較划算的時候反而是非零項多一點，或是常需要直接抓整列整行（像轉置直接沿著 `down` 走，不用另外排序）。速度上也不會因為用串列就自動變快，密度固定 5% 的時候，指標跳來跳去很吃快取，邊長變 2 倍，`Add`、`Sub`、`Trans` 慢了 4.7 到 6.2 倍，比單純照非零項數估的 4 倍還高；乘法差更多，100 到 200 倍率拉到 13.27 倍，200 到 400 也有 9.34 倍，所以實作時寧願多開 `bRowPtr`、`sum`、`mark`、`used` 這四條暫存陣列去按列累加，用空間換掉每列重新歸零跟掃空列的時間。`av` 回收串列也是同一種取捨，程式執行期間先把退回來的節點留著佔記憶體，換取後面運算不用一直 `new`／`delete`（暖機後連跑 1000 輪確實做到 `new=0`、`reuse=456000`），等全部物件離開大括號解構後再呼叫 `freeAv()` 一次放掉。

如果之後還有時間改，我會想在乘法前面先看非零密度，太滿就直接改用二維陣列算，省掉指標跳躍的開銷；選單也可以多加一個「只印三元組、不印表格」的選項，操作大型測試檔會更順手。

![Demo 執行結果](./figs/demo_run.png)
![自動化測試結果](./figs/bench_pass.png)