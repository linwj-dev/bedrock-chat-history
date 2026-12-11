# chat-history

[English](README.md) | 简体中文

LeviLamina 服务端模组：记录全服公屏聊天，并在玩家进服时回放最近若干条。

## 功能

- 记录 `PlayerChatEvent` 中的公屏聊天（玩家名、消息、Unix 时间戳）。
- 玩家进服时以灰色（`§7`）回放最近 `showOnJoin` 条，按时间从旧到新。
- 被其他模组取消（屏蔽、过滤）的消息不会被记录。
- 记录持久化到 `mods/chat-history/data/history.json`，每条消息立即落盘；超过 `maxRecords` 的旧记录被丢弃。
- 模组禁用或卸载时再保存一次。

## 环境要求

- LeviLamina `26.60.x`
- 构建工具链：xmake + clang-cl（Visual Studio）。

## 构建

```powershell
xmake
```

产物在 `bin/chat-history/`（`chat-history.dll` 与 `manifest.json`）。`manifest.json` 的版本号取自最近的 git tag，格式为 `vX.Y.Z`；没有可解析的 tag 时为 `0.0.0`。

## 安装

把 `bin/chat-history` 整个目录复制到服务端的 `mods/` 目录下，重启服务端。

## 配置

`mods/chat-history/config/config.json`，首次启动时自动生成默认值：

```json
{
  "version": 1,
  "showOnJoin": 20,
  "maxRecords": 100
}
```

| 字段 | 含义 | 说明 |
| --- | --- | --- |
| `showOnJoin` | 进服时回放的条数 | 小于等于 0 时按 20 处理 |
| `maxRecords` | 最多保留的记录条数 | 小于等于 0 时按 100 处理 |

配置在模组 `load` 阶段读取，修改后需要重启服务端或重载模组。

## 数据

`mods/chat-history/data/history.json`：

```json
{
  "records": [
    { "player": "Steve", "message": "hello", "time": 1730000000 }
  ]
}
```

文件不存在、为空、损坏或格式不符时，从空白记录开始。

## 行为说明

- 只记录 `PlayerChatEvent`。原版 `/tell`、`/msg` 等私聊走命令通道，不触发该事件，不会被记录；如果其他模组用 `PlayerChatEvent` 转发私聊或自定义消息，这些内容也会被记录并回放给所有进服玩家。
- 聊天监听器使用 `EventPriority::Lowest`，在其他模组的过滤器之后执行。LeviLamina 在事件被取消后不再调用后续监听器，因此被屏蔽的消息不会进入历史。
- 回放文本与原消息一致，不做转义，消息里的 `§` 格式代码会原样显示。
- 模组不注册命令和权限节点，不发起任何网络请求。

## 安全说明

- 没有外部输入可控的路径、命令或格式化字符串：文件路径固定在模组的配置目录和数据目录内，回放使用 `std::format` 的固定格式串，消息作为参数传入。
- 历史文件由本模组读写。能修改 `mods/chat-history/data/history.json` 的人可以在回放中伪造任意玩家名的消息，请确保模组目录只对服务端运行账户可写。

## 目录结构

| 文件 | 作用 |
| --- | --- |
| `src/mod/ChatHistoryMod.{h,cpp}` | 模组入口、配置加载、事件监听注册 |
| `src/mod/ChatHistory.{h,cpp}` | 聊天记录的内存存储与持久化 |
| `src/mod/Config.h` | 配置结构 |
| `src/mod/MemoryOperators.cpp` | 接入 LeviLamina 的内存分配器 |
| `manifest.json` | 模组清单模板 |
| `xmake.lua` | 构建配置 |
