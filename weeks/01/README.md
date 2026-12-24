# 第 1 周 · 第一笔委托与账本

从 500 股昨仓卖出 300 股，撤单期间又成交了一笔。如何保证每股只扣一次？

## 动手顺序

1. 先用 `./lab demo` 看事件。对照 [事件定义](../../include/trading/event.hpp) 和 [账本](../../include/trading/oms/order_manager.hpp)，分清余额与冻结额、订单 ID 与成交 ID。
2. 打开 [订单管理器](../../src/oms/order_manager.cpp)，只写 Submit 中的卖出分支。按 order_id 保存订单，返回 Pending。执行 `./lab check 1`，应得持仓 500、可卖 200、冻结 300 股，现金保持 100000 分。
3. 依次做 `./lab check 3`、`./lab check 7`、`./lab check 11`。每次只处理第一处差异。最后运行 `./lab check` 和 `./lab run`。

## 本周实验

在第 5 条回报到达后，撤单结果仍未知，状态保持 CancelPending。撤单失败恢复 Partial，全部成交后晚到的 Ack 不改变 Filled。买入限价 500 分，实际成交 490 分，按限价解除对应冻结，按成交价扣钱。

## 验收

[验收程序](../../tests/week01.cpp) 的 11 步与附加用例都通过。另写一条独立用例，验证两张卖单不能同时占用同一批可卖股。

[返回学习路线](../../README.md) · [下一周](../02/README.md)
