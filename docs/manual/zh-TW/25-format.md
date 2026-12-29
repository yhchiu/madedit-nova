# 編碼、換行與語法配色

## 讀對原文再轉碼

先用 View → Encoding → All Encodings 指定原始編碼，也可從最近清單選擇。這會重新解讀位元組。若舊檔顯示亂碼，先確認原文可讀，再從 Tools → Convert File Encoding... 選目的編碼，額外文字轉換不需要時選 None。另存並重開核對標點、罕用字和檔頭。舊編碼可能無法表示所有字元。General 的預設編碼用於新檔及偵測不出編碼時。

Tools → Has Unicode BOM (Byte-Order Mark) → Add/Remove BOM 可切換適用 Unicode 檔的位元組順序記號。用 Hex 檢查 UTF-8 開頭是否有 EF BB BF。依接收程式要求保留或移除。

Tools → Convert Chinese Char 可對檔案或剪貼簿分別做簡轉繁、繁轉簡、日文漢字轉繁或簡、中文轉日文漢字。先用剪貼簿測試少量文字。字形對應可能多對一，請人工核對名稱和語意。

## 折行與換行

「檢視 → 自動折行」提供不使用折行（Ctrl+Q）、依視窗寬度折行（Ctrl+W）和依最大長度折行（Ctrl+E）。固定欄數由 Options → Edit 決定。「檢視 → 行號與標記 → 顯示每行結尾符號」可顯示真正的換行。

- 要改現有檔案，從 Tools → NewLine Char (File Format) 選 CRLF（DOS，0D0A）、LF（UNIX，0A）或 CR（MAC，0D）。
- 要控制下一次按 Enter 插入什麼，改 Tools → Press Enter to Insert NewLine Char。
- 要把版面上的折行寫進文字，先調好視窗寬度或欄數，再選 Edit → Advanced → WordWraps To NewLine Chars。可先選部分，未選時作用於全檔。反向的 NewLine Chars To WordWraps 需選取，會移除相鄰非空行之間的換行，注意字詞是否連在一起。

## 語法與色彩

用 View → Syntax Type 切換目前檔案的配色、括號配對、註解和片段。開檔依副檔名、首行、檔名辨識，找不到時用一般文字。各步驟優先採用個人對應。tsconfig.json 與 jsconfig.json 優先於內建 .json 規則，使用 JSONC。個人 .json 對應仍優先。

- TypeScript 適用於 .ts（含 .d.ts）、.mts 和 .cts。JSX 與 TSX 分別在 JavaScript 與 TypeScript 上增加標籤和表達式。一般 .js 與 .ts 維持指令碼模式。
- PowerShell 適用於 .ps1、.psm1 和 .psd1。另支援 Rust（.rs）、Go、Kotlin（.kt 和 .kts）、Swift、Dart、R、Zig 和 .zon。Shell 涵蓋 .bash、.zsh、.ksh 及 .bashrc 等啟動檔。Gemfile 與 Rakefile 採用 Ruby。
- TOML、INI 和 JSONC 各有專用規則。.cfg 可視需要手動切換至 INI。JSON Lines（.jsonl 和 .ndjson）和 .geojson 沿用 JSON。Makefile 涵蓋 Makefile、GNUmakefile、.mak 及 .mk。CMake 涵蓋 CMakeLists.txt 和 .cmake。
- Dockerfile 也適用於 Containerfile、Dockerfile.dev、Dockerfile.prod、Dockerfile.test 及 Containerfile.dev。Dotenv 辨識 .env 和尾綴 .local、.production、.development、.test、.example、.staging。.env.json 用 JSON。Git Ignore 適用於 .gitignore 和 .dockerignore。上色時不展開變數，也不判斷忽略規則。
- SCSS、Sass、Less、GraphQL（.graphql 和 .gql）、Terraform（.hcl、.tf 和 .tfvars）、Protocol Buffers（.proto）、SystemVerilog（.sv 和 .svh）各有專用規則。.v 沿用 Verilog。Log 標示日誌等級。CSV 和 TSV 可辨識跨行引號欄位，不交替欄色。

## 既有設定與限制

未另指定配色、情境快捷鍵或片段時，TypeScript、JSX 和 TSX 沿用 JavaScript，INI 沿用 Windows Registry File，JSONC 沿用 JSON，Makefile 和 CMake 沿用 UNIX Configuration。原本套用這些舊規則的檔案也保留編輯偏好，包括 .ts、.jsx、.tsx、.ini、上述兩個 JSON 專案檔名、Makefile、.mak 和 CMakeLists.txt。儲存前可核對行尾清理與縮排選項。

以下詞彙分析功能需選用[完整上色](75-performance.md)。Rust 原始字串最多 255 個井號，註解最多巢狀 255 層。複雜泛型可能誤判為標籤。JSX 和 TSX 最多追蹤四組交替的標籤與表達式，每組最多 31 層標籤或 15 層大括號。Vue 和 Svelte 支援基本模板表達式，以及 JavaScript、TypeScript、CSS、SCSS、Sass 和 Less 的指令碼或樣式區段。未知區段語言以一般文字顯示。

Markdown 圍欄後可標 js、javascript、ts、typescript、c、cpp、c++、py 或 python。未知或省略語言時沿用圍欄色。前面最多三個空格，結尾用同種標記且至少等長。圍欄向前查看最多 4096 字元。行內程式碼、粗體和連結限短單行。若用兩個空格換行，請保留行尾空格。

要精確比對，請在個人的 firstline.list 或 filename.list 第一行寫入 # madedit-list-v2。前者用 @bash 指定解譯器，後者用 =Dockerfile.dev 指定完整檔名，後接空白和 .syn 檔名。未標版本的清單沿用子字串與檔名主體比對。

Tools → Syntax Highlighting Settings... 選語法和項目，調前景、背景、粗體、斜體、底線。Other Color 可選其他顏色。Load 載入配色，Save 用新名稱儲存，Delete 刪除自訂配色。帶星號方案受保護。按 OK 套用。syntax 目錄的 .syn 定義語法，.sch 保存配色，extension.list、firstline.list、filename.list 提供辨識規則。更改前先備份，重啟後以樣本確認。
