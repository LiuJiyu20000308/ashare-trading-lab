# 模块分工与扩展方式

先读 [账户、持仓和订单如何关联](model.md)。

## 第一周只跟踪一次函数调用

```text
带 symbol 的 CSV → read_events → vector<Event> → replay 主循环
                                                  ├─ 预览：打印事件
                                                  └─ 回放：apply(event) → 状态 + account()
```

1. 从 [replay.cpp](../apps/replay.cpp) 的 for 循环开始看。预览和回放共用输入，只有回放会调用 apply。
2. [Event](../include/trading/event.hpp) 是一条事实或请求。seq 是回放顺序，order_id 标识委托，trade_id 标识成交。第 5、6 条的 seq 不同，但 trade_id 相同。
3. [OrderManager](../include/trading/oms/order_manager.hpp) 拥有订单表、成交去重集合与账户。第 1 周使用一个线程，不需要锁。apply 返回这一笔订单的新状态，account() 只提供只读视图。
4. [验收程序](../tests/week01.cpp) 直接调用同一个接口。把 seq 当成输入次序，勿按序号硬编码答案。数量按股，价格和资金按分。输入金额乘法已检查范围，账户累计加减仍要自行检查。

### 练习文件约定

固定八列，不支持引号或内嵌逗号。旧版七列文件需在 order_id 后补入 symbol，不能猜测证券。

```csv
seq,event,order_id,symbol,side,qty,price_fen,trade_id
1,Submit,S1,600000.SH,Sell,300,1000,
2,Ack,S1,600000.SH,Sell,,,
```

证券必须在 [示例证券表](../examples/session.hpp) 中登记。严格按递增的正整数 seq 排序。每行必须有 order_id 和 Buy/Sell 方向。其余栏位按下表填写，留空的数字在内存中显示为 0。

| event | qty | price_fen | trade_id |
|---|---|---|---|
| Submit | 申报量 | 限价 | 空 |
| Ack / CancelRequest / CancelRejected | 空 | 空 | 空 |
| Fill | 本次成交量 | 成交价 | 必填 |
| CancelConfirmed | 本次撤成量 | 空 | 空 |

重复成交测试要保留 order_id 和 trade_id 并使用新的 seq。可复制原文件到 build/trial.csv，修改后执行 `./lab run build/trial.csv`。不要改动原始验收文件。

## 后续模块何时加入

| 周 | 建议新增位置 | 分工 |
|---|---|---|
| 2 | src/oms/ | 完善订单状态机与跨日结算，先保证第一周回归测试通过 |
| 3–4 | src/market/、src/strategy/、include/trading/risk/、src/sim/ | 行情进策略，交易意图经风控后预留，模拟网关生成回报 |
| 5–6 | src/net/、apps/mock_exchange.cpp | 编解码和连接管理分开测，网络层不直接改仓位 |
| 7–8 | src/gateway/、src/core/ | 模拟 SDK 适配、事件队列和主循环，SDK 依赖可选 |
| 9–10 | src/recovery/、apps/reconcile.cpp | 记录、恢复与对账，恢复时禁止重发 |
| 11–12 | benchmarks/、docs/ | 固定输入压测、复现命令和运行手册 |

每个模块在首次使用时再建目录。公共头文件放在 include/trading/ 下与实现同名的目录。新增实现后将它加入 trading 库，测试文件独立编译。例如第 2 周创建文件后可在 CMakeLists.txt 末尾加入

```cmake
target_sources(trading PRIVATE src/oms/settlement.cpp)
add_executable(week02_tests tests/week02.cpp)
target_link_libraries(week02_tests PRIVATE trading)
add_test(NAME settlement COMMAND week02_tests)
```

用 `./lab test` 运行注册的用例。第一周完成后，可将 week01_check 也注册成回归测试。

[返回首页](../README.md) · [每周复盘模板](review.md)
