#include "mod/ChatHistoryMod.h"

#include "mod/ChatHistory.h"
#include "mod/Config.h"

#include "ll/api/Config.h"
#include "ll/api/event/EventBus.h"
#include "ll/api/event/ListenerBase.h"
#include "ll/api/event/player/PlayerChatEvent.h"
#include "ll/api/event/player/PlayerJoinEvent.h"
#include "ll/api/mod/RegisterHelper.h"

#include <ctime>

namespace chat_history {

namespace {
Config config;

// 收录玩家公屏聊天。私聊（/tell、/msg 等）走命令通道，不会触发聊天事件，天然不会被收录。
void setupListeners() {
    using namespace ll::event;
    auto& bus = EventBus::getInstance();

    // 用 Lowest 优先级，保证在所有其他模组的过滤器之后执行，
    // 此时 isCancelled() 已反映最终结果（被屏蔽/过滤的消息不会收录）。
    bus.emplaceListener<PlayerChatEvent>(
        [](PlayerChatEvent& event) {
            if (event.isCancelled()) {
                return;
            }
            auto  message = event.message();
            if (message.empty()) {
                return;
            }
            ChatHistory::getInstance().addRecord(
                {event.self().getRealName(), std::move(message), (int64)std::time(nullptr)}
            );
        },
        EventPriority::Lowest
    );

    // 玩家进服时回放最近的历史聊天（灰色显示，与实时消息区分）。
    bus.emplaceListener<PlayerJoinEvent>([](PlayerJoinEvent& event) {
        auto&       player  = event.self();
        auto const& records = ChatHistory::getInstance().recent();
        for (auto const& record : records) {
            player.sendMessage(std::format("§7{}: {}", record.player, record.message));
        }
    });
}
} // namespace

ChatHistoryMod& ChatHistoryMod::getInstance() {
    static ChatHistoryMod instance;
    return instance;
}

bool ChatHistoryMod::load() {
    auto& logger = getSelf().getLogger();

    const auto& configFilePath = getSelf().getConfigDir() / "config.json";
    if (!ll::config::loadConfig(config, configFilePath)) {
        logger.warn("Cannot load configurations from {}", configFilePath);
        if (!ll::config::saveConfig(config, configFilePath)) {
            logger.error("Cannot save default configurations to {}", configFilePath);
        }
    }
    ChatHistory::getInstance().setLimits(config.showOnJoin, config.maxRecords);
    ChatHistory::getInstance().load(getSelf().getDataDir() / "history.json");
    return true;
}

bool ChatHistoryMod::enable() {
    getSelf().getLogger().info(
        "ChatHistory enabled: showing last {} messages on join, keeping {} records.",
        config.showOnJoin,
        config.maxRecords
    );
    setupListeners();
    return true;
}

bool ChatHistoryMod::disable() {
    ChatHistory::getInstance().save();
    getSelf().getLogger().debug("Disabling...");
    return true;
}

} // namespace chat_history

LL_REGISTER_MOD(chat_history::ChatHistoryMod, chat_history::ChatHistoryMod::getInstance());
