# 工作單、前置條件與進度

[計畫](README.md) · [共同驗收](spec.md) · [停止與通知](spec.md#停止與通知)

依編號交付，表中列直接前置。每單記錄實作、功能驗證、限制與審查進度。架構固定成本零容忍，已確認的退化均須追蹤。

## 執行與審查

計畫及第一組起點為 `8be18c9bfa4378bd215a940ae01cfe7a3d9d7075`。測試與獨立審查採用 balanced。依序在 01、02、05、06、07、14、19、20、21、22、25 後審查。下一組從上一組通過審查且含修正的版本開始。25 另核對整份計畫的整合結果。

2026-12-29 依使用者指示，01 直接結案，14、19、25 完成後各量測一次，最後比較四份本機結果。這個時程取代逐單效能檢定及 06 量測。沿用架構限制、功能驗證與獨立審查。

## 一　辨識與既有規則

| 工作單 | 直接前置 | 狀態 |
| --- | --- | --- |
| [01 語法基準與退化偵測](issues/01-baseline.md) | 無 | 已結案，見[本機結果](issues/01-baseline.md#本機結果)。已審查 `ef72033`，補強報表與快照核對。額外壓力樣本另列，不回填基準 |
| [02 補齊可直接共用的副檔名與檔名](issues/02-aliases.md) | 01 | 已實作，安裝版整合測試通過，已審查 `1727192` |
| [03 更新 JavaScript、HTML 與 CSS](issues/03-web-keywords.md) | 02 | 已實作，安裝版整合測試通過，已審查 `aeeae2b` |
| [04 更新 Python 與 PHP](issues/04-script-keywords.md) | 02 | 已實作，安裝版整合測試通過，已審查 `aeeae2b` |
| [05 更新 C/C++、Java 與 C#](issues/05-compiled-keywords.md) | 02 | 已實作，安裝版整合測試通過，已審查 `aeeae2b` |
| [06 首行、隱藏檔與複合檔名辨識](issues/06-detection.md) | 03、04、05 | 已實作，安裝版整合測試通過，已審查 `e2db656` |

## 二　優先補齊

| 工作單 | 直接前置 | 狀態 |
| --- | --- | --- |
| [07 獨立 TypeScript 規則與相容性](issues/07-typescript.md) | 06 | 已實作，安裝版整合測試通過，已審查 `a402309` |
| [08 PowerShell](issues/08-powershell.md) | 06 | 已實作，安裝版整合測試通過，已審查 `868dd47` |
| [09 Rust 與 Go 基礎規則](issues/09-rust-go.md) | 06 | 已實作，安裝版整合測試通過，已審查 `868dd47` |
| [10 Kotlin 與 Kotlin Script](issues/10-kotlin.md) | 06 | 已實作，安裝版整合測試通過，已審查 `868dd47` |
| [11 TOML 與 INI](issues/11-toml-ini.md) | 06 | 已實作，安裝版整合測試通過，已審查 `868dd47` |
| [12 JSONC 與特定 JSON 檔名](issues/12-jsonc.md) | 06 | 已實作，安裝版整合測試通過，已審查 `868dd47` |
| [13 Dockerfile、Dotenv 與 Git Ignore](issues/13-dev-files.md) | 06 | 已實作，安裝版整合測試通過，已審查 `868dd47` |
| [14 CMake 與 Makefile](issues/14-build-files.md) | 07、08、09、10、11、12、13 | 已實作，安裝版整合測試通過，已審查 `868dd47` |

## 三　其他常用格式

| 工作單 | 直接前置 | 狀態 |
| --- | --- | --- |
| [15 Swift 與 Dart](issues/15-swift-dart.md) | 14 | 已實作，安裝版整合測試通過，待組審 |
| [16 R 與 Zig](issues/16-r-zig.md) | 14 | 已實作，安裝版整合測試通過，待組審 |
| [17 SCSS、Sass、Less 與 GraphQL](issues/17-styles-graphql.md) | 14 | 已實作，安裝版整合測試通過，待組審 |
| [18 Terraform、Protocol Buffers 與 SystemVerilog](issues/18-infra-hardware.md) | 14 | 已實作，安裝版整合測試通過，待組審 |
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

## 退化追蹤

包含已確認但低於實質門檻的退化。每筆保留處置及後續複查結果。只有同版量測時，差異記在 01，不推論產品退化。

| 工作單與樣本 | 對照及候選版 | 差值與證據 | 原因及處置 | 複查工作單與狀態 |
| --- | --- | --- | --- | --- |
| 尚無已確認的產品退化 | — | — | — | — |

## 本機觀察

- 14 相對 01，624 項主要指標中 97 項增加達參考門檻。首次啟動 +23.817 ms，再啟 −0.077 ms，啟動讀取 +18 次，RSS +8 KiB。純文字捲動 P95 +1.118 ms。最大捲動差為 SCSS +9.350 ms，兩側仍為 Plain Text。樣本間方向不一，單輪不足以區分環境波動和產品影響。19、25 再比較，保留完整報表。
