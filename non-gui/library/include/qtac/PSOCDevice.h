// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear

#pragma once

#include <qtac/AlpacaDevice.h>
#include <qtac/PSOCPlatformConfiguration.h>

class PSOCDevice : public _AlpacaDevice
{
public:
    PSOCDevice() = default;
    ~PSOCDevice() override = default;

    static uint32_t updateAlpacaDevices();

    bool open() override;
    void buildMapping() override;
    Pins getPins() override;
    qtac::ByteArray getHelp() override;
    void quickCommand(const qtac::ByteArray& command) override;
    void setVariableValue(const qtac::String& name, const qtac::Variant& value) override;
    const qtac::ButtonEntries&   getButtons()   const override;
    const qtac::VariableEntries& getVariables() const override;
    qtac::String configModificationDate() const override;
    int          configFileVersion()      const override;

private:
    _PSOCPlatformConfiguration* _psocPlatformConfiguration{nullptr};
    uint32_t                    _usbRevision{0};
};
