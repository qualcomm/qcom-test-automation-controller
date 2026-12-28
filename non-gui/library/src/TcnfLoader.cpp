// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear

#include <qtac/TcnfLoader.h>
#include <qtac/json_util.h>

#include <fstream>
#include <sstream>

// -----------------------------------------------------------------------

static bool openAndParse(const std::string& path, json_t& out)
{
    if (path.empty()) return false;
    std::ifstream file(path);
    if (!file.is_open()) return false;
    std::string contents((std::istreambuf_iterator<char>(file)),
                          std::istreambuf_iterator<char>());
    out = json_t::parse(contents);
    return !out.isNull();
}

static std::string readTextFile(const std::string& path)
{
    std::ifstream f(path);
    if (!f.is_open()) return {};
    std::ostringstream ss;
    ss << f.rdbuf();
    return ss.str();
}

// Derive the directory component from a file path (includes trailing slash).
static std::string dirOf(const std::string& path)
{
    auto pos = path.find_last_of("/\\");
    return (pos == std::string::npos) ? std::string() : path.substr(0, pos + 1);
}

bool TcnfLoader::readMetadata(const std::string& path, TcnfMetadata& metadata,
                              std::string& errorMessage)
{
    json_t configuration;
    if (!openAndParse(path, configuration) || !configuration.isObject())
    {
        errorMessage = "Configuration override is not a valid TAC configuration file: " + path;
        return false;
    }

    qtac::JsonObject object = configuration.asObject();
    if (!object.contains("platform_id") || !object.at("platform_id").isInt()
        || !object.contains("platform_type") || !object.at("platform_type").isString())
    {
        errorMessage = "Configuration override must contain platform_id and platform_type: " + path;
        return false;
    }

    const int platformID = qtac::json_util::toInt(object.at("platform_id"));
    const DebugBoardType boardType = debugBoardTypeFromString(
        qtac::String(qtac::json_util::toString(object.at("platform_type"))));
    if (platformID <= 0 || boardType == eUnknownDebugBoard)
    {
        errorMessage = "Configuration override contains an invalid platform ID or type: " + path;
        return false;
    }

    metadata.platformID = static_cast<PlatformID>(platformID);
    metadata.boardType = boardType;
    errorMessage.clear();
    return true;
}

bool TcnfLoader::loadPSOC(const std::string& path, _PSOCPlatformConfiguration* cfg)
{
    if (!cfg) return false;
    json_t j;
    if (!openAndParse(path, j)) return false;
    if (!cfg->read(j)) return false;

    if (cfg->getScript().isEmpty())
    {
        std::string defaultScriptPath = dirOf(path) + "DefaultScript.txt";
        std::string text = readTextFile(defaultScriptPath);
        if (!text.empty())
            cfg->loadDefaultScript(qtac::String(text));
    }

    return true;
}

bool TcnfLoader::loadFTDI(const std::string& path, _FTDIPlatformConfiguration* cfg)
{
    if (!cfg) return false;
    json_t j;
    if (!openAndParse(path, j)) return false;
    if (!cfg->read(j)) return false;

    // If the tcnf defined no script, load the sibling DefaultScript.txt so that
    // the default Quick Settings buttons (powerOn, bootToEDL, etc.) are functional.
    if (cfg->getScript().isEmpty())
    {
        std::string defaultScriptPath = dirOf(path) + "DefaultScript.txt";
        std::string text = readTextFile(defaultScriptPath);
        if (!text.empty())
            cfg->loadDefaultScript(qtac::String(text));
    }

    return true;
}

bool TcnfLoader::loadPIC32CX(const std::string& path, _PIC32CXPlatformConfiguration* cfg)
{
    if (!cfg) return false;
    json_t j;
    if (!openAndParse(path, j)) return false;
    if (!cfg->read(j)) return false;

    if (cfg->getScript().isEmpty())
    {
        std::string dir = dirOf(path);
        std::string text = readTextFile(dir + "DefaultPIC32CXScript.txt");
        if (text.empty())
            text = readTextFile(dir + "DefaultScript.txt");
        if (!text.empty())
            cfg->loadDefaultScript(qtac::String(text));
    }

    return true;
}
