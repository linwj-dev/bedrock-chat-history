#pragma once

namespace chat_history {

struct Config {
    int version    = 1;
    int showOnJoin = 20;  // 玩家进服时展示的历史聊天条数。
    int maxRecords = 100; // 最多保留（持久化）的记录条数。
};

} // namespace chat_history
