// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear

#pragma once

#include <qtac/AlpacaDevice.h>
#include <qtac/PIC32CXPlatformConfiguration.h>

class PIC32CXDevice : public _AlpacaDevice
{
public:
    PIC32CXDevice() = default;
    ~PIC32CXDevice() override = default;

    static uint32_t updateAlpacaDevices();

    bool open() override;
    void buildMapping() override;
    Pins getPins() override;
    void quickCommand(const qtac::ByteArray& command) override;
    void setVariableValue(const qtac::String& name, const qtac::Variant& value) override;
    const qtac::ButtonEntries&   getButtons()   const override;
    const qtac::VariableEntries& getVariables() const override;
    qtac::String configModificationDate() const override;
    int          configFileVersion()      const override;

private:
    _PIC32CXPlatformConfiguration* _pic32cxPlatformConfiguration{nullptr};
};
