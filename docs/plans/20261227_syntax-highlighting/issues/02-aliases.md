# 02 補齊可直接共用的副檔名與檔名

[工作單與進度](../map.md) · [效能限制與共同驗收](../spec.md) · [停止與通知](../spec.md#停止與通知)

直接前置為 01。

在三份對應表中優先補 Shell 的 `.bash`、`.zsh`、`.ksh` 和啟動檔、Python `.pyi`、Ruby 的 Gemfile 與 Rakefile、C++ 的 `.ipp`、`.tpp`、`.inl`、`.ixx`、C# `.csx` 及 SQL `.ddl`、`.dml`。補 Markdown 別名、XML 系列的 `.svg`、`.xsd`、`.xsl`、`.xslt`、`.xhtml`，以及 JSON 的 `.jsonl`、`.ndjson`、`.geojson`、`.webmanifest`。

## 驗收

- [x] 逐項驗證查表結果與開檔後語法，檢查多筆 JSON、大小寫、空檔、隱藏檔和未知副檔名。表格無法精確表達的檔名移交 06。`.plist` 要區分 XML 與二進位，不強制套用 XML。
- [x] 安裝版抽驗各群開檔、另存與手動切換。原有副檔名及個人定義不受影響，補別名不重複載入相同語法。
- [x] 核對固定成本與功能相容性，效能樣本併入 [工作單 14 的本機量測](../spec.md#本輪適用方式)。

## 驗證紀錄

Shell、Python、Ruby、C/C++、C#、SQL、Markdown、XML、JSON 九組別名原樣本均為純文字。新增 24 個副檔名，不增加語法定義。`syntax-resources`、`wxgtk-syntax` 驗證對應、大小寫、個人優先、空檔、JSON 多行、切換、復原與另存重開。`.plist` 保留首行 XML 判定。獨立審查發現檔名表也會命中 Gemfile.lock。Gemfile、Rakefile 與隱藏啟動檔交 06 做完整檔名比對。補測二進位 plist、編輯及切換中間狀態與重開後樣式。
