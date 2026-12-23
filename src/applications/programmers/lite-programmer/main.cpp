// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear

// LITEProgrammer
#include "ProgrammerCommandLine.h"

// QCommonConsole
#include "AppCore.h"
#include "FTDIDevice.h"
#include "QCommonConsole.h"
#include "Range.h"

// c++
#include <iostream>

using namespace  std;

void listDevices()
{
	AlpacaDevices alpacaDevices;

	_AlpacaDevice::getAlpacaDevices(alpacaDevices, eFTDI);

	AlpacaDevices ft2232hDevices;
	_AlpacaDevice::getAlpacaDevices(ft2232hDevices, eFT2232H);
	alpacaDevices.append(ft2232hDevices);

	auto deviceCount = alpacaDevices.count();
	if (deviceCount > 0)
	{
		cout << "Devices" << endl;
		for (auto index : range(deviceCount))
		{
			auto alpacaDevice = alpacaDevices.at(index);

			cout << "   Device:" << alpacaDevice->portName().data() <<
				 " GUID:" << alpacaDevice->uuid().toLatin1().data() <<
				 " Platform ID:" << QByteArray::number(alpacaDevice->platformID()).data() << endl;
		}
	}
	else
	{
		cout << "No devices found." << endl;
	}

	cout << endl;
}

void listPlatforms()
{
	PlatformContainer::initialize();
	PlatformIDList platformIDs = PlatformContainer::getDebugBoardsOfType(eFTDI);
	platformIDs.append(PlatformContainer::getDebugBoardsOfType(eFT2232H));

	cout << "Platforms" << endl;
	for (const auto& platformID: platformIDs)
	{
		cout << "   Platform: " << platformID->_description.toLatin1().data() << " ID: " << QString::number(platformID->_platformID).toLatin1().data() << endl;
	}

	cout << endl;
}

bool programDevice
(
	ProgrammerCommandLine& commandLine
)
{
	bool result{false};

	QByteArray serialNumber = commandLine.serialNumber().toLower();
	PlatformID platformID = commandLine.platformID();
	if (serialNumber.isEmpty() == false)
	{
		if (platformID != 0)
		{
			AlpacaDevices alpacaDevices;
			
			PlatformContainer::initialize();
			DebugBoardType boardType = PlatformContainer::getDebugBoardType(platformID);

			_AlpacaDevice::getAlpacaDevices(alpacaDevices, boardType);

			auto deviceCount = alpacaDevices.count();
			if (deviceCount > 0)
			{
				bool programmingError{false};

				for (auto index : range(deviceCount))
				{
					auto alpacaDevice = alpacaDevices.at(index);

					if (alpacaDevice->serialNumber().toLower() == serialNumber.toLower())
					{
						QByteArray errorMessage;

						result = FTDIDevice::programDevice(alpacaDevice, platformID, errorMessage);
						if (result == false)
						{
							cout << QString("FTDIDevice::programDevice failed " + errorMessage).toLatin1().data() << endl;
							programmingError = true;
						}
						else
							result = true;

						break;
					}
				}

				if (result == false && programmingError == false)
					cout << QString("Serial Number %1 not found").arg(serialNumber.data()).toLatin1().data() << endl;
			}
			else
			{
				cout << "No FTDI devices found." << endl;
			}
		}
		else
		{
			cout << "Platform ID required when programming the device" << endl;
		}
	}
	else
	{
		cout << "Serial Number required when programming the device" << endl;
	}

	return result;
}

int main(int argc, char *argv[])
{
	QCoreApplication a(argc, argv);

	a.setApplicationName(kAppName);
	a.setApplicationVersion("1.1");

	AppCore* appCore = AppCore::getAppCore();
	PreferencesBase preferencesBase;

	preferencesBase.setAppName(kAppName.toLatin1(), "1.1");
	appCore->setPreferences(&preferencesBase);

	InitializeQCommonConsole();
	ProgrammerCommandLine parser(a.arguments());

	int exitCode{0};

	if (parser.helpRequested() == false)
	{
		bool earlyReturn{false}; // if the user asks for information items, don't program the device

		if (parser.versionRequested())
		{
			std::cout << "Version: " << parser.version().data() << endl;
			earlyReturn = true;
		}

		_AlpacaDevice::updateAlpacaDevices();

		if (parser.listSet())
		{
			listDevices();
			earlyReturn = true;
		}

		if (parser.listPlatformSet())
		{
			listPlatforms();
			earlyReturn = true;
		}

		if (earlyReturn == false)
		{
			if (parser.programSet())
			{
				if (programDevice(parser) == false)
				{
					exitCode = 1;
				}
			}
		}
	}
	else
	{
		QString helpText = parser.helpText();
		std::cout << helpText.toLatin1().data();
	}

	return exitCode;
}
