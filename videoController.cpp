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

#include "videoController.h"

#include <QImage>

VideoController::VideoController(QObject *parent)
	: QObject(parent)
	, mRetryTimer(new QTimer(this))
	, mTimeoutTimer(new QTimer(this))
	, mHttpStream(new HttpStream(this))
	, mParser(new MjpegParser(this))
{
	mRetryTimer->setSingleShot(true);
	mTimeoutTimer->setSingleShot(true);

	connect(mRetryTimer, &QTimer::timeout, this, &VideoController::onRetryTimeout);
	connect(mTimeoutTimer, &QTimer::timeout, this, &VideoController::onTimeoutTimeout);

	connect(mHttpStream, &HttpStream::connected, this, &VideoController::onHttpConnected);
	connect(mHttpStream, &HttpStream::error, this, &VideoController::onHttpError);
	connect(mHttpStream, &HttpStream::responseHeadParsed, this, &VideoController::onResponseHeadParsed);
	connect(mHttpStream, &HttpStream::bodyReady, this, &VideoController::onBodyReady);
	connect(mParser, &MjpegParser::frameReady, this, &VideoController::onFrameData);
}

VideoController::~VideoController() = default;

VideoStatus VideoController::status() const
{
	return mStatus;
}

void VideoController::setUrl(const QString &host, quint16 port)
{
	mHost = host;
	mPort = port;

	if (mStatus != VideoStatus::DISABLED) {
		Q_EMIT abortConnection();
	}

	mRetryTimer->stop();
	mStatus = VideoStatus::LOADING;
	Q_EMIT statusChanged(VideoStatus::LOADING);
	Q_EMIT startConnection();
	mTimeoutTimer->start(mTimeoutInterval);
}

void VideoController::startStream()
{
	mHttpStream->connectToHost(mHost, mPort);
	mTimeoutTimer->start(mTimeoutInterval);
}

void VideoController::setRetryInterval(int ms)
{
	mRetryInterval = ms;
}

void VideoController::setTimeoutInterval(int ms)
{
	mTimeoutInterval = ms;
}

void VideoController::onConnected()
{
	mRetryTimer->stop();
	mTimeoutTimer->stop();
	setStatus(VideoStatus::PLAYING);
}

void VideoController::onStreamError(const QString &message)
{
	Q_EMIT error(message);
	setStatus(VideoStatus::RECONNECTING);
	mRetryTimer->start(mRetryInterval);
	mTimeoutTimer->start(mTimeoutInterval);
}

void VideoController::onControlConnected()
{
	if (mStatus == VideoStatus::PLAYING) {
		return;
	}

	mRetryTimer->stop();
	setStatus(VideoStatus::LOADING);
	mTimeoutTimer->start(mTimeoutInterval);
}

void VideoController::abort()
{
	mRetryTimer->stop();
	mTimeoutTimer->stop();
	mHttpStream->abort();
	setStatus(VideoStatus::DISABLED);
}

void VideoController::setStatus(VideoStatus newStatus)
{
	if (mStatus != newStatus) {
		mStatus = newStatus;
		Q_EMIT statusChanged(newStatus);
	}
}

void VideoController::onRetryTimeout()
{
	Q_EMIT startConnection();
	mTimeoutTimer->start(mTimeoutInterval);
}

void VideoController::onTimeoutTimeout()
{
	mRetryTimer->stop();
	setStatus(VideoStatus::UNAVAILABLE);
}

// --- HTTP stream handlers ---

void VideoController::onHttpConnected()
{
	mTimeoutTimer->stop();
	setStatus(VideoStatus::PLAYING);
}

void VideoController::onHttpError(const QString &message)
{
	onStreamError(message);
}

void VideoController::onResponseHeadParsed(int statusCode, const QString &contentType, const QString &boundary)
{
	Q_UNUSED(statusCode)
	Q_UNUSED(contentType)
	mParser->setBoundary(boundary.toUtf8());
}

void VideoController::onBodyReady()
{
	mParser->setDevice(mHttpStream->body());
	mParser->start();
}

void VideoController::onFrameData(const QByteArray &jpegData)
{
	QImage frame;
	if (frame.loadFromData(jpegData)) {
		mLastFrame = frame;
		Q_EMIT frameReady(frame);
	}
}
