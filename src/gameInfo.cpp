
#include <iostream>
#include <fstream>
#include <filesystem>
#include <cstdlib>
#include <vector>
#include <string>
#include <algorithm>
#include <set>
#include <cctype>
#include "gameInfo.h"
#include "helpers/strHelpers.h"

using namespace std;

GameInfoData loadGameInfo(string filePath)
{
    GameInfoData game;
    std::ifstream file(filePath);
    if (!file.is_open())
    {
        std::cerr << "Error opening game info: " << filePath << std::endl;
        return game;
    }

    std::string line;
    std::getline(file, line);
    if (!line.empty() && line.back() == '\r')
    {
        line.pop_back();
    }

    // Some muOS versions store a content path on the first line.
    if (line.find("/mnt/mmc/MUOS/info/core/") == 0)
    {
        file.close();
        file.open(line);
        if (!file.is_open())
        {
            std::cerr << "Error opening game info target: " << line << std::endl;
            return game;
        }
    }
    else
    {
        file.clear();
        file.seekg(0, std::ios::beg);
    }

    std::vector<std::string> fields;
    while (std::getline(file, line))
    {
        if (!line.empty() && line.back() == '\r')
        {
            line.pop_back();
        }
        fields.push_back(std::move(line));
    }

    if (fields.size() < 7)
    {
        std::cerr << "Invalid game info (expected 7 fields): " << filePath << std::endl;
        return game;
    }

    game.name = fields[0];
    game.core = fields[1];
    game.coreName = fields[2];
    game.number = fields[3];
    game.drive = fields[4];
    game.folder = fields[5];
    game.fileName = fields[6];
    game.active = !game.name.empty() && !game.core.empty() &&
                  !game.drive.empty() && !game.fileName.empty();

    return game;
}

GameInfoData writeGameInfo(string filePath, GameInfoData game)
{
    ofstream file(filePath);
    if (file.is_open())
    {
        file << game.name << std::endl;
        file << game.core << std::endl;
        file << game.coreName << std::endl;
        file << game.number << std::endl;
        file << game.drive << std::endl;
        file << game.folder << std::endl;
        file << game.fileName << std::endl;

        // Ensure data is synced to disk immediately
        file.flush();
        file.close();
    }
    else
    {
        std::cerr << "Error opening file: " << filePath << std::endl;
    }
    return game;
}

vector<GameInfoData> loadGameListAtPath(string folderPath)
{
    vector<filesystem::directory_entry> entries;
    vector<GameInfoData> games;
    std::set<std::string> seen;

    std::error_code ec;
    if (!filesystem::exists(folderPath, ec) || ec)
    {
        return games;
    }

    for (const auto &entry : filesystem::directory_iterator(folderPath, ec))
    {
        if (!ec && entry.is_regular_file(ec) && entry.path().extension() == ".cfg")
        {
            entries.push_back(entry);
        }
        ec.clear();
    }

    std::sort(entries.begin(), entries.end(), [](const filesystem::directory_entry &a, const filesystem::directory_entry &b)
              {
                  std::error_code ecA;
                  std::error_code ecB;
                  auto timeA = filesystem::last_write_time(a, ecA);
                  auto timeB = filesystem::last_write_time(b, ecB);
                  if (ecA)
                      timeA = filesystem::file_time_type::min();
                  if (ecB)
                      timeB = filesystem::file_time_type::min();
                  return timeA > timeB;
              });

    for (const auto &entry : entries)
    {
        GameInfoData gameInfo = loadGameInfo(entry.path().string());
        if (gameInfo.active && strEndsWith(gameInfo.core, "libretro.so"))
        {
            std::string identity = gameInfo.drive + "|" + gameInfo.folder + "|" + gameInfo.fileName;
            if (seen.insert(identity).second)
                games.push_back(gameInfo);
        }
    }
    return games;
}

GameVisualData loadGameVisualData(GameInfoData game, string folderPath)
{
    GameVisualData visualData;
    visualData.active = game.active;
    visualData.filePath = "";

    std::error_code ec;
    if (folderPath.empty() || !filesystem::is_directory(folderPath, ec) || ec)
    {
        return visualData;
    }

    // Get the subdirectories in the folderPath
    vector<string> subdirectories;
    for (const auto &entry : filesystem::directory_iterator(folderPath, ec))
    {
        if (entry.is_directory())
        {
            subdirectories.push_back(entry.path());
        }
    }

    // Search for the game.name with .state.auto.png extension in the subdirectories
    for (const auto &subdirectory : subdirectories)
    {
        string searchPath = subdirectory + "/" + game.name + ".state.auto.png";
        if (filesystem::exists(searchPath))
        {
            visualData.filePath = searchPath;
            break;
        }
    }

    return visualData;
}