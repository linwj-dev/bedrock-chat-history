#include "mod/ChatHistoryMod.h"

#include "mod/ChatHistory.h"
#include "mod/Config.h"

#include "ll/api/Config.h"
#include "ll/api/data/CancellableCallback.h"
#include "ll/api/event/EventBus.h"
#include "ll/api/event/ListenerBase.h"
#include "ll/api/event/player/PlayerChatEvent.h"
#include "ll/api/event/player/PlayerJoinEvent.h"
#include "ll/api/mod/RegisterHelper.h"
#include "ll/api/service/Bedrock.h"
#include "ll/api/thread/ServerThreadExecutor.h"

#include "mc/platform/UUID.h"
#include "mc/world/actor/player/Player.h"
#include "mc/world/level/Level.h"

#include <chrono>
#include <ctime>
#include <format>
#include <memory>
#include <unordered_map>

namespace chat_history {

namespace {
Config config;

constexpr auto replayDelay = std::chrono::seconds(2);

std::unordered_map<mce::UUID, std::shared_ptr<ll::data::CancellableCallback>> pendingReplays;

void replayHistory(mce::UUID uuid, std::vector<ChatRecord> const& records) {
    pendingReplays.erase(uuid);

    auto level = ll::service::getLevel();
    if (!level) {
        return;
    }
    auto* player = level->getPlayer(uuid);
    if (!player) {
        return;
    }

    for (auto const& record : records) {
        player->sendMessage(std::format("§7{}: {}", record.player, record.message));
    }
    ChatHistoryMod::getInstance().getSelf().getLogger().debug(
        "Replayed {} messages to {}",
        records.size(),
        player->getRealName()
    );
}

void setupListeners() {
    using namespace ll::event;
    auto& bus = EventBus::getInstance();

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

    bus.emplaceListener<PlayerJoinEvent>([](PlayerJoinEvent& event) {
        auto uuid = event.self().getUuid();
        if (auto it = pendingReplays.find(uuid); it != pendingReplays.end()) {
            it->second->cancel();
            pendingReplays.erase(it);
        }
        auto records = ChatHistory::getInstance().recent();
        auto callback = ll::thread::ServerThreadExecutor::getDefault().executeAfter(
            [uuid, records = std::move(records)] { replayHistory(uuid, records); },
            replayDelay
        );
        if (callback) {
            pendingReplays.emplace(uuid, std::move(callback));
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

    for (auto& [uuid, callback] : pendingReplays) {
        callback->cancel();
    }
    pendingReplays.clear();
    ChatHistory::getInstance().save();
    getSelf().getLogger().debug("Disabling...");
    return true;
}

} // namespace chat_history

LL_REGISTER_MOD(chat_history::ChatHistoryMod, chat_history::ChatHistoryMod::getInstance());
