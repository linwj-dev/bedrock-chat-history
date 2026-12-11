#pragma once

#include "ll/api/base/StdInt.h"

#include <cstdint>
#include <filesystem>
#include <mutex>
#include <string>
#include <vector>

namespace chat_history {

struct ChatRecord {
    std::string player;
    std::string message;
    int64       time{}; // Unix 时间戳（秒）。
};

// 保存并回放全服共享的公屏聊天记录。
class ChatHistory {
public:
    static ChatHistory& getInstance();

    ChatHistory(ChatHistory const&)            = delete;
    ChatHistory& operator=(ChatHistory const&) = delete;

    void setLimits(int showOnJoin, int maxRecords);

    /// @brief 从磁盘加载历史记录（不存在则跳过）。
    void load(std::filesystem::path const& filePath);

    /// @brief 把当前记录写入磁盘。
    void save() const;

    void addRecord(ChatRecord record);

    /// @return 最近 showOnJoin 条记录（按时间从旧到新排列）。
    std::vector<ChatRecord> recent() const;

private:
    ChatHistory() = default;

    int                     mShowOnJoin = 20;
    int                     mMaxRecords = 100;
    std::filesystem::path   mFilePath;
    std::vector<ChatRecord> mRecords;
    mutable std::mutex      mMutex;
};

} // namespace chat_history
