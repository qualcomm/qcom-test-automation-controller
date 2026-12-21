// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear

// Qt-free port of PSOCLegacyCommands from qcommon-console.
// Handles translation of pin commands for older PSoC firmware versions
// that predate certain pin IDs.

#pragma once

#include <qtac/ByteArray.h>
#include <qtac/String.h>

#include <mutex>
#include <unordered_map>
#include <unordered_set>
#include <cstdint>

// ---------------------------------------------------------------------------
// PSOCLegacyCommands
//
// Some older PSoC firmware revisions do not recognise certain pin IDs or
// use a different command encoding for them.  This class:
//   - Is configured once after the firmware version string is parsed.
//   - Translates "pin <state> <id>" commands to a legacy form when needed.
//   - Tracks pins rejected by the firmware and suppresses their retransmission.
//   - Can be put in "auto" mode (detect from rejected commands), "on" (always
//     use legacy), or "off" (never use legacy, compile-time disable).
// ---------------------------------------------------------------------------
class PSOCLegacyCommands
{
public:
    enum class Mode { Auto, On, Off };

    PSOCLegacyCommands();
    ~PSOCLegacyCommands();

    PSOCLegacyCommands(const PSOCLegacyCommands&)            = delete;
    PSOCLegacyCommands& operator=(const PSOCLegacyCommands&) = delete;

    // Called after the firmware version string is parsed.
    // major/chip/minor/revision are the four fields of "a.b.c.d".
    void configure(unsigned int major, unsigned int chip,
                   unsigned int minor, unsigned int revision,
                   const qtac::String& portName);

    // Returns a non-empty legacy command string if the given pin/state needs
    // legacy translation; returns an empty ByteArray otherwise.
    qtac::ByteArray translate(bool state, uint64_t pin) const;

    // Called when the firmware rejects a command with "CMD: Command not recognized."
    // The echoed command text (the line the firmware echoed back before the error)
    // is passed so the pin ID can be extracted and remembered.
    void onCommandRejected(const qtac::ByteArray& echoedCommand);

    // Activate / deactivate legacy mode at runtime.
    void activate(bool active);
    Mode mode() const;

    // Returns false if legacy support was compiled out via QTAC_PSOC_LEGACY_COMMANDS=OFF.
    static bool compiledIn();

    // Returns true if the configured firmware predates the given pin ID.
    bool firmwarePredatesPin(uint64_t pin) const;

private:
    Mode         _mode{Mode::Auto};
    unsigned int _major{0};
    unsigned int _chip{0};
    unsigned int _minor{0};
    unsigned int _revision{0};
    qtac::String _portName;
    bool         _configured{false};

    mutable std::mutex _mutex;

    // Pins that the firmware has rejected (only in Auto mode).
    std::unordered_set<uint64_t> _rejectedPins;

    // Internal helpers
    qtac::ByteArray buildLegacyCommand(bool state, uint64_t pin) const;
    bool            shouldUseLegacy(uint64_t pin) const;
};
