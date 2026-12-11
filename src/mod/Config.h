#pragma once

namespace chat_history {

struct Config {
    int version    = 1;
    int showOnJoin = 20;
    int maxRecords = 100;
};

} // namespace chat_history
