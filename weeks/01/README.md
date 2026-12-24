# 第 1 周 · 同一账户的两只股票

持有 500 股 600000.SH 和 200 股 000001.SZ，账户共有 100000 分。哪几项检查依赖证券 ID，哪几项依赖整个账户？

## 先读已实现的下单路径

1. 执行 `./lab test` 和 `./lab multi`。先看 [初始持仓](../../examples/session.hpp) 和 [6 张委托](../../examples/two_symbols.csv)，纸上推演第 3、5 张为什么被拒。
2. 从 [回放入口](../../apps/replay.cpp) 追到 [订单管理器](../../src/oms/order_manager.cpp) 的 submit，阅读 [纯风控检查](../../include/trading/risk/pre_trade.hpp) 和 [账户](../../include/trading/account.hpp)。说出为什么卖出要按证券冻结、买入要按账户冻结。
3. 执行 `./lab check 1`。这一条已经实现，它和双证券样例使用同一段代码。

## 你的练习

| 验收命令 | 需要实现的行为 |
|---|---|
| `./lab check 2` | Ack 将 Pending 更新为 Accepted，写回原订单并返回当前状态，不重复冻结 |
| `./lab check 3` | 第一笔卖出成交。用原单证券找到持仓，检查剩余量并更新已成交、今日卖出、冻结和资金 |
| `./lab check 7` | 撤单申请后仍可成交，期间保持 CancelPending。相同订单的 T2 重发只能记一次。确认撤成只释放余量 |
| `./lab check 11` | 买入全成后迟到的 Ack 不能让 Filled 倒退。今天买入的股数不增加今天可卖量 |
| `./lab check` | 再处理撤单失败、价差退款、跨证券交错成交。成交编号只在同一订单内去重 |

## 额外实验

将 [双证券样例](../../examples/two_symbols.csv) 复制到 build/trial.csv，把第 2 张委托由 200 股改成 100 股，运行 `./lab run build/trial.csv`。第 3 张应从 Rejected 变为 Pending。检查另一只证券的可卖量有没有改变。

[验收程序](../../tests/week01.cpp) · [模块与数据契约](../../docs/architecture.md) · [下一周](../02/README.md)
