#pragma once

#include "app/AppConfig.hpp"

#include <string>

namespace phonebook::app {

class ConfigLoader {
public:
    static AppConfig loadFromFile(const std::string& path);
    static AppConfig applyCliArgs(AppConfig config, int argc, char* argv[]);
    static AppConfig resolveConfig(int argc, char* argv[],
                                   const std::string& defaultConfigPath = "config/config.json");
    static bool hasHelpFlag(int argc, char* argv[]);
};

}
