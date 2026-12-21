// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear

#include <qtac/TACPSOCLegacyCommands.h>

#include <cstdlib>
#include <sstream>
#include <string>

// ---------------------------------------------------------------------------
// PSoC firmware version threshold below which legacy pin commands are needed.
// Firmware with minor < kLegacyFirmwareMinorThreshold uses the older encoding.
// ---------------------------------------------------------------------------
static constexpr unsigned int kLegacyFirmwareMinorThreshold = 15;

// ---------------------------------------------------------------------------

PSOCLegacyCommands::PSOCLegacyCommands()
{
    // Read the TAC_PSOC_LEGACY_COMMANDS environment variable to override mode.
    const char* envVar = std::getenv("TAC_PSOC_LEGACY_COMMANDS");
    if (envVar)
    {
        std::string val(envVar);
        if (val == "on")
            _mode = Mode::On;
        else if (val == "off")
            _mode = Mode::Off;
        // else "auto" (default)
    }
}

PSOCLegacyCommands::~PSOCLegacyCommands() = default;

void PSOCLegacyCommands::configure(unsigned int major, unsigned int chip,
                                    unsigned int minor, unsigned int revision,
                                    const qtac::String& portName)
{
    std::lock_guard<std::mutex> lock(_mutex);
    _major      = major;
    _chip       = chip;
    _minor      = minor;
    _revision   = revision;
    _portName   = portName;
    _configured = true;
    _rejectedPins.clear();
}

bool PSOCLegacyCommands::firmwarePredatesPin(uint64_t /*pin*/) const
{
    // Current heuristic: firmware with minor < threshold uses legacy encoding.
    return _configured && (_minor < kLegacyFirmwareMinorThreshold);
}

bool PSOCLegacyCommands::shouldUseLegacy(uint64_t pin) const
{
    if (_mode == Mode::Off)
        return false;
    if (_mode == Mode::On)
        return true;
    // Auto: use legacy if firmware predates pin or pin was previously rejected.
    return firmwarePredatesPin(pin) || (_rejectedPins.count(pin) > 0);
}

qtac::ByteArray PSOCLegacyCommands::buildLegacyCommand(bool state, uint64_t pin) const
{
    // Legacy PSoC command format: "setpin <pin> <on|off>\r"
    std::ostringstream oss;
    oss << "setpin " << pin << " " << (state ? "on" : "off") << "\r";
    return qtac::ByteArray(oss.str().c_str());
}

qtac::ByteArray PSOCLegacyCommands::translate(bool state, uint64_t pin) const
{
    if (!compiledIn())
        return qtac::ByteArray();

    std::lock_guard<std::mutex> lock(_mutex);
    if (!shouldUseLegacy(pin))
        return qtac::ByteArray();

    return buildLegacyCommand(state, pin);
}

void PSOCLegacyCommands::onCommandRejected(const qtac::ByteArray& echoedCommand)
{
    if (!compiledIn() || _mode == Mode::Off)
        return;

    // The echoed command is the "pin <on|off> <pinid>" string the firmware
    // echoed back.  Extract the pin ID from the third whitespace-separated token.
    const std::string s = echoedCommand.toStdString();
    std::istringstream iss(s);
    std::string tok;
    int tokenIndex = 0;
    while (iss >> tok)
    {
        if (tokenIndex == 2)
        {
            try
            {
                uint64_t pin = static_cast<uint64_t>(std::stoull(tok));
                std::lock_guard<std::mutex> lock(_mutex);
                _rejectedPins.insert(pin);
            }
            catch (...) {}
            break;
        }
        ++tokenIndex;
    }
}

void PSOCLegacyCommands::activate(bool active)
{
    std::lock_guard<std::mutex> lock(_mutex);
    if (_mode != Mode::Off)
        _mode = active ? Mode::On : Mode::Auto;
}

PSOCLegacyCommands::Mode PSOCLegacyCommands::mode() const
{
    std::lock_guard<std::mutex> lock(_mutex);
    return _mode;
}

// static
bool PSOCLegacyCommands::compiledIn()
{
#if defined(QTAC_PSOC_LEGACY_COMMANDS)
    return QTAC_PSOC_LEGACY_COMMANDS;
#else
    return true; // default: compiled in
#endif
}
