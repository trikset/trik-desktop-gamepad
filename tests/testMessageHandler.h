#pragma once

#ifndef Q_OS_WIN

#	include <QtMessageHandler>
#	include <QString>

/// Static initializer that installs the IBus/Wayland QSocketNotifier false-positive
/// suppression before QApplication construction in test binaries. Identical logic
/// to the handler in main.cpp — only suppresses on Wayland, only the two known
/// false-positive messages from the IBus input context plugin.
namespace {
struct SuppressWaylandQsocketNotifier {
	SuppressWaylandQsocketNotifier()
	{
		qInstallMessageHandler([](QtMsgType type, const QMessageLogContext &ctx, const QString &msg) {
			Q_UNUSED(ctx);
			static bool wayland = qEnvironmentVariableIsSet("WAYLAND_DISPLAY")
			                      || qEnvironmentVariable("XDG_SESSION_TYPE") == "wayland";
			static int qsocketNotifierSuppressed = 0;
			if ((type == QtWarningMsg || type == QtFatalMsg) && wayland
			        && (msg.contains("socket notifiers cannot be enabled from another thread")
			                || msg.contains("Can only be used with threads started with QThread"))
			        && qsocketNotifierSuppressed++ == 0) {
				return; // suppress only the first occurrence
			}
			fprintf(stderr, "%s\n", qPrintable(msg));
		});
	}
} suppressWaylandQsocketNotifier;
}

#endif // Q_OS_WIN
