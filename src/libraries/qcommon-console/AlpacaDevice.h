// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear

#ifndef TACDEVICE_H
#define TACDEVICE_H

#include "QCommonConsoleGlobal.h"

// libTAC
#include "DebugBoardType.h"
#include "PlatformConfiguration.h"
#include "TACCommand.h"
#include "private/TACDriveThread.h"

// QCommon
#include "AlpacaScript.h"
#include "PlatformID.h"
#include "StringUtilities.h"

// Qt
#include <QList>
#include <QMutex>
#include <QSharedPointer>

const QByteArray kMACNotSupported{"Not supported"};

class _AlpacaDevice;

typedef QSharedPointer<_AlpacaDevice> AlpacaDevice;
typedef QList<AlpacaDevice> AlpacaDevices;

class QCOMMONCONSOLE_EXPORT _AlpacaDevice:
	public QObject
{
Q_OBJECT

public:
	_AlpacaDevice() = default;
	virtual ~_AlpacaDevice();

	static void getAlpacaDevices(AlpacaDevices& alpacaDevices, DebugBoardType debugBoardTypeFilter = eUnknownDebugBoard);
	static quint32 updateAlpacaDevices();

	static AlpacaDevice findAlpacaDevice(HashType hash);
	static AlpacaDevice findAlpacaDevice(const QByteArray& portName);
	static AlpacaDevice findAlpacaDeviceBySerialNumber(const QByteArray& serialNumber, bool usePartial = true);
	static AlpacaDevice findAlpacaDeviceByDescription(const QByteArray& description, bool usePartial = true);
	static AlpacaDevice findAlpacaDeviceByUSBDescriptor(const QByteArray& descriptor, bool usePartial = true);

	QByteArray getLastError();

	virtual bool open() = 0;
	bool isOpen();
	void close();

	// Compatibility with the UI from develop (TACFrame/TACWindow). This branch
	// has no command-depth tracking or deferred close: close() always closes
	// immediately, so both of these are always false.
	bool commandInProgress() const
	{
		return false;
	}

	bool closePending() const
	{
		return false;
	}

	virtual void buildMapping() = 0;
	void buildQuickSettings();

	quint32 commandCount();
	TACCommand commandEntry(quint32 commandIndex);
	TACCommands commandList();

	quint32 quickCommandCount();
	QByteArray getQuickCommand(quint32 index);

	quint32 scriptVariableCount();
	QByteArray getScriptVariable(const quint32 index);
	bool updateScriptVariableValue(const QByteArray& scriptVariable, const QByteArray& value);

	bool getCommandState(const QByteArray& command);
	bool sendCommand(const QByteArray& command, bool state);

	bool quickCommand(const QByteArray& command);

	bool isCommandQueueClear();

	QByteArray getHelp();

	virtual void setPinState(PinID pin, bool state);
	virtual void setAddressPinState(const QString& i2cAddress, quint16 pin, bool state);

	void setWaitForCompletion();

	bool active();

	HashType hash();

	QByteArray portName() const;
	void setPortName(const QByteArray& portName);

	// properties
	DebugBoardType debugBoardType();
	QString debugBoardTypeString();
	QString hardwareVersionString();
	QString firmwareVersion();

	uint majorVersion();
	QString chipVersion();
	uint minorVersion();
	uint revisionVersion();

	QByteArray description();
	QByteArray usbDescriptor();
	QByteArray serialNumber();
	PlatformID platformID();
	QByteArray macAddress();
	PlatformConfiguration platformConfiguration();

	void externalPowerControl(bool state);

	QByteArray name() const;
	void setName(const QByteArray& newName);

	QSize windowDimension();

	QString description() const;
	void setDescription(const QString& description);

	QString serialNumber() const;
	void setSerialNumber(QString serialNumber);

	QString uuid();

	int getResetCount();
	void clearResetCount();

	void i2CReadRegister(quint32 addr, quint32 reg);
	void i2CWriteRegister(quint32 addr, quint32 reg, quint32 data);

	void setActive(bool active = true)
	{
		_active = active;
	}

signals:
	void pinStateChanged(/*PinID*/ quint64 pin, bool state);
	void progress(const quint8 value=10, NotificationLevel level=eInfoNotification);
	void errorEvent(const QByteArray& message);

	// Declared for the UI from develop; not emitted on this branch (see
	// commandInProgress()/closePending() above).
	void commandBusyChanged(bool busy);
	void deferredCloseDone();
	void quickCommandStarted(quint32 scriptDelayMs);

public slots:
	void on_pinStateChanged(/*PinID*/ quint64 pin, bool state);
	void onDeviceDisconnect();

protected:
	static QMutex				_mutex;
	static AlpacaDevices		_alpacaDevices;

	bool						_active{false};
	HashType					_hash{0};
	DebugBoardType				_boardType{eUnknownDebugBoard};
	QByteArray					_portName;
	QByteArray					_description;
	QByteArray					_usbDescriptor;
	QByteArray                  _macAddress{kMACNotSupported};
	QByteArray					_serialNumber;
	uint						_chipVersion{0};
	PlatformID					_platformID{MICRO_EPM_BOARD_ID_UNKNOWN};
	QByteArray					_helpText;
	TACDriveThread*				_driveThread{Q_NULLPTR};

	PlatformConfiguration		_platformConfiguration;
	TACCommandMap				_commands;
	TACCommands					_commandList;
	QList<QByteArray>			_quickCommandList;
	AlpacaScript				_alpacaScript;
	QByteArray                  _lastError;
};

#endif // TACDEVICE_H
