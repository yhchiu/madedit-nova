# 工作單、前置條件與進度

[計畫](README.md) · [共同驗收](spec.md) · [停止與通知](spec.md#停止與通知)

依編號安排交付，表中列直接前置。每一階段最後一單負責該階段的累積驗收。狀態可用「待辦」、「進行中」、「效能受阻」、「已驗收」。任何引擎擴充若無法維持效能，立即停下並直接通知使用者。不得跳過受阻工作單繼續相依變更。

## 一　辨識與既有規則

| 工作單 | 直接前置 | 狀態 |
| --- | --- | --- |
| [01 語法基準與退化偵測](issues/01-baseline.md) | 無 | 待辦 |
| [02 補齊可直接共用的副檔名與檔名](issues/02-aliases.md) | 01 | 待辦 |
| [03 更新 JavaScript、HTML 與 CSS](issues/03-web-keywords.md) | 02 | 待辦 |
| [04 更新 Python 與 PHP](issues/04-script-keywords.md) | 02 | 待辦 |
| [05 更新 C/C++、Java 與 C#](issues/05-compiled-keywords.md) | 02 | 待辦 |
| [06 首行、隱藏檔與複合檔名辨識](issues/06-detection.md) | 03、04、05 | 待辦 |

## 二　優先補齊

| 工作單 | 直接前置 | 狀態 |
| --- | --- | --- |
| [07 獨立 TypeScript 規則與相容性](issues/07-typescript.md) | 06 | 待辦 |
| [08 PowerShell](issues/08-powershell.md) | 06 | 待辦 |
| [09 Rust 與 Go 基礎規則](issues/09-rust-go.md) | 06 | 待辦 |
| [10 Kotlin 與 Kotlin Script](issues/10-kotlin.md) | 06 | 待辦 |
| [11 TOML 與 INI](issues/11-toml-ini.md) | 06 | 待辦 |
| [12 JSONC 與特定 JSON 檔名](issues/12-jsonc.md) | 06 | 待辦 |
| [13 Dockerfile、Dotenv 與 Git Ignore](issues/13-dev-files.md) | 06 | 待辦 |
| [14 CMake 與 Makefile](issues/14-build-files.md) | 07、08、09、10、11、12、13 | 待辦 |

## 三　其他常用格式

| 工作單 | 直接前置 | 狀態 |
| --- | --- | --- |
| [15 Swift 與 Dart](issues/15-swift-dart.md) | 14 | 待辦 |
| [16 R 與 Zig](issues/16-r-zig.md) | 14 | 待辦 |
| [17 SCSS、Sass、Less 與 GraphQL](issues/17-styles-graphql.md) | 14 | 待辦 |
| [18 Terraform、Protocol Buffers 與 SystemVerilog](issues/18-infra-hardware.md) | 14 | 待辦 |
| [19 Log、CSV 與 TSV](issues/19-log-delimited.md) | 15、16、17、18 | 待辦 |

## 四　混合語言

| 工作單 | 直接前置 | 狀態 |
| --- | --- | --- |
| [20 跨行狀態與特殊字串的可行性](issues/20-line-state.md) | 19 | 待辦 |
| [21 內嵌語言區段與增量更新](issues/21-embedded.md) | 20 | 待辦 |
| [22 JSX 與 TSX](issues/22-jsx-tsx.md) | 21 | 待辦 |
| [23 Vue 與 Svelte 單檔元件](issues/23-vue-svelte.md) | 21 | 待辦 |
| [24 Markdown 圍欄與行內語法](issues/24-markdown.md) | 21 | 待辦 |
| [25 完整回歸、手冊與發行驗收](issues/25-release.md) | 22、23、24 | 待辦 |
