#include "pathUtils.h"
#include <fstream>
#include <iostream>
#include <cctype>
#include <filesystem>
#include <algorithm>

std::string MUOS_logFile = "log.txt";
std::string MUOS_configFile = "/mnt/mmc/MUOS/retroarch/retroarch.cfg";

/**
 * Extracts the save file directory and save state directory paths from a config file.
 * 
 * @return A pair of strings representing the save file directory and save state directory paths.
 */
std::pair<std::string, std::string> pathvar() {
    std::ifstream configFile(MUOS_configFile);
    std::string savefileDir, savestateDir;

    if (configFile.is_open()) {
        std::string line;
        while (std::getline(configFile, line)) {
            if (!line.empty() && line.back() == '\r')
                line.pop_back();

            size_t equals = line.find('=');
            if (equals == std::string::npos)
                continue;

            std::string key = line.substr(0, equals);
            std::string value = line.substr(equals + 1);
            key.erase(key.begin(), std::find_if(key.begin(), key.end(), [](unsigned char ch) { return !std::isspace(ch); }));
            key.erase(std::find_if(key.rbegin(), key.rend(), [](unsigned char ch) { return !std::isspace(ch); }).base(), key.end());
            value.erase(value.begin(), std::find_if(value.begin(), value.end(), [](unsigned char ch) { return !std::isspace(ch); }));
            value.erase(std::find_if(value.rbegin(), value.rend(), [](unsigned char ch) { return !std::isspace(ch) && ch != '"'; }).base(), value.end());

            if (!value.empty() && value.front() == '"')
                value.erase(value.begin());
            if (!value.empty() && value.back() == '"')
                value.pop_back();

            if (key == "savefile_directory")
                savefileDir = value;
            else if (key == "savestate_directory")
                savestateDir = value;
        }

    }

    if (savestateDir.empty())
    {
        for (const std::string &fallback : {
                 std::string("/mnt/mmc/MUOS/save/states"),
                 std::string("/mnt/sdcard/MUOS/save/states")})
        {
            std::error_code ec;
            if (std::filesystem::exists(fallback, ec) && !ec)
            {
                savestateDir = fallback;
                break;
            }
        }
    }

    return std::make_pair(savefileDir, savestateDir);
}