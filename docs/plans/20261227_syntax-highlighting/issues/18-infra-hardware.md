# 18 Terraform、Protocol Buffers 與 SystemVerilog

[工作單與進度](../map.md) · [效能限制與共同驗收](../spec.md) · [停止與通知](../spec.md#停止與通知)

直接前置為 14。

建立 HCL 與 Terraform 的 `.hcl`、`.tf`、`.tfvars`，Protocol Buffers 的 `.proto`，以及 SystemVerilog 的 `.sv`、`.svh` 規則。保留 `.v` 的 Verilog 及既有 VHDL 對應。

## 驗收

- [x] 驗證 HCL 區塊與變數、`.proto` 宣告和欄位編號、SystemVerilog 的 `logic`、`always_ff`、`interface` 和前置指令。三組分開驗收。
- [x] 比較大型設定與硬體描述檔的記憶體、長行掃描及反覆切換。需啟用新解析能力時先適用引擎停止條件。
- [x] 核對固定成本與功能相容性，效能樣本併入 [工作單 19 的本機量測](../spec.md#本輪適用方式)。

## 驗證紀錄

Terraform、Protocol Buffers、SystemVerilog 分別以安裝版及可攜版驗證宣告、變數、欄號、前置指令及註解。Verilog 與 VHDL 對應不變。HCL heredoc、巨集展開不在基本規則內。

19 已量測三種逾 1 MiB 檔案的記憶體及一次往返切換，長行與多次切換由 25 補測。

25 已補測約兩千字元一行的大檔與每種語法 100 次往返切換。Terraform、Protocol Buffers、SystemVerilog 的切換 P95 分別為 15.947、15.652、16.967 ms，長行檔峰值分別為 111,588、110,892、111,360 KiB。

[四輪比較與補充量測](../performance.md)
