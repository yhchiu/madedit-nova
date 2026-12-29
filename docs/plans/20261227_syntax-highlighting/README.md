# MadEdit Nova 現代語法上色擴充計畫

[工作單與進度](map.md) · [效能限制、停止條件與共同驗收](spec.md)

2026-12-27 規劃，盤點版本 `0d60869`。實作與獨立審查從 `8be18c9` 開始，最新狀態見[工作單與進度](map.md)。

> **本輪依 2026-12-29 指示在 01、14、19、25 各做一次本機量測，最後比較差異。** 01 直接結案。逐單檢查功能及固定成本，若出現實際退化，依[共同驗收](spec.md)調查與追蹤。單輪無法證明統計非劣性。

25 張工作單已完成，交付版有 70 份語法與 147 個副檔名對應。參閱[四輪效能比較](performance.md)及[驗證與未測範圍](issues/25-release.md#最終驗證)。

## 起始盤點與順序

[內建語法](../../../syntax/)共 39 份，含純文字。[副檔名表](../../../syntax/extension.list)有 89 條有效對應。一般文字檔依副檔名、第一個非空行和不含副檔名的檔名依序辨識，未命中時使用純文字。詳見 [MadLines.cpp](../../../src/MadEdit/MadLines.cpp) 和 [MadSyntax.cpp](../../../src/MadEdit/MadSyntax.cpp)。

- `.ts`、`.tsx`、`.jsx` 目前共用 JavaScript。符號導覽能辨識部分 TypeScript，配色仍缺少專用規則。
- `.ini` 沿用登錄檔規則，`.cfg`、Makefile、CMakeLists.txt 沿用 UNIX Configuration。新增專用語法時須保留個人對應與手動切換。
- Markdown 已處理標題和程式碼圍欄。JSON、YAML 已有基本規則。Compose、Kubernetes 和 GitHub Actions 的 YAML 檔繼續共用 YAML。

| 階段 | 工作單 | 交付重點 |
| --- | --- | --- |
| 一　辨識與既有規則 | 01–06 | 先建立可比較的基準。補副檔名與首行辨識，更新網頁、腳本、C/C++、Java、C# 的常用語法。 |
| 二　優先補齊 | 07–14 | 加入 TypeScript、PowerShell、Rust、Go、Kotlin，以及 TOML、INI、JSONC、Dockerfile、Dotenv、Git Ignore、CMake、Makefile。 |
| 三　其他常用格式 | 15–19 | 補行動開發、資料分析、網頁樣式、基礎設施、硬體描述、日誌及分隔資料。 |
| 四　混合語言 | 20–25 | 先驗證跨行和內嵌語言的成本，再接 JSX、TSX、Vue、Svelte、Markdown 程式碼區塊，最後做完整驗收。 |

優先完成第一、二階段，分階段交付。使用者應能先取得已驗收的獨立規則。後續混合語言若受阻，保留已通過驗收的版本，依[停止流程](spec.md#停止與通知)處理。

## 實作邊界

1. 優先使用現有 `.syn`、[檔名表](../../../syntax/filename.list)及[首行表](../../../syntax/firstline.list)。能共用規則的別名不重複增加選單項目。
2. 每單核對實際分色、辨識與固定成本。建立選單時會讀取定義標題，階段量測要包含完整安裝資源。
3. 語法上色涵蓋詞彙、字串、註解與區段。新增語言不代表新增語法驗證、編譯器、語言伺服器或符號索引。既有功能須維持相容。
4. 每張工作單列出可獨立驗收的變更與測試。依直接前置執行，通過後更新狀態與證據，審查暫存差異及提交訊息，逐單提交後再進下一單。

## 後續候選

下列項目保留需求，未列入本輪交付。依使用情境追加獨立工作單，適用同一套效能限制。

- 語言與平台包含 Nix、GDScript、Groovy、Elixir、Objective-C、Scala、Julia、MATLAB、Haskell、F#、Clojure、Erlang、OCaml、Solidity。
- 網頁與文件包含 Astro、MDX、Jinja2、Handlebars、reStructuredText、AsciiDoc、Mermaid、PlantUML。
- 設定與工具包含 JSON5、EditorConfig、Properties、SSH、Nginx、Apache、systemd、Git Config、HTTP Request。
- 系統開發包含 ARM 組合語言、GLSL、HLSL、CUDA、WebAssembly Text。先處理 `.m`、`.s` 等多語言共用副檔名及大小寫歧義。
