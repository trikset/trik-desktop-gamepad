/* Copyright 2024 TRIK Team.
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
 * limitations under the License. */

#include <QTest>
#include <QSignalSpy>
#include <QTcpServer>
#include <QTcpSocket>
#include <QSettings>
#include <QCoreApplication>
#include <QTimer>
#include <QElapsedTimer>

#include "connectionManager.h"

class TestServerMock : public QObject
{
	Q_OBJECT

public:
	explicit TestServerMock(QObject *parent = nullptr)
		: QObject(parent)
	{
		connect(&mServer, &QTcpServer::newConnection, this, [this]() {
			mClient = mServer.nextPendingConnection();
			connect(mClient, &QIODevice::readyRead, this, [this]() {
				while (mClient->canReadLine()) {
					mMessages << QString::fromLatin1(mClient->readLine());
				}
			});
			Q_EMIT clientConnected();
		});
	}

	bool listen()
	{
		return mServer.listen(QHostAddress::LocalHost, 0);
	}
	quint16 port() const
	{
		return mServer.serverPort();
	}

	bool awaitConnection(int timeoutMs = 5000)
	{
		QSignalSpy spy(this, &TestServerMock::clientConnected);
		return spy.wait(timeoutMs);
	}

	bool receivedContains(const QString &fragment) const
	{
		for (const auto &msg : mMessages) {
			if (msg.contains(fragment))
				return true;
		}
		return false;
	}

	QString lastMessage() const
	{
		return mMessages.isEmpty() ? QString() : mMessages.last();
	}

	bool awaitReceived(const QString &fragment, int timeoutMs = 5000)
	{
		QElapsedTimer timer;
		timer.start();
		while (timer.elapsed() < timeoutMs) {
			QCoreApplication::processEvents(QEventLoop::AllEvents, 100);
			if (receivedContains(fragment))
				return true;
		}
		return false;
	}

	void sendRobotMessage(const QString &line)
	{
		if (mClient && mClient->isOpen()) {
			mClient->write(line.toLatin1());
			mClient->flush();
		}
	}

	void closeClient()
	{
		if (mClient) {
			mClient->disconnectFromHost();
			mClient->deleteLater();
			mClient = nullptr;
		}
	}

signals:
	void clientConnected();

private:
	QTcpServer mServer;
	QTcpSocket *mClient = nullptr;
	QStringList mMessages;
};

class TestConnectionManager : public QObject
{
	Q_OBJECT

private:
	QSettings *makeSettings(const QString &ip, quint16 port)
	{
		auto *settings =
			new QSettings(QSettings::IniFormat, QSettings::UserScope, "trik_test", "gamepad_test", this);
		settings->setValue("gamepadIp", ip);
		settings->setValue("gamepadPort", port);
		return settings;
	}

private slots:
	void init_creates_socket_and_timer()
	{
		QSettings s(QSettings::IniFormat, QSettings::UserScope, "trik_test", "gamepad_init_test", this);
		s.setValue("gamepadIp", "127.0.0.1");
		s.setValue("gamepadPort", 4444);

		ConnectionManager cm(&s, this);
		cm.init();
		QVERIFY(!cm.isConnected());
	}

	void connect_to_local_server()
	{
		TestServerMock server(this);
		QVERIFY(server.listen());

		auto *settings = makeSettings("127.0.0.1", server.port());
		ConnectionManager cm(settings, this);
		QSignalSpy stateSpy(&cm, &ConnectionManager::stateChanged);

		cm.init();
		// reconnectToHost() blocks with its own QEventLoop until connected,
		// so after it returns the socket is already connected.
		cm.reconnectToHost();

		QVERIFY(cm.isConnected());
		QVERIFY(stateSpy.count() >= 1);
	}

	void write_to_connected_server()
	{
		TestServerMock server(this);
		QVERIFY(server.listen());

		auto *settings = makeSettings("127.0.0.1", server.port());
		ConnectionManager cm(settings, this);
		cm.init();
		cm.reconnectToHost();
		QVERIFY(cm.isConnected());

		cm.write("test\n");
		QVERIFY(server.awaitReceived("test\n", 2000));
		QVERIFY(server.receivedContains("test\n"));
	}

	void connection_refused()
	{
		auto *settings = makeSettings("127.0.0.1", 1);
		ConnectionManager cm(settings, this);
		QSignalSpy failSpy(&cm, &ConnectionManager::connectionFailed);

		cm.init();
		cm.reconnectToHost();

		QVERIFY(!cm.isConnected());
		QCOMPARE(failSpy.count(), 1);
	}

	void reset_disconnects()
	{
		TestServerMock server(this);
		QVERIFY(server.listen());

		auto *settings = makeSettings("127.0.0.1", server.port());
		ConnectionManager cm(settings, this);
		cm.init();
		cm.reconnectToHost();
		QVERIFY(cm.isConnected());

		QSignalSpy writeSpy(&cm, &ConnectionManager::dataWasWritten);
		cm.reset();

		QVERIFY(!cm.isConnected());
		QCOMPARE(writeSpy.count(), 1);
		QCOMPARE(writeSpy.at(0).at(0).toInt(), -1);
	}

	void write_when_disconnected()
	{
		QSettings s(QSettings::IniFormat, QSettings::UserScope, "trik_test", "gamepad_write_test", this);
		s.setValue("gamepadIp", "127.0.0.1");
		s.setValue("gamepadPort", 4444);

		ConnectionManager cm(&s, this);
		cm.init();

		QSignalSpy writeSpy(&cm, &ConnectionManager::dataWasWritten);
		cm.write("test\n");

		QVERIFY(writeSpy.count() >= 1);
	}
};

QTEST_MAIN(TestConnectionManager)
#include "testConnectionManager.moc"