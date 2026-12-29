# 01 語法基準與退化偵測

[工作單與進度](../map.md) · [共同驗收](../spec.md)

2026-12-29 依使用者指示直接結案。產品起點為 `8be18c9`，39 份語法、89 條副檔名對應。未改動產品。四個檢查點只比較本機一次量測的結果，不能據此判定統計非劣性。

## 驗收

- [x] 只在 Linux 測試執行檔連結工作量計數器。測試程式、語法目錄、個人設定與系統語法隔離。保留既有比較器及獨立的正式配對工具。
- [x] 單元測試涵蓋指標完整性、門檻、配對次序、退化追蹤、版本與樣本不一致、單輪差值及整份重算。
- [x] 同一個 Release 版本搭配完整語法目錄，在本機執行一輪。工作量識別、實選語法、全部指標及原始單位保存在建置目錄。

## 重現方式

使用專案 Debian 10 工具鏈、GCC 8、wxWidgets 3.4.0 與 CMake Release。在同一台 Linux x86-64 主機使用私有 Xvfb，編輯器視窗 640 × 360，Xvfb 使用 CPU 0、編輯器使用 CPU 2。無法保證核心獨占或清空系統快取。每個檢查點改用對應編號並保留既有快照。

```sh
n=01
cmake --build build/syntax-release --target madedit-performance performance-tests -j2
ctest --test-dir build/syntax-release -R performance --output-on-failure
python3 tests/performance.py --self-test
python3 -B tests/syntax_performance.py snapshot build/syntax-release "build/syntax-local/$n"
taskset -c 0 xvfb-run -a taskset -c 2 python3 -B tests/syntax_milestone.py observe \
  "build/syntax-local/$n" "build/syntax-local/$n.json"
# 四次完成後在 Bash 執行
python3 -B tests/syntax_milestone.py compare build/syntax-local/{01,14,19,25}.json \
  > build/syntax-local/changes.csv
```

各情境使用獨立程序。除首次與再次啟動外，另以新設定量閒置 CPU 及 RSS。輸入、復原各分檔首、中、尾，另測捲動、重繪和前 16 行解析，每項各 100 次。解析採中位數，其他互動採 P95。C++ 配置計數只涵蓋介面執行緒的 new 與 new[]，不含 GTK 內部配置。首屏與峰值記憶體分情境記錄。

## 本機結果

66 個情境，10,496 項讀值，含 624 項主要指標。首次與再次啟動為 138.791、152.397 ms，啟動 RSS 103,616 KiB，讀取 589 次，閒置 CPU 1.759%。16 MiB C++ 到首屏 890.997 ms，純文字捲動 P95 8.822 ms，C++ 核心解析中位數 127.903 µs。互動 P95 最大值為 JSON 分割視圖檔尾復原 69.255 ms。純文字、C++、磁碟支援檔首輸入最多各重算 1 行。

起點的 TS、JSX、TSX 使用 JavaScript，INI 使用 Windows Registry File，其餘新增格式樣本與 02 的別名樣本均使用 Plain Text。初次啟動工具時因單側回傳長度不符而中止，修正後完成一輪。未合併失敗資料。既有比較器自測、三項效能 CTest、私有設定與重啟檢查通過。
