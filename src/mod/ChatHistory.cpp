#include "mod/ChatHistory.h"

#include "ll/api/io/FileUtils.h"

#include <nlohmann/json.hpp>

#include <utility>

namespace chat_history {

ChatHistory& ChatHistory::getInstance() {
    static ChatHistory instance;
    return instance;
}

void ChatHistory::setLimits(int showOnJoin, int maxRecords) {
    mShowOnJoin = showOnJoin > 0 ? showOnJoin : 20;
    mMaxRecords = maxRecords > 0 ? maxRecords : 100;
}

void ChatHistory::load(std::filesystem::path const& filePath) {
    std::lock_guard lock(mMutex);
    mFilePath = filePath;
    mRecords.clear();

    auto content = ll::file_utils::readFile(filePath);
    if (!content || content->empty()) {
        return;
    }
    try {
        auto data = nlohmann::json::parse(*content);
        if (!data.is_object() || !data.contains("records") || !data["records"].is_array()) {
            return;
        }
        for (auto const& entry : data["records"]) {
            ChatRecord record;
            record.player  = entry.value("player", std::string{});
            record.message = entry.value("message", std::string{});
            record.time    = entry.value("time", (int64)0);
            if (!record.player.empty() && !record.message.empty()) {
                mRecords.push_back(std::move(record));
            }
        }
        // 裁剪到上限，避免历史文件被手动改大后越积越多。
        if ((int)mRecords.size() > mMaxRecords) {
            mRecords.erase(mRecords.begin(), mRecords.end() - mMaxRecords);
        }
    } catch (...) {
        // 历史文件损坏时忽略，从空白开始。
        mRecords.clear();
    }
}

void ChatHistory::save() const {
    std::lock_guard lock(mMutex);
    if (mFilePath.empty()) {
        return;
    }
    auto records = nlohmann::json::array();
    for (auto const& record : mRecords) {
        records.push_back({
            {"player",  record.player },
            {"message", record.message},
            {"time",    record.time   }
        });
    }
    nlohmann::json root;
    root["records"] = records;
    ll::file_utils::writeFile(mFilePath, root.dump(2));
}

void ChatHistory::addRecord(ChatRecord record) {
    {
        std::lock_guard lock(mMutex);
        mRecords.push_back(std::move(record));
        if ((int)mRecords.size() > mMaxRecords) {
            mRecords.erase(mRecords.begin(), mRecords.end() - mMaxRecords);
        }
    }
    save(); // 每条都落盘，崩溃/断电也能保留。
}

std::vector<ChatRecord> ChatHistory::recent() const {
    std::lock_guard lock(mMutex);
    auto count = std::min<int>(mShowOnJoin, (int)mRecords.size());
    return std::vector<ChatRecord>(mRecords.end() - count, mRecords.end());
}

} // namespace chat_history
