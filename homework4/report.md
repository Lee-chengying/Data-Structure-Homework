# Homework 4

姓名：李承穎  
學號：41443114  
系所：國立虎尾科技大學資訊工程系

## 解題說明

本次作業實作課本第 4 章 Exercise 8，並依照 Exercise 6 指定的介面與輸入輸出格式，以「多表頭正交鏈結串列」（multi-header orthogonal linked list）完成稀疏矩陣的讀寫、深層複製、指派、可用空間回收、加法、減法、乘法與轉置。

### 資料結構設計

如果用一般二維陣列存稀疏矩陣，絕大多數格子都是 0，會浪費大量空間；改用正交鏈結串列後，只為非零元素建立節點，每顆節點同時掛在「列」和「行」兩條環狀串列上：

- **總表頭 `headNode`**：`data` 欄位記錄 `{列數, 行數, 非零項數}`，`headNode->right` 指向第一個表頭 `arr[0]`。
- **共用表頭 `arr[0..p-1]`**：開 `p = max(列數, 行數)` 個表頭節點，第 `i` 個表頭同時管理第 `i` 列的 `right` 環與第 `i` 行的 `down` 環；表頭彼此用 `next` 串成一圈，最後一個 `arr[p-1]->next` 指回 `headNode`。
- **節點共用空間**：表頭節點只會用到 `next`，總表頭與資料節點只會用到 `{row, col, val}`，兩者不會同時用到，因此放進 `union` 共用記憶體。
- **建構輔助陣列 `colTail[]`**：讀檔或運算產生新矩陣時，另外開一個 `colTail[cols]` 陣列記錄每一行目前的最後一顆節點，插完後統一把 `colTail[j]->down` 接回 `arr[j]` 關環，避免在建構過程中借用 `next` 欄位造成閱讀混亂。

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

*(若有補畫課本 Figure 4.25 圖解，可在此插入：`![Figure 4.25](./figs/figure_4_25.png)`)*

### 課本題目勘誤說明

實作前核對題目原文，發現三處前後不一致或排版錯誤，程式內已統一修正：

1. **指標名稱不一**：題文前段寫 `rowLink`、`colLink`，後段與圖示改寫 `right`、`down`，本程式統一採用 `right` 與 `down`。
2. **`operator=` 誤加 `const`**：Exercise 6(d) 寫成 `const Matrix& Matrix::operator=(const Matrix& a) const`，但指派運算子必須修改 `*this`，因此移除尾端 `const`，回傳型別也改成 `Matrix&`。
3. **`Transpose` 多印括號**：Exercise 6(i) 寫成 `Transpose() () const`，修正為 `Transpose() const`。

## 程式實作

程式拆分為三個檔案，方便維護與報告說明：

- `src/SparseMatrix.h`：`Triple`、`MatrixNode` 與 `Matrix` 類別宣告。
- `src/SparseMatrix.cpp`：可用空間串列、建構／解構、深層複製、讀寫與四則／轉置實作。
- `src/main.cpp`：互動式 Demo 選單，支援讀檔與鍵盤表格輸入。

另外 `test/bench.cpp` 用於隨機矩陣對拍、`av` 重用驗證與效能計時。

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

非零元素的值改用 `long long`，避免較大數值相乘或累加時發生 32 位元 `int` 溢位。

### 2. 可用空間串列 `av`（取得與整列回收）

`av` 用 `right` 指標把釋放的節點串成單向鏈結串列。需要新節點時一律呼叫 `getNode()`，先從 `av` 頭部取出重用，空了才向系統呼叫 `new`；同時用 `newCnt` 與 `reuseCnt` 記錄配置與重用次數，方便驗證回收是否真的生效。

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

解構與清空 `clear()` 利用「每一列本身已是環狀串列」的性質：只要把表頭 `x` 當作尾端接到舊的 `av`，再讓 `av` 指向 `x->right`（也就是該列第一個非零節點；若該列為空就是 `x` 自己），就能一次掛回整列，不需要逐顆走訪非零節點：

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

程式結束前（所有 `Matrix` 物件離開區塊解構後），在 `main()` 呼叫 `Matrix::freeAv()` 將 `av` 中剩餘節點全部 `delete`，避免記憶體洩漏。

### 3. 複製建構與 `operator=`（Copy-and-Swap）

`copyFrom()` 會逐列走訪來源矩陣做深層複製；`operator=` 先複製一份到暫存物件 `tmp`，再交換 `headNode` 指標。這麼做有兩個好處：自我指派（`A = A`）不會出錯，且離開 `if` 後舊節點會跟著 `tmp` 的解構子自動回收進 `av`，不需要手動呼叫解構子。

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

- **`operator>>`**：第一行讀取 `rows cols`，之後逐行讀取 `row col val` 到檔尾（略過空白行）。會檢查維度是否 >= 1、行尾有無多餘字元、座標是否越界、是否嚴格依 `(row, col)` 遞增（防止未排序或重複座標），值為 `0` 的項在檢查完順序後略過。整個過程都先建在暫存 `Matrix tmp` 裡面，確定全部通過才用 `swap(m.headNode, tmp.headNode)` 交給目標矩陣，避免讀到一半失敗蓋掉原本資料。
- **`operator<<`**：只輸出 `rows cols` 以及所有非零三元組 `(row, col, val)`，即使面對 10000×10000 的極稀疏矩陣也不會印出滿版 0。
- **`printTable()`**：給互動選單展示小矩陣用；加上 `rows > 20 || cols > 20` 的保護，超過就直接提示略過表格顯示，防止上台讀到大矩陣時把終端機卡住。

### 5. 加減法與轉置

- **加法與減法**：共用 `combine(b, isSub)`，逐列用 `aCur`、`bCur` 雙指標合併，哪一邊先走完就把它的欄號視為 `cols`，讓另一邊自然接上；同座標相加減後若結果為 `0` 就不配置節點。
- **轉置 `Transpose()`**：順著來源矩陣原本的 `down` 指標逐行往下走，遇到的原始 `row` 本來就是遞增順序，剛好直接變成新矩陣該列的 `col` 順序，因此不用額外排序。

### 6. 矩陣乘法（按列累加）

乘法不採用兩層迴圈硬掃每個 `(r, c)` 做內積，而是改成「逐列累加」：

1. 先把右矩陣 `B` 每一列的表頭存進 `bRowPtr[bRows]`，看到 `A` 的元素 `(r, k, aVal)` 時就能 $O(1)$ 跳進 `B` 的第 `k` 列。
2. 略過 `A` 的空列；對有元素的列，走訪 `B` 第 `k` 列所有非零項 `(k, c, bVal)`，累加到 `sum[c]`。
3. 用 `mark[c] != r` 判斷第 `c` 欄在這列是否首次出現，並把出現過的欄號收進 `used[]`。這麼做不用每列都 `memset` 整個 `bCols` 陣列，最後也只需排序 `used[0..usedCnt-1]`，非零結果再依序掛進 `res`。

### 編譯與執行

在 Windows 11 環境使用 Qt 附帶的 MinGW-w64 GCC 13.1（`C:\Qt\Tools\mingw1310_64\bin`），加上 `-fexec-charset=CP950` 配合 PowerShell 預設字碼頁避免中文亂碼，並加 `-static` 靜態連結，減少帶去學校電腦報告時缺少 `.dll` 的風險：

```powershell
chcp 950
g++ -std=c++17 -O2 -Wall -Wextra -Wpedantic -static -fexec-charset=CP950 src\SparseMatrix.cpp src\main.cpp -o matrix.exe
.\matrix.exe
```

## 效能分析

### 符號定義

單一矩陣維度為 $m \times n$、非零項數為 $t$，並令 $p = \max(m, n)$。做乘法 $A_{m \times n} \times B_{n \times k}$ 時，非零項數分別為 $t_a$、$t_b$、$t_c$，$P = \sum_{A[r,k]\ne 0} \text{nnz}(B\text{ row }k)$ 為實際執行的純量乘法次數，$u_i$ 為計算第 $i$ 列時累加過的不同欄號數。

### 各函式複雜度與推導

| 函式 | 時間複雜度 | 空間複雜度 | 說明 |
| --- | --- | --- | --- |
| `getNode` | $O(1)$ | $O(1)$ | 優先從 `av` 頭部取出重用 |
| `initEmpty` | $O(p + n)$ | $O(p + n)$ | 建 `p` 個表頭與暫存 `colTail[n]` |
| `operator>>` | $O(p + t)$ | $O(p + t)$ | 建表頭後逐筆尾插 $t$ 項（不含字串解析字元長度） |
| `operator<<` | $O(m + t)$ | $O(1)$ | 走訪 $m$ 個列表頭，只輸出非零項 |
| `printTable` | $O(m \cdot n)$ | $O(1)$ | 限 20×20 以內展示用 |
| Copy 建構 | $O(p + t)$ | $O(p + t)$ | 深層複製所有表頭與節點 |
| `operator=` | $O(p_{\text{old}} + p_a + t_a)$ | $O(p_a + t_a)$ | 先複製右值再交換，舊節點隨暫存物件回收 |
| `~Matrix` / `clear` | $O(p)$ | $O(1)$ | 每列環狀串列直接掛回 `av` |
| `operator+` / `-` | $O(p + t_a + t_b)$ | $O(p + t_c)$ | 逐列雙指標合併，抵銷成 0 不建節點 |
| `operator*` | $O(m + n + k + t_a + P + \sum u_i \log(u_i + 1))$ | $O(\max(m, k) + n + t_c)$ | 跳過空列，每列只排序有碰到的欄號 |
| `Transpose` | $O(p + t)$ | $O(p + t)$ | 沿 `down` 走訪，列號自然遞增不用排序 |

### 理論估算：多表頭 vs. Ex 6 單一共同表頭 vs. 二維陣列

| 比較項目 | 多表頭正交串列（本次實作 / Q8） | 單一共同表頭＋維度節點（Ex 6） | 一般二維陣列（`long long`） |
| --- | --- | --- | --- |
| 額外標頭節點 | $\max(m, n) + 1$ 個 | 2 個 | 無 |
| 輸出 `operator<<` | $O(m + t)$，需掃空列表頭 | $O(t + 1)$，只走非零項 | $O(m \cdot n)$ |
| 依列 / 依行切入 | 可直接從表頭陣列切入 | 需從頭掃描或另建索引 | $O(1)$ 隨機存取 |
| 回收速度 | $O(p)$ 整列掛回 `av` | 需走訪串列逐顆收回 | 一次釋放整塊陣列 |
| 10000×10000、`nnz = 2` 估算 | 約 `390.7 KiB`（10003 個節點） | 約 `160 bytes`（4 個節點） | 約 `762.9 MiB`（1 億格） |

*(上表節點大小以 64 位元環境 `sizeof(MatrixNode)` 約 40 bytes 估算，未含記憶體配置器本身的管理開銷。可以看到當矩陣極度稀疏且維度很大時，多表頭雖然遠省於二維陣列，但還是會比單一共同表頭多耗掉 $O(p)$ 的表頭空間。)*

### 實測時間（`test/bench.cpp`，密度固定 5%）

環境：Windows 11，Qt MinGW GCC 13.1（`-O2`），使用 `std::chrono::steady_clock`，每種規模暖機 1 輪後取平均耗時（100×100 跑 100 次、200×200 跑 30 次、400×400 跑 10 次）：

| Size ($n \times n$) | 預期非零項 ($t$) | Add (ms) | Sub (ms) | Mul (ms) | Trans (ms) |
| ---: | ---: | ---: | ---: | ---: | ---: |
| 100 | ~500 | 0.0086 | 0.0087 | 0.0604 | 0.0044 |
| 200 | ~2,000 | 0.0519 | 0.0536 | 0.8016 | 0.0252 |
| 400 | ~8,000 | 0.2459 | 0.2760 | 7.4897 | 0.1322 |

邊長放大 2 倍時的實際倍率：

| 運算 | 100 → 200 倍率 | 200 → 400 倍率 | 趨勢說明 |
| --- | ---: | ---: | --- |
| `Add` | 6.03x | 4.74x | 密度固定時 $t \propto n^2$，理論約 4x，多出部分來自指標跳躍快取影響 |
| `Sub` | 6.16x | 5.15x | 與 `Add` 共用 `combine()`，成長趨勢一致 |
| `Trans` | 5.73x | 5.25x | 只掃描單一矩陣，耗時約為 `Add`/`Sub` 的一半 |
| `Mul` | 13.27x | 9.34x | 固定密度時 $P \propto n^3$，理論約 8x，加上每列排序與記憶體跳躍 |

![Benchmark](./figs/benchmark.svg)

## 測試與驗證

### 1. 自動化測試（`test/bench.cpp`）

使用 `g++ -std=c++17 -O2 -Wall -Wextra -Wpedantic -fexec-charset=CP950 src\SparseMatrix.cpp test\bench.cpp -o bench.exe` 編譯，編譯結果為零錯誤、零警告，執行結果如下：

```text
[PASS] 200 random cases + 5 invalid cases
[av Reuse Test] after 1000 loops: [av] new=0, reuse=456000

[Benchmark] density=5% (avg ms/op)
Size    Add(ms)     Sub(ms)     Mul(ms)     Trans(ms)
100     0.0086      0.0087      0.0604      0.0044
200     0.0519      0.0536      0.8016      0.0252
400     0.2459      0.2760      7.4897      0.1322
```

- **隨機對拍**：產生 `200` 組隨機非方陣（1×1～10×10，每 10 組包含一次全零矩陣），與二維陣列標準答案逐格比對 `+`、`-`、`*`、`Transpose`、複製建構與自我指派 `asgn = asgn`，同時檢查 `operator<<` 輸出無 0 值且順序遞增。
- **錯誤恢復**：測試 5 組錯誤輸入（維度為 0、欄索引越界、未排序、重複座標、非法字元），確認全部回傳失敗且不蓋掉原本的矩陣內容。
- **`av` 重用驗證**：10×10、密度 30% 的矩陣先暖機 3 輪，重置計數後再連跑 1,000 輪加減乘與轉置，`new=0` 且 `reuse=456000`，代表穩定後所有暫存與結果節點都是從可用串列重複使用。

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

*(備註：`A * B` 預期非零項為 8 筆：`(0,0,-22) (0,1,2) (0,2,27) (1,1,-25) (1,2,20) (2,0,-70) (2,1,14) (2,2,81)`。)*

## 申論及開發報告

這次實作從最底層的指標結構開始搭，過程中主要有三個地方卡比較久，解決完之後對整個正交鏈結串列的運作清楚很多：

1. **指標關環與暫存防護**：一開始最容易漏掉的是建完列、行後要把 `colTail[j]->down` 接回 `arr[j]`，以及 `clear()` 時若沒先存下 `x->next`，把 `x->right` 改接到 `av` 之後就會遺失下一個表頭。獨立出 `initEmpty()` 和 `colTail[]` 後，建構、複製、加減乘、轉置的收尾邏輯都一致，也比較不容易寫錯。另外 `operator>>` 改成先建在 `tmp` 裡面全部檢查完才 `swap`，這個設計在測試錯誤檔案時很好用，不會發生讀到一半失敗、原本矩陣卻已經毀掉的狀況。
2. **Windows 環境與編碼問題**：這台電腦一開始沒把 `g++` 加進 `PATH`，查了硬碟後才改用 Qt 附的 `C:\Qt\Tools\mingw1310_64\bin`（GCC 13.1）。另外編譯後在 Windows PowerShell 5.1 執行時中文選單變成亂碼甚至只印第一行就停住，後來把輸出重新導向檔案測試才確認程式本身沒錯，問題出在 UTF-8 與主控台預設 CP950 不相容；加上 `-fexec-charset=CP950` 並執行 `chcp 950` 後就正常了。考慮到上台要用學校電腦報告，也多加了 `-static` 避免少 `.dll`，同時補上 `.gitignore`（存成無 BOM 的 ASCII 格式）擋掉 `*.exe`。
3. **效能與空間的取捨**：原本覺得只要用鏈結串列就一定比陣列快，跑完 `bench.cpp` 才知道密度固定在 5% 時，指標跳躍的快取成本其實蠻明顯的，所以 `Add`/`Sub`/`Trans` 在邊長放大 2 倍時會慢到 4.7～6.2 倍（比單純 4 倍高一點）。乘法改用按列累加加上 `mark[]`/`used[]` 後，至少不用掃過空列和沒用到的欄號，數據成長趨勢也跟理論分析吻合。至於缺點也很明確：多表頭版碰到 10000×10000 極稀疏矩陣時還是得先開 10000 個表頭，如果題目情境全是超高維度但只有幾顆非零項，改用 Ex 6 的單一共同表頭表示法在記憶體上會更省。

如果之後還要再優化，可以在 `operator*` 前多判斷兩邊非零密度（太高就轉回簡單陣列乘法避免指標開銷），或是讓互動選單在讀檔時同時支援只印三元組不印表格的選項，操作大型測試檔會更順手。

![Demo 執行結果](./figs/demo_run.png)
![自動化測試結果](./figs/bench_pass.png)