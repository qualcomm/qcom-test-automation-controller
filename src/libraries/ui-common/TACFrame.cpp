// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear

#include "TACFrame.h"

#include "ui_TACFrame.h"

#include "CommandButton.h"
#include "PSOCPlatformConfiguration.h"
#include "ScriptVariable.h"
#include "UserWidget.h"
#include "VariableInput.h"

// QCommon
#include "AppCore.h"
#include "Range.h"
#include "TACException.h"

// TAC

// QT
#include <QDir>
#include <QFileInfoList>
#include <QGroupBox>
#include <QInputDialog>
#include <QList>
#include <QMenu>
#include <QMenuBar>
#include <QMessageBox>
#include <QPair>
#include <QProcess>
#include <QScrollBar>

const QString kButtonsGroupBoxName(QStringLiteral("_buttonsGroupBox"));
const QString kConnectionsGroupBoxName(QStringLiteral("_connectionsGroupBox"));
const QString kSwitchesGroupBoxName(QStringLiteral("_switchesGroupBox"));
const QString kQuickSettingsGroupBoxName(QStringLiteral("_quickSettingsGroupBox"));
const QString kVariablesGroupBoxName(QStringLiteral("_variablesGroupBox"));

TACFrame::TACFrame
(
	QWidget* parent
) :
	QWidget(parent),
	_ui(new Ui::TACFrameClass)
{
	_ui->setupUi(this);

	// Reset count is only meaningful once a device that supports it is
	// connected; setPlatformConfiguration() decides whether to show it.
	_ui->_resetFrame->setVisible(false);

	QGridLayout* gridLayout;

	gridLayout = new QGridLayout(_ui->_connectionsGroupBox);
	gridLayout->setObjectName(QString::fromUtf8("ConnectionsLayout"));

	gridLayout = new QGridLayout(_ui->_buttonsGroupBox);
	gridLayout->setObjectName(QString::fromUtf8("ButtonsLayout"));

	gridLayout = new QGridLayout(_ui->_switchesGroupBox);
	gridLayout->setObjectName(QString::fromUtf8("SwitchesLayout"));

	gridLayout = new QGridLayout(_ui->_quickSettingsGroupBox);
	gridLayout->setObjectName(QString::fromUtf8("QuickSettingsLayout"));

	gridLayout = new QGridLayout(_ui->_variablesGroupBox);
	gridLayout->setObjectName(QString::fromUtf8("VariablesLayout"));

	_ui->General->setProperty("usertab", true);
}

TACFrame::~TACFrame()
{
	delete _ui;
}

void TACFrame::setDevice
(
	AlpacaDevice alpacaDevice
)
{
	if (alpacaDevice.isNull())
	{
		clearDevice();
		return;
	}

	// Switching straight to another device: drop the previous one first so
	// its pin updates no longer reach this frame.
	if (_alpacaDevice.isNull() == false && _alpacaDevice != alpacaDevice)
		clearDevice();

	_alpacaDevice = alpacaDevice;

	connect(_alpacaDevice.data(), &_AlpacaDevice::pinStateChanged, this, &TACFrame::onPinResponse);
	connect(_alpacaDevice.data(), &_AlpacaDevice::commandBusyChanged, this, &TACFrame::onCommandBusyChanged);

	setPlatformConfiguration(alpacaDevice->platformConfiguration());

	_ui->_infoGroupBox->hide();
}

void TACFrame::clearDevice()
{
	if (_alpacaDevice.isNull() == false)
		QObject::disconnect(_alpacaDevice.data(), Q_NULLPTR, this, Q_NULLPTR);

	_alpacaDevice.reset();
	_platformConfiguration.reset();

	clearConfigurationWidgets();
	clearDeviceInfo();

	// Back to the not-connected look: Quick Tips visible, no reset controls.
	_ui->_infoGroupBox->show();
	_ui->_resetFrame->setVisible(false);
	_ui->_tabs->setCurrentIndex(0);

	updateRenameButton();
}

void TACFrame::clearConfigurationWidgets()
{
	// The pin maps point at PinLEDs that are about to be deleted.
	_pinMap.clear();
	_i2cPinMap.clear();

	// Tabs added by setupUITabs() carry a "tabkey" property; the designer
	// tabs (General, Device Info) do not.
	for (int i = _ui->_tabs->count() - 1; i >= 0; --i)
	{
		QWidget* tabWidget = _ui->_tabs->widget(i);
		if (tabWidget != Q_NULLPTR && tabWidget->property("tabkey").toString().isEmpty() == false)
		{
			_ui->_tabs->removeTab(i);
			delete tabWidget;
		}
	}

	// The General tab group boxes keep their grid layouts (created in the
	// constructor); only the widgets the configuration put in them go.
	const QList<QGroupBox*> groupBoxes{_ui->_connectionsGroupBox, _ui->_buttonsGroupBox,
		_ui->_switchesGroupBox, _ui->_quickSettingsGroupBox, _ui->_variablesGroupBox};

	for (QGroupBox* groupBox: groupBoxes)
	{
		qDeleteAll(groupBox->findChildren<QWidget*>(QString(), Qt::FindDirectChildrenOnly));

		// cleanupEmptyGroupBoxes() may have hidden it for the last configuration.
		groupBox->setVisible(true);
	}
}

void TACFrame::clearDeviceInfo()
{
	const QString kEmpty(QStringLiteral("-"));

	_ui->_hardwareType->setText(kEmpty);
	_ui->_hardwareVersion->setText(kEmpty);
	_ui->_firmwareVersion->setText(kEmpty);
	_ui->_chipset->setText(kEmpty);
	_ui->_deviceName->setText(kEmpty);
	_ui->_deviceUUID->setText(kEmpty);
	_ui->_serialNumber->setText(kEmpty);
	_ui->_platformID->setText(kEmpty);
	_ui->_macAddress->setText(kEmpty);
	_ui->_configurationFile->setText(kEmpty);
	_ui->_configurationDate->setText(kEmpty);
	_ui->_configurationFileVersion->setText(kEmpty);

	_ui->_resetCount->clear();
}

QString TACFrame::portName()
{
	if (_alpacaDevice.isNull() == false)
	{
		return _alpacaDevice->portName();
	}

	return QByteArray();
}

void TACFrame::onVariableValueUpdated(ScriptVariable scriptVariable)
{
	if (_alpacaDevice.isNull() == false)
	{
		QByteArray variableName = scriptVariable._name.toLatin1();
		QByteArray variableValue = scriptVariable._defaultValue.toString().toLatin1();
		_alpacaDevice->updateScriptVariableValue(variableName, variableValue);
	}
}

void TACFrame::setPlatformConfiguration
(
	PlatformConfiguration platformConfiguration
)
{
	Q_ASSERT(platformConfiguration.isNull() == false);

	// Building on top of a previous configuration would duplicate tabs and
	// widgets, so start from an empty frame every time.
	clearConfigurationWidgets();

	_platformConfiguration = platformConfiguration;

	// Show only when the platform supports reset count and the
	// configuration enables it.
	_ui->_resetFrame->setVisible(_platformConfiguration->resetActive() &&
								 _platformConfiguration->getResetEnabledState());

	setupUITabs();
	setupUIPins();
	setupUII2CPins();
	setupUIQuickSettings();
	setupUIVariables();

	cleanupEmptyGroupBoxes();
}

void TACFrame::reset()
{
	// Rebuilding the whole UI lost the group box layouts and the General
	// tab's "usertab" property; clearing in place keeps them.
	clearDevice();
}

void TACFrame::setupUITabs()
{
	Tabs tabs = _platformConfiguration->getTabs();
	for (const auto& tab: tabs)
	{
		if (tab._visible == false)
			continue;

		QString tabName = tab._name.toLower();

		if ((tabName == "general" || tabName == "device info") == false)
		{
			UserWidget* userWidget = new UserWidget;
			userWidget->setProperty("tabkey", tab._name);
			_ui->_tabs->insertTab(999, userWidget, tab._name);
		}
	}
}

void TACFrame::setupUIPins()
{
	QString tabName;

	Pins pins = _platformConfiguration->getPins();

	for (const auto& pin: pins)
	{
		if (tabName != pin._tabName)
		{
			tabName = pin._tabName;

			populatePinLEDs(pins, tabName);
		}
	}
}

void TACFrame::setupUII2CPins()
{
	_PSOCPlatformConfiguration* psocConfig = dynamic_cast<_PSOCPlatformConfiguration*>(_platformConfiguration.data());
	if (psocConfig == Q_NULLPTR)
		return;

	QString tabName;

	Pins pins = psocConfig->getI2CPinEntries();

	for (const auto& pin: pins)
	{
		if (tabName != pin._tabName)
		{
			tabName = pin._tabName;

			populateI2CPinLEDs(pins, tabName);
		}
	}
}

void TACFrame::setupUIQuickSettings()
{
	QString tabName;

	ButtonList buttons = _platformConfiguration->getButtons();

	for (const auto& button: buttons)
	{
		if (tabName != button._tab)
		{
			tabName = button._tab;

			populateQuickSettingsButtons(buttons, tabName);
		}
	}
}

void TACFrame::setupUIVariables()
{
	QString tabName;

	ScriptVariables variables = _platformConfiguration->getVariables();

	for (const auto& variable: variables)
		populateVariables(variable);
}

void TACFrame::cleanupEmptyGroupBoxes()
{
	for (int i = _ui->_tabs->count() - 1; i >= 0; --i)
	{
		QGroupBox* groupBox;

		QWidget* tabWidget = _ui->_tabs->widget(i);
		if (tabWidget != Q_NULLPTR)
		{
			bool userTab = tabWidget->property("usertab").toBool();
			if (userTab == true)
			{
				int totalControls{0};

				groupBox = tabWidget->findChild<QGroupBox*>(kConnectionsGroupBoxName, Qt::FindDirectChildrenOnly);
				if (groupBox != Q_NULLPTR)
				{
					int childCount = groupBox->findChildren<PinLED*>().count() +
									 groupBox->findChildren<CommandButton*>().count();
					totalControls += childCount;
					if (childCount == 0)
					{
						groupBox->setVisible(false);
					}
				}

				groupBox = tabWidget->findChild<QGroupBox*>(kButtonsGroupBoxName, Qt::FindDirectChildrenOnly);
				if (groupBox != Q_NULLPTR)
				{
					int childCount = groupBox->findChildren<PinLED*>().count() +
									 groupBox->findChildren<CommandButton*>().count();
					totalControls += childCount;
					if (childCount == 0)
					{
						groupBox->setVisible(false);
					}
				}

				groupBox = tabWidget->findChild<QGroupBox*>(kSwitchesGroupBoxName, Qt::FindDirectChildrenOnly);
				if (groupBox != Q_NULLPTR)
				{
					int childCount = groupBox->findChildren<PinLED*>().count() +
									 groupBox->findChildren<CommandButton*>().count();
					totalControls += childCount;
					if (childCount == 0)
					{
						groupBox->setVisible(false);
					}
				}

				groupBox = tabWidget->findChild<QGroupBox*>(kQuickSettingsGroupBoxName, Qt::FindDirectChildrenOnly);
				if (groupBox != Q_NULLPTR)
				{
					int childCount = groupBox->findChildren<CommandButton*>().count();
					totalControls += childCount;
					if (childCount == 0)
					{
						groupBox->setVisible(false);
					}
				}
				groupBox = tabWidget->findChild<QGroupBox*>(kVariablesGroupBoxName, Qt::FindDirectChildrenOnly);
				if (groupBox != Q_NULLPTR)
				{
					int childCount = groupBox->findChildren<VariableInput*>().count();
					totalControls += childCount;
					if (childCount == 0)
					{
						groupBox->setVisible(false);
					}
				}

				if (totalControls == 0 && tabWidget->property("tabkey").toString().isEmpty() == false)
				{
					_ui->_tabs->removeTab(i);
					delete tabWidget;
				}
			}
		}
	}
}

void TACFrame::populatePinLEDs(const Pins &pins, const QString &tabName)
{
	QWidget* tabWidget{getTabWidget(tabName)};
	QGroupBox* groupBox{Q_NULLPTR};

	QFont font;
	font.setPointSize(8);
	font.setBold(false);

	if (tabWidget != Q_NULLPTR)
	{
		bool userTab = tabWidget->property("usertab").toBool();
		if (userTab == true)
		{
			for (const auto& pin: std::as_const(pins))
			{
				if (pin._cellLocation.y() < 0 || pin._cellLocation.x() < 0)
					emit startNotification(QString("Cell location violation found for pin: %1").arg(pin._pin), eErrorNotification);

				else if (pin._tabName == tabName)
				{
					switch (pin._commandGroup)
					{
					case eConnectionGroup:
						groupBox = tabWidget->findChild<QGroupBox*>(kConnectionsGroupBoxName, Qt::FindDirectChildrenOnly);
						break;

					case eButtonGroup:
						groupBox = tabWidget->findChild<QGroupBox*>(kButtonsGroupBoxName, Qt::FindDirectChildrenOnly);
						break;

					case eSwitchGroup:
						groupBox = tabWidget->findChild<QGroupBox*>(kSwitchesGroupBoxName, Qt::FindDirectChildrenOnly);
						break;

					default:
						break;
					}

					if (groupBox != Q_NULLPTR)
					{
						QGridLayout* layout = qobject_cast<QGridLayout*>(groupBox->layout());
						if (layout != Q_NULLPTR)
						{
							PinLED* pinLED = new PinLED(groupBox);
							pinLED->setObjectName(QString("Pin %1").arg(pin._pin));
							layout->addWidget(pinLED, pin._cellLocation.y(), pin._cellLocation.x(), 1, 1);

							pinLED->setText(pin._pinLabel);
							pinLED->setFont(font);
							pinLED->setEnabled(_alpacaDevice.isNull() == false);
							pinLED->setInverted(pin._inverted);
							pinLED->setInitialState(pin._initialValue);
							pinLED->setPinNumber(pin._pin, &_pinMap);
							pinLED->setToolTip(pin._pinTooltip);

							connect(pinLED, &PinLED::pinTriggered, this, &TACFrame::onPinTriggered);
						}
					}
				}
			}
		}
	}
}

void TACFrame::populateI2CPinLEDs(const Pins &pins, const QString &tabName)
{
	QWidget* tabWidget{getTabWidget(tabName)};
	QGroupBox* groupBox{Q_NULLPTR};

	QFont font;
	font.setPointSize(8);
	font.setBold(false);

	if (tabWidget != Q_NULLPTR)
	{
		bool userTab = tabWidget->property("usertab").toBool();
		if (userTab == true)
		{
			for (const auto& pin: std::as_const(pins))
			{
				if (pin._cellLocation.y() < 0 || pin._cellLocation.x() < 0)
					emit startNotification(QString("Cell location violation found for pin: %1").arg(pin._pin), eErrorNotification);

				else if (pin._tabName == tabName)
				{
					switch (pin._commandGroup)
					{
					case eConnectionGroup:
						groupBox = tabWidget->findChild<QGroupBox*>(kConnectionsGroupBoxName, Qt::FindDirectChildrenOnly);
						break;

					case eButtonGroup:
						groupBox = tabWidget->findChild<QGroupBox*>(kButtonsGroupBoxName, Qt::FindDirectChildrenOnly);
						break;

					case eSwitchGroup:
						groupBox = tabWidget->findChild<QGroupBox*>(kSwitchesGroupBoxName, Qt::FindDirectChildrenOnly);
						break;

					default:
						break;
					}

					if (groupBox != Q_NULLPTR)
					{
						QGridLayout* layout = qobject_cast<QGridLayout*>(groupBox->layout());
						if (layout != Q_NULLPTR)
						{
							PinLED* pinLED = new PinLED(groupBox);
							pinLED->setObjectName(QString("Pin %1").arg(pin._pin));
							layout->addWidget(pinLED, pin._cellLocation.y(), pin._cellLocation.x(), 1, 1);

							pinLED->setText(pin._pinLabel);
							pinLED->setFont(font);
							pinLED->setEnabled(_alpacaDevice.isNull() == false);
							pinLED->setInverted(pin._inverted);
							pinLED->setInitialState(pin._initialValue);
							pinLED->setPinNumber(pin._hash, &_i2cPinMap);
							pinLED->setToolTip(pin._pinTooltip);

							connect(pinLED, &PinLED::pinTriggered, this, &TACFrame::onI2CPinTriggered);
						}
					}
				}
			}
		}
	}
}

void TACFrame::populateQuickSettingsButtons
(
	const ButtonList& buttons,
	const QString& tabName
)
{
	QWidget* tabWidget{getTabWidget(tabName)};
	if (tabWidget == Q_NULLPTR)
		return;

	QGroupBox* groupBox{Q_NULLPTR};

	for (const auto& button: buttons)
	{
		if (button._cellLocation.y() < 0 || button._cellLocation.x() < 0)
			emit startNotification(QString("Cell location violation found for quick settings label: %1").arg(button._label), eErrorNotification);

		else if (button._tab == tabName)
		{
			switch (button._commandGroup)
			{
			case eConnectionGroup:
				groupBox = tabWidget->findChild<QGroupBox*>(kConnectionsGroupBoxName, Qt::FindDirectChildrenOnly);
				break;

			case eButtonGroup:
				groupBox = tabWidget->findChild<QGroupBox*>(kButtonsGroupBoxName, Qt::FindDirectChildrenOnly);
				break;

			case eSwitchGroup:
				groupBox = tabWidget->findChild<QGroupBox*>(kSwitchesGroupBoxName, Qt::FindDirectChildrenOnly);
				break;

			case eQuickSettingsGroup:
				groupBox = tabWidget->findChild<QGroupBox*>(kQuickSettingsGroupBoxName, Qt::FindDirectChildrenOnly);
				break;

			default:
				break;
			}

			if (groupBox != Q_NULLPTR)
			{
				QGridLayout* layout = qobject_cast<QGridLayout*>(groupBox->layout());
				if (layout != Q_NULLPTR)
				{
					CommandButton* commandButton = new CommandButton(groupBox);
					commandButton->setObjectName(QString("Command %1").arg(button._command));
					layout->addWidget(commandButton, button._cellLocation.y(), button._cellLocation.x(), 1, 1);

					commandButton->setText(button._label);
					commandButton->setCommand(button._command);
					commandButton->setEnabled(_alpacaDevice.isNull() == false);
					commandButton->setToolTip(button._toolTip);

					connect(commandButton, &CommandButton::commandTriggered, this, &TACFrame::onCommandTriggered);
				}
			}
		}
	}
}

void TACFrame::populateVariables(const ScriptVariable &variable)
{
	// Variables will be available only under the General tab
	QWidget* tabWidget{getTabWidget("General")};
	if (tabWidget == Q_NULLPTR)
		return;

	QGroupBox* groupBox = tabWidget->findChild<QGroupBox*>(kVariablesGroupBoxName, Qt::FindDirectChildrenOnly);

	if (groupBox != Q_NULLPTR)
	{
		QGridLayout* layout = qobject_cast<QGridLayout*>(groupBox->layout());
		if (layout != Q_NULLPTR)
		{
			VariableInput* variableInput = new VariableInput(groupBox);
			variableInput->setObjectName(QString("Variable name: %1").arg(variable._name));
			layout->addWidget(variableInput, variable._cellLocation.y(), variable._cellLocation.x());

			variableInput->setName(variable._name);
			variableInput->setLabel(variable._label, variable._type);
			variableInput->setToolTip(variable._tooltip);
			variableInput->setType(variable._type);
			variableInput->setDefaultValue(variable._defaultValue, variable._type);
			variableInput->setEnabled(_alpacaDevice.isNull() == false);
			connect(variableInput, &VariableInput::variableValueUpdated, this, &TACFrame::onVariableValueUpdated);
		}
	}
}

QWidget* TACFrame::getTabWidget(const QString& tabName)
{
	QWidget* result{Q_NULLPTR};

	int tabCount = _ui->_tabs->count();
	for (const int i: range(tabCount))
	{
		QWidget* widget = _ui->_tabs->widget(i);
		QString tabKey = widget->property("tabkey").toString();

		if (tabKey.isEmpty())
			tabKey = _ui->_tabs->tabText(i);

		if (tabKey.toLower() == tabName.toLower())
		{
			result = widget;
			break;
		}
	}

	return result;
}

void TACFrame::onCommandBusyChanged(bool busy)
{
	// Everything the configuration put on the frame that can issue a device
	// command. The Disconnect button lives in the window and stays enabled:
	// it is how a long script is stopped.
	const bool enable = (busy == false) && (_alpacaDevice.isNull() == false);

	for (CommandButton* button: findChildren<CommandButton*>())
		button->setEnabled(enable);

	for (VariableInput* input: findChildren<VariableInput*>())
		input->setEnabled(enable);

	for (PinLED* pinLED: findChildren<PinLED*>())
		pinLED->setEnabled(enable);

	_ui->_renameButton->setEnabled(enable);
	if (enable)
		updateRenameButton();
}

void TACFrame::onPinTriggered
(
	PinID pin,
	bool state
)
{
	// Local strong reference: a Disconnect handled inside the command's wait
	// loop must not free the device under this call.
	AlpacaDevice device = _alpacaDevice;

	if (device.isNull() == false)
	{
		try
		{
			AppCore::writeToApplicationLogLine("TACFrame::onPinTriggered(" + QString::number(pin) +")");
			device->setPinState(pin, !state);
		}
		catch(TACException& e)
		{
			if (e.errorCode() == TAC_DEVICE_BUSY)
			{
				AppCore::writeToApplicationLogLine("TACFrame::onPinTriggered: ignored, another command is in progress");
				return;
			}

			if (device->closePending())
				return;

			if (e.errorCode() == TAC_DEVICE_INACTIVE)
			{
				QMessageBox::critical(this, "TAC Device disconnected", "TAC was unable to communicate with the TAC device. "
																	   "The TAC device may have been disconnected from host. "
																	   "Reconnect to the TAC device to fix the problem");
			}

			AppCore::writeToApplicationLogLine("TACFrame::onPinTriggered: error while setting pin state for TAC device. Was TAC device disconnected?");
		}
	}
}

void TACFrame::onPinResponse
(
	quint64 pin,
	bool state
)
{
	if (_pinMap.find(pin) != _pinMap.end())
		_pinMap[pin]->setState(state);
}

void TACFrame::onI2CPinTriggered
(
	HashType hash,
	bool state
)
{
	_PSOCPlatformConfiguration* psocConfig = dynamic_cast<_PSOCPlatformConfiguration*>(_platformConfiguration.data());
	if (psocConfig == Q_NULLPTR || _alpacaDevice.isNull())
		return;

	PSOCI2CData i2cData = psocConfig->getI2CSlave(hash);

	QString i2cAddress = QString("0x%1 0x%2")
		.arg(i2cData._slaveAddress, 2, 16, QChar('0'))
		.arg(i2cData._writeAddress, 2, 16, QChar('0'));

	_alpacaDevice->setAddressPinState(i2cAddress, i2cData._pin, !state);
}

void TACFrame::onCommandTriggered(const QString &command)
{
	// Local strong reference: Disconnect, window close or auto shutdown can be
	// handled inside quickCommand()'s wait loop and drop the frame's and the
	// window's references; the device must outlive this call.
	AlpacaDevice device = _alpacaDevice;

	if (device.isNull() == false)
	{
		// quickCommand() throws on a timeout or an inactive device. This is a
		// Qt slot, so an exception escaping it terminates the application;
		// report the failure instead and keep the window usable.
		try
		{
			device->quickCommand(command.toLatin1());
		}
		catch (TACException& e)
		{
			AppCore::writeToApplicationLogLine(
				QString("TACFrame::onCommandTriggered(%1): %2").arg(command, e.what()));

			// A second click while a command runs, or the user disconnecting
			// mid-command, is not an error worth a dialog.
			if (e.errorCode() == TAC_DEVICE_BUSY || device->closePending())
				return;

			if (e.errorCode() == TAC_DEVICE_INACTIVE)
			{
				QMessageBox::critical(this, "TAC Device disconnected", "TAC was unable to communicate with the TAC device. "
																	   "The TAC device may have been disconnected from host. "
																	   "Reconnect to the TAC device to fix the problem");
			}
			else
			{
				QMessageBox::warning(this, "Quick Settings",
					QString("\"%1\" did not complete: the TAC device did not confirm the command in time.").arg(command));
			}
		}
	}
}

void TACFrame::on__tabs_tabBarClicked(int index)
{
	if (_platformConfiguration != Q_NULLPTR)
	{
		// let's build up the Info page
		_ui->_hardwareType->setText(_platformConfiguration->getPlatformString());

		if (_alpacaDevice.isNull() == false)
		{
			_ui->_hardwareVersion->setText(_alpacaDevice->hardwareVersionString());
			_ui->_firmwareVersion->setText(_alpacaDevice->firmwareVersion());
			_ui->_chipset->setText(_alpacaDevice->chipVersion());
			_ui->_deviceName->setText(_alpacaDevice->name());
			_ui->_deviceUUID->setText(_alpacaDevice->uuid());
			_ui->_serialNumber->setText(_alpacaDevice->serialNumber());
			_ui->_platformID->setText(QString::number(_alpacaDevice->platformID()));
			// Only some boards report a MAC address.
			const QByteArray macAddress = _alpacaDevice->macAddress().trimmed();
			_ui->_macAddress->setText(macAddress.isEmpty() ? QStringLiteral("N/A") : QString::fromLatin1(macAddress));
			// Like the MAC address, show "N/A" rather than a blank field when
			// the configuration has no name.
			const QString configurationName = _platformConfiguration->name().trimmed();
			_ui->_configurationFile->setText(configurationName.isEmpty() ? QStringLiteral("N/A") : configurationName);
			_ui->_configurationDate->setText(_platformConfiguration->modificationDate());
			_ui->_configurationFileVersion->setText(_platformConfiguration->getFileVersion());
		}
	}

	updateRenameButton();
}

void TACFrame::updateRenameButton()
{
	// Only PSOC is offered Rename. PIC32CX sends the set-name command but has
	// no reply handling to refresh the cached name, and the other drive
	// threads do not implement it, so Rename would look like it did nothing.
	bool canRename{false};

	if (_alpacaDevice.isNull() == false)
		canRename = (_alpacaDevice->debugBoardType() == ePSOC);

	_ui->_renameButton->setEnabled(canRename);
	_ui->_renameButton->setToolTip(canRename ? QString() :
		QStringLiteral("Renaming is not supported for this device"));
}

void TACFrame::on__renameButton_clicked()
{
	if (_alpacaDevice.isNull() || _alpacaDevice->debugBoardType() != ePSOC)
		return;

	const QString currentName = QString::fromLatin1(_alpacaDevice->name());

	bool ok{false};
	QString newName = QInputDialog::getText(this, QStringLiteral("Rename Device"),
		QStringLiteral("New name (1-32 letters or digits):"), QLineEdit::Normal, currentName, &ok).trimmed();

	if (ok == false || newName.isEmpty() || newName == currentName)
		return;

	const QByteArray latin1Name = newName.toLatin1();
	if (latin1Name.length() > 32 || isAlphaNumeric(latin1Name) == false)
	{
		QMessageBox::warning(this, QStringLiteral("Rename Device"),
			QStringLiteral("The name must be 1 to 32 characters long and contain only letters and digits."));
		return;
	}

	_alpacaDevice->setName(latin1Name);

	_ui->_deviceName->setText(_alpacaDevice->name());
}

// Slots below are connected by name in setupUi(), so they survive reset().
void TACFrame::on__getResetCountButton_clicked()
{
	if (_alpacaDevice.isNull())
	{
		emit startNotification("Reset count: no device is connected", eWarnNotification);
		return;
	}

	const int resetCount{_alpacaDevice->getResetCount()};

	_ui->_resetCount->setText(QString::number(resetCount));
}

void TACFrame::on__clearResetCountButton_clicked()
{
	if (_alpacaDevice.isNull())
	{
		emit startNotification("Reset count: no device is connected", eWarnNotification);
		return;
	}

	// clearResetCount() reports no status, so read the counter back to
	// confirm the device actually cleared it.
	_alpacaDevice->clearResetCount();

	const int resetCount{_alpacaDevice->getResetCount()};

	_ui->_resetCount->setText(QString::number(resetCount));

	if (resetCount != 0)
		emit startNotification(QString("Reset count was not cleared (device reports %1)").arg(resetCount), eErrorNotification);
}
