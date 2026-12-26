# 78 全套回歸與驗收紀錄

[工作單地圖](../map.md) · [驗收規格](../spec.md)

直接前置為77。

把文件及實際程式一致性檢查納入回歸，彙整各平台測試與限度。

## 驗收

- [x] 跑建置腳本檢查、離線測試、兩平台 CTest 及安裝驗證。區分原生、sysroot、Wine 和未測環境。

## 重現方式

1. 依[建置說明](../../../zh-TW/build.md)準備建置相依，執行 `./tests/build-script.sh` 和 `./scripts/build.sh linux windows`。
2. 分別以 `ctest --test-dir build/linux-debian10-x86_64 --output-on-failure` 和 `ctest --test-dir build/windows-x86_64 --output-on-failure` 測試。需安裝 Xvfb、xauth、xdotool 和 Wine，確認桌面測試沒有略過。
3. 單獨更新文件時執行 `python3 scripts/manual-keys.py --check` 和 `python3 tests/manual.py`。執行 `python3 scripts/manual.py build/help`，整包搬移 help 後離線開啟 en/index.html 和 zh-TW/index.html。
4. Autotools 在已設定的獨立目錄執行 `make check-local`、以暫存 DESTDIR 安裝和移除說明，執行 `make dist`，解壓後重複文件測試並比對產物。

## 驗證界線

Windows 7 SP1、Windows Server 2012 GUI 和 Debian 10 完整桌面仍需原生發行驗收。以一般使用者在含空白與中文的路徑安裝並斷網。測試英語與繁中啟動、F1、選單、自訂鍵位、輸入法、缺檔及預設 HTML 程式。檢查圖文切換、搜尋、列印預覽、範例複製及無關聯時的操作。Wine 用暫時檔案關聯驗證路徑交接，Linux 以 xdg-open 替身記錄路徑。此處未評估個別瀏覽器排版、macOS、舊式獨立建置程式或接近 32 GiB 的檔案。

## 驗收結果

- Linux CTest 16/16，含 Debian 10 sysroot、執行階段、Buster 動態庫下的桌面測試及 wxGTK 整合。逐一核對執行中的 330 個指令與 132 組鍵位。隔離設定另外實測繁中 F1 及移走繁中頁後的英文後援。
- Windows 交叉建置 CTest 4/4，含 Windows 7 API、Wine NT 6.1 和 6.2。兩模式均測過缺件提示及補回資源後經測試用記事本開啟 HTML。Windows 指令與鍵位按原始碼核對。
- 建置腳本、雙語目錄與連結、PNG 尺寸與替代文字、Markdown 轉換、鍵位表、Autotools 說明安裝和原始碼包重建均通過。Linux 與 Windows 兩份 help 各 18 個檔案，與乾淨重建內容逐一相同。
