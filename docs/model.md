# 从多证券账户到模拟柜台

## 从一张卖单读懂数据模型

```text
证券目录 InstrumentCatalog           账户 Account
600000.SH → 101 ────────────────→ positions[101]   昨仓 500 股
000001.SZ → 202 ────────────────→ positions[202]   昨仓 200 股
                                    cash           100000 分
                                    frozen_cash         0 分

订单表 orders
"SA" → Order → request.instrument_id = 101 → 只冻结 101 的股票
"SB" → Order → request.instrument_id = 202 → 只冻结 202 的股票
"BA" → Order → request.instrument_id = 101 → 冻结账户资金
```

[初始数据](../examples/session.hpp) 在应用入口注入。不要把教学账户的股数和现金写进核心结构的默认值。没有持仓的证券可以提交买单。持仓缺失与证券未登记要区分开来，后者会触发输入错误。

| 对象 | 键或职责 | 后续谁会使用 |
|---|---|---|
| [Instrument](../include/trading/instrument.hpp) | 从带交易所后缀的 symbol 查 InstrumentId，保存代码、交易所、价位和买入单位 | 行情、风控、订单、适配层 |
| [Account](../include/trading/account.hpp) | 持有全账户现金和持仓表。可用现金等于余额减冻结 | 订单预留、资金查询和对账 |
| [Position](../include/trading/position.hpp) | 同一账户内按 InstrumentId 区分。总量为昨仓加今买减今卖，可卖为昨仓减今卖减卖出冻结 | 策略、风控、日终核对 |
| [OrderRequest 和 Order](../include/trading/order.hpp) | 本地 OrderId 定位订单，request 保存原始证券、方向、限价、数量，订单跟踪累计成交与状态 | 策略生成委托，OMS 管理，网关翻译 |
| [Event](../include/trading/event.hpp) | seq 表示输入次序。练习中由订单号与成交号共同标识一次成交 | CSV、模拟网关、事件日志 |
| [OrderManager](../src/oms/order_manager.cpp) | 只有一个写入者更新账户和订单。按原单检查回报的证券和方向 | 核心事件循环 |

## 实际走一遍

执行 `./lab multi`。输入来自 [two_symbols.csv](../examples/two_symbols.csv)，价格与数量全是虚构的。每行显示该证券和全账户资金，结尾按 ID 展示全部持仓。

| 委托 | 结果 | 101 可卖 | 202 可卖 | 账户可用资金（分） |
|---|---|---:|---:|---:|
| SA 卖 101，300 股 | Pending | 200 | 200 | 100000 |
| SB 卖 202，200 股 | Pending | 200 | 0 | 100000 |
| SC 再卖 202，100 股 | Rejected | 200 | 0 | 100000 |
| BA 买 101，100 股 × 800 分 | Pending | 200 | 0 | 20000 |
| BB 买 202，100 股 × 500 分 | Rejected | 200 | 0 | 20000 |
| BC 买 202，100 股 × 200 分 | Pending | 200 | 0 | 0 |

提交卖单只改变冻结，提交买单也不会增加持仓。使用 `account.position(id)` 得到只读查询结果的副本。写入已有持仓要使用 `account_.positions.at(id)` 的引用，首次买入成交才需要按 ID 建仓。

## 以后如何沿用

- 第 3 周行情与策略以 InstrumentId 关联。策略产生 OrderRequest，经 submit 检查和预留。回放用 apply 处理 Submit，两条入口调用相同的 submit，每张委托只调用一次。
- 第 4 周扩展 check_order。日内涨跌停、停牌和行情时效随交易日变化，按证券另存市场状态。当前只检查基础参数、买入单位、资金与可卖量。
- 第 5–8 周在网络和 SDK 外围转换代码、单位与标识。柜台订单号与本地 OrderId 分开映射，回报缺证券时可由原单补齐，冲突时停下核查。当前没有外发交易接口。
- 第 9 周把证券映射版本、交易日和订单映射与日志一起保存。仅内存中的整数 ID 不足以恢复。真实成交编号的唯一性按具体柜台定义。快照中已有未结委托时必须支持核对恢复，不能套用当前无挂单的日初构造函数。
- 增加账户时，让每个账户拥有独立的订单管理器，入口按 AccountId 路由。相同的 InstrumentId 可以对应不同账户内的不同持仓。多市场、衍生品或更高价格精度将需要扩展当前普通 A 股的计量与规则。

[架构与 CSV](architecture.md) · [第一周](../weeks/01/README.md)
