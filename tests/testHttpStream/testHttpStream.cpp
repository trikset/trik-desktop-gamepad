/* Copyright 2026 Iakov Kirilenko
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

// HttpStream integration tests — TDD red phase
// Tests verify connect, HTTP protocol, data streaming, and error handling.
//
// Uses a MockHttpServer (QTcpServer on ephemeral port) that speaks raw HTTP.
//
// NOTE: HttpStream class does not exist yet — this file is the red phase.
// Forward declarations let the tests compile against the expected interface;
// testHttpStream.cpp will fail to link until HttpStream is implemented.

#include <QtTest>
#include <QtNetwork/QTcpServer>

#include "../testMessageHandler.h"
#include <QtNetwork/QTcpSocket>
#include <QSignalSpy>
#include <QTimer>
#include <QEventLoop>
#include <QByteArray>
#include <QIODevice>

#include "httpStream.h"

// ============================================================
// MockHttpServer — lightweight HTTP server on localhost
// Accepts one client, stores the raw request, and sends a
// configurable HTTP response.
// ============================================================
class MockHttpServer : public QObject
{
	Q_OBJECT
public:
	explicit MockHttpServer(QObject *parent = nullptr)
		: QObject(parent)
	{
		connect(&mServer, &QTcpServer::newConnection, this, &MockHttpServer::onNewConnection);
		mServer.listen(QHostAddress::LocalHost, 0);
	}

	quint16 port() const
	{
		return mServer.serverPort();
	}

	// Block until a client connects, or timeout.
	bool awaitConnection(int timeoutMs = 3000)
	{
		QEventLoop loop;
		QTimer timer;
		timer.setSingleShot(true);
		connect(&timer, &QTimer::timeout, &loop, &QEventLoop::quit);
		connect(this, &MockHttpServer::clientConnected, &loop, &QEventLoop::quit);
		timer.start(timeoutMs);
		loop.exec();
		return mClient != nullptr;
	}

	// The raw HTTP request received from the client.
	QByteArray request() const
	{
		return mRequest;
	}

	// Set the HTTP response the server will send on next connection.
	void setResponse(const QByteArray &head, const QByteArray &body = QByteArray())
	{
		mResponseHead = head;
		mResponseBody = body;
	}

	// Disconnect the client.
	void closeClient()
	{
		if (mClient)
			mClient->disconnectFromHost();
	}

signals:
	void clientConnected();

private slots:
	void onNewConnection()
	{
		mClient = mServer.nextPendingConnection();

		connect(mClient, &QTcpSocket::readyRead, this, [this]() {
			mRequest.append(mClient->readAll());

			// If we have a buffered response, send it as soon as the request arrives.
			// The client may send headers followed by more data; send response after
			// a short defer so the full HTTP request line arrives first.
			if (!mResponseHead.isEmpty() && !mResponseSent) {
				mResponseSent = true;
				QTimer::singleShot(10, this, [this]() {
					mClient->write(mResponseHead);
					mClient->write(mResponseBody);
				});
			}
		});

		emit clientConnected();
	}

private:
	QTcpServer mServer;
	QTcpSocket *mClient = nullptr;
	QByteArray mRequest;
	QByteArray mResponseHead;
	QByteArray mResponseBody;
	bool mResponseSent = false;
};

// ============================================================
// Standard HTTP test response (MJPEG-style multipart)
// ============================================================
const QByteArray kHttpHead200 = "HTTP/1.1 200 OK\r\n"
				"Content-Type: multipart/x-mixed-replace; boundary=--testboundary\r\n"
				"\r\n";

const QByteArray kHttpBody = QByteArray("----testboundary\r\n"
					"Content-Type: image/jpeg\r\n"
					"Content-Length: 100\r\n"
					"\r\n")
                             + QByteArray(100, 'J') + QByteArray("\r\n----testboundary--\r\n");

const QByteArray kHttpHead404 = "HTTP/1.1 404 Not Found\r\n"
				"Content-Type: text/plain\r\n"
				"Content-Length: 13\r\n"
				"\r\n"
				"404 Not Found\n";

// ============================================================
// Test fixture
// ============================================================
class testHttpStream : public QObject
{
	Q_OBJECT

private slots:
	// ---- Connection tests ----

	// Creating HttpStream should not crash.
	void init_createsInstance()
	{
		HttpStream hs(this);
		QVERIFY(!hs.isConnected());
	}

	// connectToHost on a live server should emit connected().
	void connectToHost_emitsConnected()
	{
		MockHttpServer server(this);
		server.setResponse(kHttpHead200, kHttpBody);

		HttpStream hs(this);
		QSignalSpy spy(&hs, &HttpStream::connected);
		hs.connectToHost("127.0.0.1", server.port());
		QTRY_VERIFY(spy.size() >= 1);
		QVERIFY(hs.isConnected());
	}

	// connectToHost to an unresponsive port should timeout and emit error().
	void connectToHost_timeout_emitsError()
	{
		// Use a port that accepts TCP (no RST) but never sends anything.
		// A bound QTcpServer with no further action acts as a black hole.
		QTcpServer blackHole;
		QVERIFY(blackHole.listen(QHostAddress::LocalHost, 0));
		quint16 port = blackHole.serverPort();

		HttpStream hs(this);
		QSignalSpy spy(&hs, &HttpStream::error);
		hs.connectToHost("127.0.0.1", port);
		QTRY_VERIFY(spy.size() >= 1);
	}

	// connectToHost to a closed port should emit error().
	void connectToHost_refused_emitsError()
	{
		// Bind a port, then close — no listener.
		QTcpServer blocker;
		QVERIFY(blocker.listen(QHostAddress::LocalHost, 0));
		quint16 port = blocker.serverPort();
		blocker.close();

		HttpStream hs(this);
		QSignalSpy spy(&hs, &HttpStream::error);
		hs.connectToHost("127.0.0.1", port);
		QTRY_VERIFY(spy.size() >= 1);
		QVERIFY(!hs.isConnected());
	}

	// ---- HTTP protocol tests ----

	// Sends a valid HTTP GET request for /.
	void sendsCorrectHttpGetRequest()
	{
		MockHttpServer server(this);
		server.setResponse(kHttpHead200, kHttpBody);

		HttpStream hs(this);
		hs.connectToHost("127.0.0.1", server.port());
		QTRY_VERIFY(server.awaitConnection(1000));
		QTRY_VERIFY(server.request().size() > 0);

		QByteArray req = server.request();
		QVERIFY(req.startsWith("GET /?action=stream HTTP/1.1"));
		QVERIFY(req.contains("Host: 127.0.0.1"));
	}

	// Parses the HTTP response head and emits responseHeadParsed.
	void parsesHttpResponseHead()
	{
		MockHttpServer server(this);
		server.setResponse(kHttpHead200, kHttpBody);

		HttpStream hs(this);
		QSignalSpy spy(&hs, &HttpStream::responseHeadParsed);
		hs.connectToHost("127.0.0.1", server.port());
		QTRY_VERIFY(spy.size() >= 1);

		int statusCode = spy.at(0).at(0).toInt();
		QCOMPARE(statusCode, 200);
	}

	// Detects Content-Type from the response head and includes it in the signal.
	void detectsContentType()
	{
		MockHttpServer server(this);
		server.setResponse(kHttpHead200, kHttpBody);

		HttpStream hs(this);
		QSignalSpy spy(&hs, &HttpStream::responseHeadParsed);
		hs.connectToHost("127.0.0.1", server.port());
		QTRY_VERIFY(spy.size() >= 1);

		QString contentType = spy.at(0).at(1).toString();
		QVERIFY(contentType.contains("multipart/x-mixed-replace"));
	}

	// Detects the boundary from the Content-Type header.
	void detectsBoundary()
	{
		MockHttpServer server(this);
		server.setResponse(kHttpHead200, kHttpBody);

		HttpStream hs(this);
		QSignalSpy spy(&hs, &HttpStream::responseHeadParsed);
		hs.connectToHost("127.0.0.1", server.port());
		QTRY_VERIFY(spy.size() >= 1);

		QString boundary = spy.at(0).at(2).toString();
		QCOMPARE(boundary, "--testboundary");
	}

	// Non-200 status code should emit error().
	void non200Status_emitsError()
	{
		MockHttpServer server(this);
		server.setResponse(kHttpHead404);

		HttpStream hs(this);
		QSignalSpy errSpy(&hs, &HttpStream::error);
		hs.connectToHost("127.0.0.1", server.port());
		QTRY_VERIFY(errSpy.size() >= 1);

		// The error message should mention the status code.
		QString msg = errSpy.at(0).at(0).toString();
		QVERIFY(msg.contains("404"));
	}

	// ---- Data tests ----

	// The body() QIODevice should contain the response body after parsing.
	void receivesBodyData()
	{
		MockHttpServer server(this);
		server.setResponse(kHttpHead200, kHttpBody);

		HttpStream hs(this);
		hs.connectToHost("127.0.0.1", server.port());
		QSignalSpy spy(&hs, &HttpStream::responseHeadParsed);
		QTRY_VERIFY(spy.size() >= 1);

		QIODevice *body = hs.body();
		QVERIFY(body != nullptr);
		QTRY_VERIFY(body->bytesAvailable() >= kHttpBody.size());
		QByteArray data = body->readAll();
		QVERIFY(data.contains("--testboundary"));
	}

	// bodyReady() is emitted when new body data arrives.
	void emitsBodyDataOnReadyRead()
	{
		MockHttpServer server(this);
		server.setResponse(kHttpHead200, kHttpBody);

		HttpStream hs(this);
		QSignalSpy headSpy(&hs, &HttpStream::responseHeadParsed);
		QSignalSpy bodySpy(&hs, &HttpStream::bodyReady);
		hs.connectToHost("127.0.0.1", server.port());
		QTRY_VERIFY(headSpy.size() >= 1);

		QTRY_VERIFY(bodySpy.size() >= 1);
	}

	// abort() should disconnect immediately.
	void abort_stopsConnection()
	{
		MockHttpServer server(this);
		server.setResponse(kHttpHead200, kHttpBody);

		HttpStream hs(this);
		QSignalSpy spy(&hs, &HttpStream::connected);
		hs.connectToHost("127.0.0.1", server.port());
		QTRY_VERIFY(spy.size() >= 1);

		QSignalSpy discSpy(&hs, &HttpStream::disconnected);
		hs.abort();
		QTRY_VERIFY(discSpy.size() >= 1);
		QVERIFY(!hs.isConnected());
	}

	// close() should disconnect cleanly and emit disconnected().
	void close_emitsDisconnected()
	{
		MockHttpServer server(this);
		server.setResponse(kHttpHead200, kHttpBody);

		HttpStream hs(this);
		QSignalSpy connSpy(&hs, &HttpStream::connected);
		hs.connectToHost("127.0.0.1", server.port());
		QTRY_VERIFY(connSpy.size() >= 1);

		QSignalSpy discSpy(&hs, &HttpStream::disconnected);
		hs.close();
		QTRY_VERIFY(discSpy.size() >= 1);
		QVERIFY(!hs.isConnected());
	}

	// ---- Stream behavior ----

	// After disconnect, reconnect should work.
	void reconnect_restartsConnection()
	{
		MockHttpServer server(this);
		server.setResponse(kHttpHead200, kHttpBody);

		HttpStream hs(this);
		QSignalSpy connSpy(&hs, &HttpStream::connected);
		hs.connectToHost("127.0.0.1", server.port());
		QTRY_VERIFY(connSpy.size() >= 1);

		// Disconnect server-side.
		server.closeClient();
		QSignalSpy discSpy(&hs, &HttpStream::disconnected);
		QTRY_VERIFY(discSpy.size() >= 1);

		// Reconnect.
		connSpy.clear();
		hs.connectToHost("127.0.0.1", server.port());
		QTRY_VERIFY(connSpy.size() >= 1);
		QVERIFY(hs.isConnected());
	}

	// Calling connectToHost while already connected should restart.
	void multipleConnectCalls_restarts()
	{
		MockHttpServer server1(this);
		server1.setResponse(kHttpHead200, kHttpBody);

		HttpStream hs(this);
		QSignalSpy connSpy(&hs, &HttpStream::connected);
		hs.connectToHost("127.0.0.1", server1.port());
		QTRY_VERIFY(connSpy.size() >= 1);

		// Connect to a different server.
		MockHttpServer server2(this);
		server2.setResponse(kHttpHead200, kHttpBody);

		QSignalSpy discSpy(&hs, &HttpStream::disconnected);
		connSpy.clear();
		hs.connectToHost("127.0.0.1", server2.port());

		// Should disconnect from server1 and connect to server2.
		QTRY_VERIFY(discSpy.size() >= 1);
		QTRY_VERIFY(connSpy.size() >= 1);
		QVERIFY(hs.isConnected());
	}
};

QTEST_MAIN(testHttpStream)
#include "testHttpStream.moc"
