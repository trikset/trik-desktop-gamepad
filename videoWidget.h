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

#pragma once

#include <QImage>
#include <QLabel>
#include <QList>
#include <QMovie>
#include <QPixmap>
#include <QWidget>

#include "videoController.h"

/// Custom QWidget that paints video frames with FIT mode, status overlays and FPS counter.
class VideoWidget : public QWidget
{
	Q_OBJECT
	Q_DISABLE_COPY(VideoWidget)

public:
	explicit VideoWidget(QWidget *parent = nullptr);
	QSize minimumSizeHint() const override;
	QImage lastFrame() const;

public slots:
	void showFrame(const QImage &frame);
	void setStatus(VideoStatus status);

signals:
	void frameUpdated();

protected:
	void paintEvent(QPaintEvent *event) override;

private:
	void updateFps();
	void drawFpsCounter(QPainter &painter);

	QImage mCurrentFrame;
	VideoStatus mStatus {VideoStatus::DISABLED};
	QList<qint64> mFrameTimestamps;
	double mFps {};
	QMovie *mLoadingMovie; // Has ownership
	QLabel *mLoadingLabel; // Has ownership
	QPixmap mNoVideoPixmap;
};
