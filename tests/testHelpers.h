#pragma once
#include <QtGui/QKeyEvent>
#include <memory>
#include "../testMessageHandler.h"

namespace TestHelpers {

inline std::unique_ptr<QKeyEvent> pressKey(Qt::Key key, bool autorep = false)
{
	return std::make_unique<QKeyEvent>(QEvent::KeyPress, key, Qt::NoModifier, QString(), autorep);
}

inline std::unique_ptr<QKeyEvent> releaseKey(Qt::Key key, bool autorep = false)
{
	return std::make_unique<QKeyEvent>(QEvent::KeyRelease, key, Qt::NoModifier, QString(), autorep);
}

} // namespace TestHelpers
