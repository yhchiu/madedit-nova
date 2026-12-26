# 從 MadEdit 升級

[文件目錄](../README.md) · [English](../en/upgrading.md)

啟動 MadEdit Nova 前，先關閉舊版，備份設定、自訂語法檔和草稿。請保留 `[MadEdit]` 區段和現有檔名。原有的 `.mad-project` 可用 **File → Open Project** 直接開啟。

| 平台 | MadEdit Nova 讀取設定的位置 |
| --- | --- |
| Linux | `~/.madedit/madedit.cfg` |
| macOS | `~/Library/Application Support/MadEdit/MadEdit.cfg` |
| Windows | 與 `MadEditNova.exe` 放在一起的 `MadEdit.cfg` |

Windows 安裝程式只會在新安裝目錄沒有設定檔時，複製 `%LOCALAPPDATA%\Programs\MadEdit\MadEdit.cfg`。升級可攜版時，請關閉兩個版本，再自行複製設定和自訂語法檔。若先前有整合檔案總管，請在 Nova 重新啟用。編輯器可以重建 `FontWidth.dat` 字寬快取。

請將 `syntax`、`locale`、`help` 保留在可攜版執行檔旁，或留在 `MadEdit Nova.app/Contents/Resources` 內。移除舊版前，請確認個人快捷鍵並重新開啟專案。未儲存的草稿處理方式請見[設定與復原](../manual/zh-TW/60-settings.md)。
