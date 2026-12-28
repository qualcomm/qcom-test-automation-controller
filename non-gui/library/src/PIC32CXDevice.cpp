// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear

#include <qtac/PIC32CXDevice.h>
#include <qtac/TACPIC32CXDriveThread.h>
#include <qtac/SerialPortInfo.h>
#include <qtac/StringUtilities.h>
#include <qtac/PlatformID.h>
#include <qtac/TcnfLoader.h>

#include <chrono>
#include <sstream>
#include <thread>

using qtac::SerialPortInfo;
using qtac::SerialPortInfos;
using qtac::TACPIC32CXDriveThread;

// PIC32CX VID/PID (from qcommon-console/PIC32CXSerialTableModel)
static constexpr uint16_t kPIC32CXVid{0x04D8}, kPIC32CXPid{0x000A};

static const qtac::ByteArray kPIC32CXDefaultDescription{"ALPACA PIC32CX Debug Board"};

static constexpr int kMaxOpenIterations{60};
static constexpr int kOpenPollMs{300};
static constexpr int kOpenInitMs{100};
static constexpr unsigned int kOpenThreadDelay{300};

uint32_t PIC32CXDevice::updateAlpacaDevices()
{
    std::lock_guard<std::recursive_mutex> lock(_mutex);
    for (auto& dev : _alpacaDevices)
        if (dev->debugBoardType() == ePIC32CXAuto)
            dev->setActive(false);

    SerialPortInfos ports = SerialPortInfo::availablePorts();
    for (const auto& info : ports)
    {
        if (!info.matchesVidPid(kPIC32CXVid, kPIC32CXPid))
            continue;

        qtac::ByteArray portName     = info.portName().toLatin1();
        qtac::ByteArray serialNumber = info.serialNumber().toLatin1();
        HashType hash                = arrayHash(portName);

        AlpacaDevice existing = findAlpacaDevice(hash);
        if (!existing)
        {
            auto* dev = new PIC32CXDevice;
            dev->_portName     = portName;
            dev->_hash         = hash;
            dev->_active       = true;
            dev->_boardType    = ePIC32CXAuto;
            dev->_platformID   = ALPACA_PIC32CX_ID;
            dev->_description  = kPIC32CXDefaultDescription;
            dev->_serialNumber = serialNumber;

            // Use the portion of the serial number before "XX" as a USB
            // descriptor for platform identification (mirrors the Qt original).
            qtac::String serialStr = info.serialNumber();
            int xxIdx = serialStr.indexOf("XX");
            if (xxIdx > 0)
            {
                dev->_usbDescriptor = serialStr.left(xxIdx).toLatin1();
                PlatformID detectedPlatformId = PlatformContainer::fromUSBDescriptor(dev->_usbDescriptor);
                if (detectedPlatformId != MICRO_EPM_BOARD_ID_UNKNOWN)
                    dev->_platformID = detectedPlatformId;
            }

            _alpacaDevices.append(AlpacaDevice(dev));
        }
        else
        {
            existing->setActive(true);
        }
    }

    return static_cast<uint32_t>(_alpacaDevices.size());
}

bool PIC32CXDevice::open()
{
    bool result{false};

    if (_serialDriveThread == nullptr)
    {
        TACPIC32CXDriveThread* thread = new TACPIC32CXDriveThread(_hash);
        _serialDriveThread = thread;
        thread->setThreadDelay(kOpenThreadDelay);

        _serialDriveThread->start();

        std::this_thread::sleep_for(std::chrono::milliseconds(kOpenInitMs));

        for (int i = 0; i < kMaxOpenIterations; ++i)
        {
            if (_serialDriveThread->weAreRunning()) { result = true; break; }
            std::this_thread::sleep_for(std::chrono::milliseconds(kOpenPollMs));
        }
    }
    else
    {
        result = _serialDriveThread->weAreRunning();
    }

    if (result)
    {
        _pic32cxPlatformConfiguration = new _PIC32CXPlatformConfiguration;

        // Load .tcnf override if a config path is registered for this platform
        if (_platformID != MICRO_EPM_BOARD_ID_UNKNOWN)
        {
            PlatformContainer::initialize();
            auto entries = PlatformContainer::getEntries();
            bool entryFound = false;
            for (const auto& entry : entries)
            {
                if (entry && entry->_platformID == _platformID)
                {
                    entryFound = true;
                    qtac::String configurationPath = PlatformContainer::configurationPath(_platformID);
                    if (!configurationPath.isEmpty())
                        TcnfLoader::loadPIC32CX(configurationPath.toStdString(), _pic32cxPlatformConfiguration);
                    break;
                }
            }
            if (!entryFound)
            {
                std::ostringstream oss;
                oss << "PIC32CXDevice::open(): no configuration found for platform "
                    << static_cast<int>(_platformID)
                    << ". Check that the board configuration files are installed.";
                if (_serialDriveThread && _serialDriveThread->onLogLine)
                    _serialDriveThread->onLogLine(qtac::ByteArray(oss.str().c_str()));
            }
        }

        _serialDriveThread->onPinStateChanged.connect([this](uint64_t pin, bool state) {
            this->on_pinStateChanged(pin, state);
        });

        buildMapping();
    }

    TACPIC32CXDriveThread* thread = static_cast<TACPIC32CXDriveThread*>(_serialDriveThread);
    _macAddress  = _serialDriveThread->macAddress();
    _chipVersion = thread->chipVersion();
    thread->setThreadDelay(0);

    return result;
}

void PIC32CXDevice::buildMapping()
{
    if (!_commands.isEmpty() || _pic32cxPlatformConfiguration == nullptr)
        return;

    Pins pins = _pic32cxPlatformConfiguration->getPins();
    for (const auto& pin : pins)
    {
        TACCommand tacCommand;
        tacCommand._pin       = pin._pin;
        tacCommand._command   = pin._pinCommand;
        tacCommand._helpText  = pin._pinTooltip;
        tacCommand._tabName   = pin._tabName.toLatin1();
        tacCommand._groupName = CommandGroup::toString(pin._commandGroup).toLatin1();

        qtac::ByteArray cellLocation =
            qtac::ByteArray::number(pin._cellLocation.x()) + ","
            + qtac::ByteArray::number(pin._cellLocation.y());
        tacCommand._cellLocation = cellLocation;

        _commands[tacCommand._command] = tacCommand;
        _commandList.append(tacCommand);
    }
}

Pins PIC32CXDevice::getPins()
{
    if (_pic32cxPlatformConfiguration == nullptr)
        return {};
    return _pic32cxPlatformConfiguration->getPins();
}

void PIC32CXDevice::quickCommand(const qtac::ByteArray& command)
{
    qtac::TACDriveThread* dt = _driveThread ? _driveThread : _serialDriveThread;
    if (_pic32cxPlatformConfiguration == nullptr || dt == nullptr) return;
    const qtac::AlpacaScript& script = _pic32cxPlatformConfiguration->getScript();
    if (!script.hasCommand(command)) return;
    qtac::CommandEntries entries = script.getCommandEntries(command);
    entries = qtac::AlpacaScript::replaceTokens(_pic32cxPlatformConfiguration->getVariables(), entries);

    uint32_t scriptDelayMs = 0;
    for (const auto& entry : entries)
        if (entry->_commandAction == qtac::_CommandEntry::eDelay)
            scriptDelayMs += entry->_arguement.toUInt();

    dt->setWaitForCompletion();
    dt->sendCommandSequence(entries);
    (void)dt->waitForCompletion(scriptDelayMs);
}

void PIC32CXDevice::setVariableValue(const qtac::String& name, const qtac::Variant& value)
{
    if (_pic32cxPlatformConfiguration != nullptr)
        _pic32cxPlatformConfiguration->setVariableValue(name, value);
}

const qtac::ButtonEntries& PIC32CXDevice::getButtons() const
{
    static qtac::ButtonEntries empty;
    if (_pic32cxPlatformConfiguration == nullptr) return empty;
    return _pic32cxPlatformConfiguration->getButtons();
}

const qtac::VariableEntries& PIC32CXDevice::getVariables() const
{
    static qtac::VariableEntries empty;
    if (_pic32cxPlatformConfiguration == nullptr) return empty;
    return _pic32cxPlatformConfiguration->getVariables();
}

qtac::String PIC32CXDevice::configModificationDate() const
{
    if (_pic32cxPlatformConfiguration == nullptr) return {};
    return _pic32cxPlatformConfiguration->modificationDate();
}

int PIC32CXDevice::configFileVersion() const
{
    if (_pic32cxPlatformConfiguration == nullptr) return 0;
    return _pic32cxPlatformConfiguration->fileVersion();
}
