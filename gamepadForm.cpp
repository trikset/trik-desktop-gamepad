/* Copyright 2015-2016 CyberTech Labs Ltd.
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *     http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 *
 * This file was modified by Yurii Litvinov, Aleksei Alekseev, Mikhail Wall and Konstantin Batoev
 * to make it comply with the requirements of trikRuntime project.
 * See git revision history for detailed changes. */

#include "gamepadForm.h"
#include "ui_gamepadForm.h"

#include <QtWidgets/QMessageBox>
#include <QtGui/QKeyEvent>
#include <QtGui/QFontDatabase>
#include <QLibraryInfo>
#include <QTimer>

GamepadForm::GamepadForm()
	: mUi(new Ui::GamepadForm())
	, strategy(Strategy::getStrategy(Strategies::standardStrategy, this))
	, mSettings(QSettings::Format::NativeFormat, QSettings::Scope::UserScope, "CyberTech Labs", "desktop-gamepad")
{
	mUi->setupUi(this);
	this->installEventFilter(this);
	clipboard = QApplication::clipboard();
	connectionManager = new ConnectionManager();
	/// connectionManager has no parent because it will be moved to a worker thread
	qRegisterMetaType<QAbstractSocket::SocketState>();
	connectionManager->moveToThread(&thread);
	connect(&thread, &QThread::started, connectionManager, &ConnectionManager::init);
	mVideoController = new VideoController(this);
	mVideoWidget = new VideoWidget(this);
	mUi->verticalLayout->insertWidget(0, mVideoWidget);

	connect(this, &GamepadForm::newConnectionParameters, this, [this]() {
		const auto &cIp = mSettings.value("cameraIp").toString();
		const auto &cPort = mSettings.value("cameraPort").toString();
		mVideoController->setUrl(cIp, static_cast<quint16>(cPort.toUInt()));
	});
	connect(this, &GamepadForm::newConnectionParameters, connectionManager, &ConnectionManager::reconnectToHost);
	connect(mVideoController, &VideoController::statusChanged, mVideoWidget, &VideoWidget::setStatus);
	connect(mVideoController, &VideoController::frameReady, mVideoWidget, &VideoWidget::showFrame);
	connect(mVideoController, &VideoController::startConnection, this, [this]() {
		const auto &cIp = mSettings.value("cameraIp").toString();
		const auto &cPort = mSettings.value("cameraPort").toString();
		mVideoController->startStream();
	});
	connect(connectionManager, &ConnectionManager::stateChanged, this, [this](QAbstractSocket::SocketState state) {
		if (state == QAbstractSocket::ConnectedState) {
			mVideoController->onControlConnected();
		}
	});
	connect(mVideoWidget, &VideoWidget::frameUpdated, this, [this]() {
		if (mScreenshotRequested) {
			mScreenshotRequested = false;
			clipboard->setImage(mVideoWidget->lastFrame());
		}
	});
	setUpGamepadForm();
	thread.start();

	mUi->loadingMediaLabel->setVisible(false);
	mUi->invalidMediaLabel->setVisible(false);
	mUi->label->setVisible(false);

	const auto savedLanguage = mSettings.value("language").toString();
	if (!savedLanguage.isEmpty()) {
		const auto pathToDir = mSettings.value("languagesPath", ":i18n/trikDesktopGamepad").toString();
		changeLanguage(pathToDir + "_" + savedLanguage);
	}

	const auto savedGamepadIp = mSettings.value("gamepadIp").toString();
	if (!savedGamepadIp.isEmpty()) {
		const auto savedGamepadPort = mSettings.value("gamepadPort", "4444").toString();
		connectionManager->setGamepadParams(savedGamepadIp, static_cast<quint16>(savedGamepadPort.toUInt()));
		QTimer::singleShot(0, this, [this]() { Q_EMIT newConnectionParameters(); });
	}
}

GamepadForm::~GamepadForm()
{
	thread.quit();
	thread.wait();

	delete connectionManager;
	delete mUi;
}

void GamepadForm::startControllerFromSysArgs(const QStringList &args)
{
	const auto &gamepadIp = args.at(1);
	const auto &gamepadPort = args.size() < 3 ? "4444" : args.at(2);
	const auto &cameraPort = args.size() < 4 ? "8080" : args.at(3);
	const auto &cameraIp = args.size() < 5 ? gamepadIp : args.at(4);
	mSettings.setValue("cameraIp", cameraIp);
	mSettings.setValue("cameraPort", cameraPort);
	mSettings.setValue("gamepadIp", gamepadIp);
	mSettings.setValue("gamepadPort", gamepadPort);
	const auto portUint = gamepadPort.toUInt();
	const auto port =
		(portUint < 1 || portUint > 65535) ? static_cast<quint16>(4444) : static_cast<quint16>(portUint);
	connectionManager->setGamepadParams(gamepadIp, port);
	QTimer::singleShot(0, this, [this]() { Q_EMIT newConnectionParameters(); });
}

void GamepadForm::setUpGamepadForm()
{
	createMenu();
	setFontToPadButtons();
	setUpControlButtonsHash();
	createConnection();
	setLabels();
	retranslate();
}

void GamepadForm::checkSocket(QAbstractSocket::SocketState state)
{
	switch (state) {
	case QAbstractSocket::ConnectedState:
		mUi->disconnectedLabel->setVisible(false);
		mUi->connectedLabel->setVisible(true);
		mUi->connectingLabel->setVisible(false);
		setButtonsCheckable(true);
		setButtonsEnabled(true);
		break;

	case QAbstractSocket::ConnectingState:
		mUi->disconnectedLabel->setVisible(false);
		mUi->connectedLabel->setVisible(false);
		mUi->connectingLabel->setVisible(true);
		setButtonsCheckable(false);
		setButtonsEnabled(false);
		break;

	case QAbstractSocket::UnconnectedState:
	default:
		mUi->disconnectedLabel->setVisible(true);
		mUi->connectedLabel->setVisible(false);
		mUi->connectingLabel->setVisible(false);
		setButtonsCheckable(false);
		setButtonsEnabled(false);
		break;
	}
}

void GamepadForm::checkBytesWritten(qint64 result)
{
	if (result == -1) {
		setButtonsEnabled(false);
		setButtonsCheckable(false);
	}
}

void GamepadForm::showConnectionFailedMessage()
{
	QMessageBox failedConnectionMessage(this);
	failedConnectionMessage.setText(tr("Couldn't connect to robot"));
	failedConnectionMessage.exec();
}

void GamepadForm::setFontToPadButtons()
{
	const int id = QFontDatabase::addApplicationFont(":/fonts/freemono.ttf");
	if (id == -1) {
		qWarning() << "Failed to load font resource :/fonts/freemono.ttf";
		return;
	}
	const QStringList families = QFontDatabase::applicationFontFamilies(id);
	if (families.isEmpty()) {
		qWarning() << "No font families found for loaded font";
		return;
	}
	const QString &family = families.at(0);
	const int pointSize = 50;
	QFont font(family, pointSize);

	mUi->buttonPad1Down->setFont(font);
	mUi->buttonPad1Up->setFont(font);
	mUi->buttonPad1Left->setFont(font);
	mUi->buttonPad1Right->setFont(font);

	mUi->buttonPad2Down->setFont(font);
	mUi->buttonPad2Up->setFont(font);
	mUi->buttonPad2Left->setFont(font);
	mUi->buttonPad2Right->setFont(font);
}

void GamepadForm::setButtonChecked(int key, bool checkStatus)
{
	controlButtonsHash[key]->setChecked(checkStatus);
}

void GamepadForm::createConnection()
{
	for (auto *button : qAsConst(controlButtonsHash)) {
		connect(button, &QPushButton::pressed, this, [this, button]() { handleButtonPress(button); });
		connect(button, &QPushButton::released, this, [this, button]() { handleButtonRelease(button); });
	}

	connect(connectionManager, &ConnectionManager::stateChanged, this, &GamepadForm::checkSocket);
	connect(connectionManager, &ConnectionManager::dataWasWritten, this, &GamepadForm::checkBytesWritten);
	connect(connectionManager, &ConnectionManager::connectionFailed, this,
		&GamepadForm::showConnectionFailedMessage);
	connect(this, &GamepadForm::commandReceived, connectionManager, &ConnectionManager::write);

	connect(strategy, &Strategy::commandPrepared, this, &GamepadForm::sendCommand);
	connect(qApp, &QApplication::applicationStateChanged, this, &GamepadForm::dealWithApplicationState);
}

void GamepadForm::createMenu()
{
	// Path to your local directory. Set up if you don't put .qm files into your debug folder.
	const auto &pathToDir = mSettings.value("languagesPath", ":i18n/trikDesktopGamepad").toString();

	const auto &russian = pathToDir + "_ru";
	const auto &english = pathToDir + "_en";
	const auto &french = pathToDir + "_fr";
	const auto &german = pathToDir + "_de";
	const auto &spanish = pathToDir + "_es";
	const auto &vietnamese = pathToDir + "_vi";

	mMenuBar = new QMenuBar(this);

	mConnectionMenu = new QMenu(this);
	mMenuBar->addMenu(mConnectionMenu);

	mModeMenu = new QMenu(this);
	mMenuBar->addMenu(mModeMenu);

	mImageMenu = new QMenu(this);
	mMenuBar->addMenu(mImageMenu);
	mTakeImageAction = new QAction(this);
	mImageMenu->addAction(mTakeImageAction);
	mTakeImageAction->setEnabled(false);
	mTakeImageAction->setShortcut(QKeySequence("Ctrl+I"));
	connect(mTakeImageAction, &QAction::triggered, this, &GamepadForm::requestImage);

	mLanguageMenu = new QMenu(this);
	mMenuBar->addMenu(mLanguageMenu);

	mConnectAction = new QAction(this);
	// Set to QKeySequence for Ctrl+N shortcut
	mConnectAction->setShortcuts(QKeySequence::New);
	connect(mConnectAction, &QAction::triggered, this, &GamepadForm::openConnectDialog);

	mExitAction = new QAction(this);
	mExitAction->setShortcuts(QKeySequence::Quit);
	connect(mExitAction, &QAction::triggered, this, &GamepadForm::exit);

	mModesActions = new QActionGroup(this);
	mStandardStrategyAction = new QAction(this);
	mAccelerateStrategyAction = new QAction(this);
	mStandardStrategyAction->setCheckable(true);
	mAccelerateStrategyAction->setCheckable(true);
	mStandardStrategyAction->setChecked(true);
	connect(mStandardStrategyAction, &QAction::triggered, this,
		[this]() { changeMode(Strategies::standardStrategy); });
	connect(mAccelerateStrategyAction, &QAction::triggered, this,
		[this]() { changeMode(Strategies::accelerateStrategy); });
	mModesActions->addAction(mStandardStrategyAction);
	mModesActions->addAction(mAccelerateStrategyAction);
	mModesActions->setExclusive(true);

	mRussianLanguageAction = new QAction(this);
	mEnglishLanguageAction = new QAction(this);
	mFrenchLanguageAction = new QAction(this);
	mGermanLanguageAction = new QAction(this);
	mSpanishLanguageAction = new QAction(this);
	mVietnameseLanguageAction = new QAction(this);

	mLanguages = new QActionGroup(this);
	mLanguages->addAction(mRussianLanguageAction);
	mLanguages->addAction(mEnglishLanguageAction);
	mLanguages->addAction(mFrenchLanguageAction);
	mLanguages->addAction(mGermanLanguageAction);
	mLanguages->addAction(mSpanishLanguageAction);
	mLanguages->addAction(mVietnameseLanguageAction);
	mLanguages->setExclusive(true);

	// Set up language actions checkable
	mEnglishLanguageAction->setCheckable(true);
	mRussianLanguageAction->setCheckable(true);
	mFrenchLanguageAction->setCheckable(true);
	mGermanLanguageAction->setCheckable(true);
	mSpanishLanguageAction->setCheckable(true);
	mVietnameseLanguageAction->setCheckable(true);
	mEnglishLanguageAction->setChecked(true);

	// Connecting languages to menu items
	connect(mRussianLanguageAction, &QAction::triggered, this, [this, russian]() { changeLanguage(russian); });
	connect(mEnglishLanguageAction, &QAction::triggered, this, [this, english]() { changeLanguage(english); });
	connect(mFrenchLanguageAction, &QAction::triggered, this, [this, french]() { changeLanguage(french); });
	connect(mGermanLanguageAction, &QAction::triggered, this, [this, german]() { changeLanguage(german); });
	connect(mSpanishLanguageAction, &QAction::triggered, this, [this, spanish]() { changeLanguage(spanish); });
	connect(mVietnameseLanguageAction, &QAction::triggered, this,
		[this, vietnamese]() { changeLanguage(vietnamese); });

	mAboutAction = new QAction(this);
	connect(mAboutAction, &QAction::triggered, this, &GamepadForm::about);

	mConnectionMenu->addAction(mConnectAction);
	mConnectionMenu->addAction(mExitAction);

	mModeMenu->addAction(mStandardStrategyAction);
	mModeMenu->addAction(mAccelerateStrategyAction);

	mLanguageMenu->addAction(mRussianLanguageAction);
	mLanguageMenu->addAction(mEnglishLanguageAction);
	mLanguageMenu->addAction(mFrenchLanguageAction);
	mLanguageMenu->addAction(mGermanLanguageAction);
	mLanguageMenu->addAction(mSpanishLanguageAction);
	mLanguageMenu->addAction(mVietnameseLanguageAction);

	mMenuBar->addAction(mAboutAction);

	this->layout()->setMenuBar(mMenuBar);
}

void GamepadForm::setButtonsEnabled(bool enabled)
{
	// Here we enable or disable pads and "magic buttons" depending on given parameter.
	for (auto *button : qAsConst(controlButtonsHash))
		button->setEnabled(enabled);
}

void GamepadForm::setButtonsCheckable(bool checkableStatus)
{
	for (auto *button : qAsConst(controlButtonsHash))
		button->setCheckable(checkableStatus);
}

void GamepadForm::setUpControlButtonsHash()
{
	controlButtonsHash.insert(Qt::Key_1, mUi->button1);
	controlButtonsHash.insert(Qt::Key_2, mUi->button2);
	controlButtonsHash.insert(Qt::Key_3, mUi->button3);
	controlButtonsHash.insert(Qt::Key_4, mUi->button4);
	controlButtonsHash.insert(Qt::Key_5, mUi->button5);

	controlButtonsHash.insert(Qt::Key_A, mUi->buttonPad1Left);
	controlButtonsHash.insert(Qt::Key_D, mUi->buttonPad1Right);
	controlButtonsHash.insert(Qt::Key_W, mUi->buttonPad1Up);
	controlButtonsHash.insert(Qt::Key_S, mUi->buttonPad1Down);

	controlButtonsHash.insert(Qt::Key_Left, mUi->buttonPad2Left);
	controlButtonsHash.insert(Qt::Key_Right, mUi->buttonPad2Right);
	controlButtonsHash.insert(Qt::Key_Up, mUi->buttonPad2Up);
	controlButtonsHash.insert(Qt::Key_Down, mUi->buttonPad2Down);
	for (auto it = controlButtonsHash.constBegin(); it != controlButtonsHash.constEnd(); ++it) {
		mReverseButtonHash.insert(it.value(), it.key());
	}
}

void GamepadForm::setLabels()
{
	QPixmap redBall(":/images/redBall.png");
	mUi->disconnectedLabel->setPixmap(redBall);
	mUi->disconnectedLabel->setVisible(true);

	QPixmap greenBall(":/images/greenBall.png");
	mUi->connectedLabel->setPixmap(greenBall);
	mUi->connectedLabel->setVisible(false);

	QPixmap blueBall(":/images/blueBall.png");
	mUi->connectingLabel->setPixmap(blueBall);
	mUi->connectingLabel->setVisible(false);
}

bool GamepadForm::eventFilter(QObject *obj, QEvent *event)
{
	Q_UNUSED(obj)

	// Handle key press event for View
	if (event->type() == QEvent::KeyPress) {
		auto *keyEvent = dynamic_cast<QKeyEvent *>(event);
		if (keyEvent) {
			int pressedKey = keyEvent->key();
			if (controlButtonsHash.contains(pressedKey))
				setButtonChecked(pressedKey, true);
		}

	} else if (event->type() == QEvent::KeyRelease) {

		auto *keyEvent = dynamic_cast<QKeyEvent *>(event);
		if (keyEvent) {
			auto releasedKey = keyEvent->key();
			if (controlButtonsHash.contains(releasedKey))
				setButtonChecked(releasedKey, false);
		}
	}

	// delegating events to Command-generating-strategy
	strategy->processEvent(event);

	return false;
}

void GamepadForm::sendCommand(const QString &command)
{
	Q_EMIT commandReceived(command);
}

void GamepadForm::changeMode(Strategies type)
{
	auto oldStrategy = strategy;
	strategy = Strategy::getStrategy(type, this);
	connect(strategy, &Strategy::commandPrepared, this, &GamepadForm::sendCommand);
	oldStrategy->reset();
	oldStrategy->deleteLater();
}

void GamepadForm::dealWithApplicationState(Qt::ApplicationState state)
{
	if (state != Qt::ApplicationActive) {
		strategy->reset();
		for (auto *button : qAsConst(controlButtonsHash))
			button->setChecked(false);
	}
}

void GamepadForm::requestImage()
{
	mScreenshotRequested = true;
}

void GamepadForm::openConnectDialog()
{
	delete mMyNewConnectForm;
	mMyNewConnectForm = new ConnectForm(connectionManager, &mSettings, this);
	connect(mMyNewConnectForm, &ConnectForm::newConnectionParameters, this, &GamepadForm::newConnectionParameters);
	mMyNewConnectForm->show();
}

void GamepadForm::exit()
{
	qApp->exit();
}

void GamepadForm::changeEvent(QEvent *event)
{
	if (event->type() == QEvent::LanguageChange) {
		mUi->retranslateUi(this);

		retranslate();
	}

	QWidget::changeEvent(event);
}

void GamepadForm::handleButtonPress(QWidget *widget)
{
	QPushButton *padButton = qobject_cast<QPushButton *>(widget);
	if (!padButton)
		return;
	padButton->setChecked(true);
	auto key = mReverseButtonHash.value(padButton);
	QKeyEvent keyEvent(QEvent::KeyPress, key, Qt::NoModifier);
	strategy->processEvent(&keyEvent);
}

void GamepadForm::handleButtonRelease(QWidget *widget)
{
	QPushButton *padButton = qobject_cast<QPushButton *>(widget);
	if (!padButton)
		return;
	padButton->setChecked(false);
	auto key = mReverseButtonHash.value(padButton);
	QKeyEvent keyEvent(QEvent::KeyRelease, key, Qt::NoModifier);
	strategy->processEvent(&keyEvent);
}

void GamepadForm::retranslate()
{
	mConnectionMenu->setTitle(tr("&Connection"));
	mModeMenu->setTitle(tr("&Mode"));
	mLanguageMenu->setTitle(tr("&Language"));

	mConnectAction->setText(tr("&Connect"));
	mExitAction->setText(tr("&Exit"));

	mStandardStrategyAction->setText(tr("&Simple"));
	mAccelerateStrategyAction->setText(tr("&Accelerate"));

	mRussianLanguageAction->setText(tr("&Russian"));
	mEnglishLanguageAction->setText(tr("&English"));
	mFrenchLanguageAction->setText(tr("&French"));
	mGermanLanguageAction->setText(tr("&German"));
	mSpanishLanguageAction->setText(tr("&Spanish"));
	mVietnameseLanguageAction->setText(tr("&Vietnamese"));

	mImageMenu->setTitle(tr("&Image"));
	mTakeImageAction->setText(tr("&Screenshot to clipboard"));

	mAboutAction->setText(tr("&About"));
}

void GamepadForm::changeLanguage(const QString &language)
{
	delete mTranslator;
	mTranslator = new QTranslator(this);
	if (!mTranslator->load(language)) {
		qDebug() << "Failed to load translations for" << language;
	}
	qApp->installTranslator(mTranslator);

	// Load Qt system dialog translations
	delete mQtTranslator;
	mQtTranslator = new QTranslator(this);
	if (!mQtTranslator->load("qt_" + language.section('_', -1),
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
		    QLibraryInfo::path(QLibraryInfo::TranslationsPath)
#else
		    QLibraryInfo::location(QLibraryInfo::TranslationsPath)
#endif
			    )) {
		qDebug() << "Failed to load Qt translations for" << language;
	}
	qApp->installTranslator(mQtTranslator);

	mUi->retranslateUi(this);
	mSettings.setValue("language", language.section('_', -1));
}

void GamepadForm::about()
{
	const QString title = tr("About TRIK Gamepad");
	const QString about = "TRIK Gamepad 2.1.0\n\n" + tr("This is desktop gamepad for TRIK robots.");
	QMessageBox::about(this, title, about);
}
