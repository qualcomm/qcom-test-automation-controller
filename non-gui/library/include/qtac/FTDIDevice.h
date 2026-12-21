// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause

// Author: Michael Simpson

#ifndef QTAC_FTDIDEVICE_H
#define QTAC_FTDIDEVICE_H

#include <qtac/AlpacaDevice.h>
#include <qtac/FTDIPlatformConfiguration.h>

class FTDIDevice : public _AlpacaDevice
{
public:
	FTDIDevice() = default;
	virtual ~FTDIDevice() { delete _ftdiPlatformConfiguration; }

	static bool programDevice(AlpacaDevice alpacaDevice,
	                          PlatformID platformID,
	                          qtac::ByteArray& errorMessage);

	static uint32_t updateAlpacaDevices();

	virtual bool open() override;

	void buildCommandList();
	virtual void buildMapping() override;
	virtual Pins getPins() override;
	virtual qtac::StringList getTabs() const override;
	virtual void quickCommand(const qtac::ByteArray& command) override;
	virtual void setVariableValue(const qtac::String& name, const qtac::Variant& value) override;
	virtual const qtac::ButtonEntries&   getButtons()             const override;
	virtual const qtac::VariableEntries& getVariables()           const override;
	qtac::String configModificationDate() const override;
	int          configFileVersion()      const override;

private:
	_FTDIPlatformConfiguration* _ftdiPlatformConfiguration{nullptr};
};

#endif // QTAC_FTDIDEVICE_H
