#ifndef TACFRAME_H
#define TACFRAME_H

// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear

#include "UIGlobalLib.h"

namespace Ui {
	class TACFrameClass;
}

#include "PlatformConfiguration.h"

// QCommon
#include "Button.h"
#include "PinLED.h"
#include "AlpacaDevice.h"

// Qt
#include <QGroupBox>
#include <QWidget>

class UILIB_EXPORT TACFrame :
	public QWidget
{
Q_OBJECT

public:
	TACFrame(QWidget* parent = Q_NULLPTR);
	~TACFrame();

	// use for open device setup; a null device clears the frame (see clearDevice())
	void setDevice(AlpacaDevice alpacaDevice);

	// Returns the frame to the state it has before any device is connected:
	// device signals disconnected, configuration-built tabs and widgets removed,
	// Device Info cleared and the Quick Tips shown again.
	void clearDevice();

	// use for static, non connected setup
	void setPlatformConfiguration(PlatformConfiguration platformConfiguration);
	void reset();

	void shutDown();

	QString name();
	void setName(const QString& newName);
	
	QString portName();

signals:
	void consoleMessagesReady(const QList<QByteArray>& consoleMessages);
	void startNotification(const QString& message, NotificationLevel level);

public slots:
	void onPinTriggered(PinID pin, bool state);
	void onPinResponse(/*PinID*/ quint64 pin, bool state);

	void onI2CPinTriggered(HashType hash, bool state);

	void onCommandTriggered(const QString& command);

	void onVariableValueUpdated(ScriptVariable scriptVariable);

private slots:
	void on__tabs_tabBarClicked(int index);
	void on__getResetCountButton_clicked();
	void on__clearResetCountButton_clicked();
	void on__renameButton_clicked();

private:
	// Locks the controls that would issue another device command while one is
	// running (its wait loop keeps the UI live). Disconnect stays available.
	void onCommandBusyChanged(bool busy);

	void clearConfigurationWidgets();
	void clearDeviceInfo();
	void updateRenameButton();
	void setupUITabs();
	void setupUIPins();
	void setupUII2CPins();
	void setupUIQuickSettings();
	void setupUIVariables();
	void cleanupEmptyGroupBoxes();

	void populateVariables(const ScriptVariable &variable);
	void populatePinLEDs(const Pins& pins, const QString& tabName);
	void populateI2CPinLEDs(const Pins& pins, const QString& tabName);
	void populateQuickSettingsButtons(const ButtonList& buttons, const QString& tabName);

	QWidget* getTabWidget(const QString& tabName);

	Ui::TACFrameClass*			_ui{Q_NULLPTR};
	PinMap						_pinMap;
	PinMap						_i2cPinMap;
	AlpacaDevice				_alpacaDevice;
	PlatformConfiguration		_platformConfiguration;
};

#endif // TACFRAME_H
