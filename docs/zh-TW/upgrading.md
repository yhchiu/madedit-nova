# 從 MadEdit 或舊版 MadEdit Nova 升級

[文件目錄](../README.md) · [English](../en/upgrading.md)

升級前請先另存需要的草稿，關閉所有執行個體，備份設定、自訂語法和草稿。確認新版設定、語法和復原的分頁都正確後，再處理備份。設定檔格式與 `[MadEdit]` 區段維持不變。原有的 `.mad-project` 可用 **File → Open Project** 直接開啟。

## 安裝版

啟動時若新設定檔不存在，程式會依序尋找並複製第一份可用的舊設定檔，原檔會保留。

| 平台 | 預設設定檔 | 舊設定檔搜尋順序 |
| --- | --- | --- |
| Linux | `~/.config/madedit-nova/madedit-nova.cfg` | 先找 `~/.madedit-nova/madedit-nova.cfg`，再找 `~/.madedit/madedit.cfg` |
| Windows | `%LOCALAPPDATA%\madedit-nova\madedit-nova.cfg` | 優先找 `MadEditNova.exe` 旁的 `MadEdit.cfg`，再找 `%LOCALAPPDATA%\Programs\MadEdit\MadEdit.cfg` |
| macOS | `~/Library/Application Support/madedit-nova/madedit-nova.cfg` | `~/Library/Application Support/MadEdit/MadEdit.cfg` |

Windows 與 macOS 的 `syntax/`、`session/` 和 `recovery/` 仍在設定檔所在目錄。Windows 所有資料都留在 Local AppData，快取存入新增的 `cache\` 子目錄。macOS 快取改存於 `~/Library/Caches/<Bundle ID>/`。

### Linux 目錄

安裝版依照 [XDG 基本目錄規範](https://specifications.freedesktop.org/basedir/latest/)分開儲存各類檔案。請為基底目錄指定絕對路徑。變數未設定、值為空或使用相對路徑時，會採用下表的預設位置。

| 基底目錄變數 | 預設位置 | 內容 |
| --- | --- | --- |
| `XDG_CONFIG_HOME` | `~/.config/madedit-nova/` | `madedit-nova.cfg` |
| `XDG_DATA_HOME` | `~/.local/share/madedit-nova/` | `syntax/` 存放自訂語法 |
| `XDG_STATE_HOME` | `~/.local/state/madedit-nova/` | `session/` 存放 Hot Exit 工作階段，`recovery/` 存放救援草稿 |
| `XDG_CACHE_HOME` | `~/.cache/madedit-nova/` | 可重建的字寬快取 |
| `XDG_RUNTIME_DIR` | `$XDG_RUNTIME_DIR/madedit-nova/` | 鎖定檔與單一執行個體通訊端 |

若執行階段目錄不存在、權限不安全或路徑超過通訊端長度限制，程式會發出警告，嘗試使用目前使用者擁有、權限為 `0700` 的私人目錄 `/tmp/madedit-nova-<uid>/`。

系統預設值僅供讀取。程式會依序在 `XDG_CONFIG_DIRS`（預設 `/etc/xdg`）下尋找第一份可讀的 `madedit-nova/madedit-nova.cfg`，補足個人設定未指定的項目。另從 `XDG_DATA_DIRS`（預設 `/usr/local/share:/usr/share`）下的 `madedit-nova/` 讀取額外的語法與翻譯。兩份清單都以冒號分隔，會略過相對路徑。

## 自訂語法與草稿

- 程式會依上表順序，從舊目錄的 `syntax/` 補入缺少的 `.syn`、`.sch`、`.att` 和 `.list` 檔。Windows 沿用新版隨附的語法定義，仍可匯入自訂屬性。
- 程式會從第一個有草稿的舊目錄，成組匯入 `session/tabs.bin` 和已寫入完成的 `recovery/draft-*.bin`。Windows 舊草稿在 `%LOCALAPPDATA%\MadEdit\`。若新目錄已有工作階段或救援草稿，會保留現有的整組資料。其他舊目錄若有需要的草稿，請另行確認。
- 備份資料與狀態目錄時，請保留隱藏標記檔 `.syntax-imported` 和 `.drafts-imported`，避免已移除的項目再次匯入。草稿未加密，請妥善保管備份。字寬快取由程式重建。

## 可攜版

將整個壓縮檔解壓至可寫入的資料夾。程式會辨識執行檔旁的 `madedit-nova.portable` 標記，macOS 的標記在 `MadEdit Nova.app/Contents/Resources` 內。搬移時請連同執行檔或 `.app` 旁的整個 `data` 資料夾一起帶走。子目錄會在需要時建立。

```text
data/madedit-nova/
├── madedit-nova.cfg
├── syntax/
├── session/
├── recovery/
└── cache/
```

可攜版不會匯入電腦上的安裝版資料。Windows 可攜版可匯入執行檔旁的舊 `MadEdit.cfg` 與自訂語法。若想沿用舊版 Linux 或 macOS 的設定，請在首次啟動前將舊檔複製為 `data/madedit-nova/madedit-nova.cfg`。

詳見[設定與復原](../manual/zh-TW/60-settings.md)。若先前有整合檔案總管，請在 Nova 重新啟用。
