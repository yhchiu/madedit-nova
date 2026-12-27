# 從 MadEdit 升級

[文件目錄](../README.md) · [English](../en/upgrading.md)

升級前請先用舊版開啟並另存需要的草稿，再關閉程式，備份設定與自訂語法檔。MadEdit Nova 沿用設定檔內的 `[MadEdit]` 區段。原有的 `.mad-project` 可用 **File → Open Project** 直接開啟。

## 安裝版

啟動時若找不到新設定檔，程式會複製下表的舊檔。原檔會保留，已有的新設定也不會被覆寫。

| 平台 | 新設定檔 | 舊設定檔 |
| --- | --- | --- |
| Windows | `%LOCALAPPDATA%\madedit-nova\madedit-nova.cfg` | 優先找 `MadEditNova.exe` 旁的 `MadEdit.cfg`，再找 `%LOCALAPPDATA%\Programs\MadEdit\MadEdit.cfg` |
| Linux | `~/.madedit-nova/madedit-nova.cfg` | `~/.madedit/madedit.cfg` |
| macOS | `~/Library/Application Support/madedit-nova/madedit-nova.cfg` | `~/Library/Application Support/MadEdit/MadEdit.cfg` |

## 可攜版

將整個壓縮檔解壓至可寫入的資料夾。程式會辨識執行檔旁的 `madedit-nova.portable` 標記，macOS 的標記在 `MadEdit Nova.app/Contents/Resources` 內。設定檔位於執行檔或 `.app` 旁的 `data/madedit-nova/madedit-nova.cfg`。搬移時請連同 `data` 資料夾一起帶走。

可攜版不會匯入電腦上的安裝版設定。Windows 可攜版若還沒有新設定，會複製執行檔旁的舊 `MadEdit.cfg`。若想沿用舊版 Linux 或 macOS 的設定，請在首次啟動前自行建立 `data/madedit-nova`，將舊設定複製進去並改名為 `madedit-nova.cfg`。

## 自訂語法和草稿

請把自訂語法檔複製到新設定目錄下的 `syntax`。編輯器會重建 `FontWidth.dat` 字寬快取。若先前有整合檔案總管，請在 Nova 重新啟用。

舊版的 `session` 和 `recovery` 草稿不會自動搬移。Windows 的舊草稿在 `%LOCALAPPDATA%\MadEdit`，Linux 和 macOS 的舊草稿在舊設定檔所在目錄。請先確認需要的內容都已存檔，再移除舊版。詳見[設定與復原](../manual/zh-TW/60-settings.md)。
