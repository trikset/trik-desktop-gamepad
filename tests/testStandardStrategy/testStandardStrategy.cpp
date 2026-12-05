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
#include <QKeyEvent>

#include "standardStrategy.h"

class TestStandardStrategy : public QObject
{
	Q_OBJECT

private slots:
	void press_W()
	{
		StandardStrategy s(this);
		QSignalSpy spy(&s, &Strategy::commandPrepared);

		QKeyEvent press(QEvent::KeyPress, Qt::Key_W, Qt::NoModifier);
		s.processEvent(&press);

		QCOMPARE(spy.count(), 1);
		QCOMPARE(spy.at(0).at(0).toString(), QString("pad 1 0 100 \n"));
	}

	void press_S()
	{
		StandardStrategy s(this);
		QSignalSpy spy(&s, &Strategy::commandPrepared);

		QKeyEvent press(QEvent::KeyPress, Qt::Key_S, Qt::NoModifier);
		s.processEvent(&press);

		QCOMPARE(spy.count(), 1);
		QCOMPARE(spy.at(0).at(0).toString(), QString("pad 1 0 -100 \n"));
	}

	void press_A()
	{
		StandardStrategy s(this);
		QSignalSpy spy(&s, &Strategy::commandPrepared);

		QKeyEvent press(QEvent::KeyPress, Qt::Key_A, Qt::NoModifier);
		s.processEvent(&press);

		QCOMPARE(spy.count(), 1);
		QCOMPARE(spy.at(0).at(0).toString(), QString("pad 1 -100 0 \n"));
	}

	void press_D()
	{
		StandardStrategy s(this);
		QSignalSpy spy(&s, &Strategy::commandPrepared);

		QKeyEvent press(QEvent::KeyPress, Qt::Key_D, Qt::NoModifier);
		s.processEvent(&press);

		QCOMPARE(spy.count(), 1);
		QCOMPARE(spy.at(0).at(0).toString(), QString("pad 1 100 0 \n"));
	}

	void press_W_plus_D_diagonal()
	{
		StandardStrategy s(this);
		QSignalSpy spy(&s, &Strategy::commandPrepared);

		QKeyEvent pressW(QEvent::KeyPress, Qt::Key_W, Qt::NoModifier);
		QKeyEvent pressD(QEvent::KeyPress, Qt::Key_D, Qt::NoModifier);
		s.processEvent(&pressW);
		s.processEvent(&pressD);

		QVERIFY(spy.count() >= 1);
		QCOMPARE(spy.last().at(0).toString(), QString("pad 1 100 100 \n"));
	}

	void press_W_plus_A_cancel_X()
	{
		StandardStrategy s(this);
		QSignalSpy spy(&s, &Strategy::commandPrepared);

		QKeyEvent pressW(QEvent::KeyPress, Qt::Key_W, Qt::NoModifier);
		QKeyEvent pressA(QEvent::KeyPress, Qt::Key_A, Qt::NoModifier);
		s.processEvent(&pressW);
		s.processEvent(&pressA);

		// W+A = diagonal up-left: X=-100, Y=100
		QVERIFY(spy.count() >= 1);
		QCOMPARE(spy.last().at(0).toString(), QString("pad 1 -100 100 \n"));
	}

	void press_W_plus_S_cancel_Y()
	{
		StandardStrategy s(this);
		QSignalSpy spy(&s, &Strategy::commandPrepared);

		QKeyEvent pressW(QEvent::KeyPress, Qt::Key_W, Qt::NoModifier);
		QKeyEvent pressS(QEvent::KeyPress, Qt::Key_S, Qt::NoModifier);
		s.processEvent(&pressW);
		s.processEvent(&pressS);

		// W+S cancel Y to 0, both axes 0 => no command emitted (pad stops)
		// Only the initial W press emitted a command
		QCOMPARE(spy.count(), 1);
	}

	void release_W_pad1()
	{
		StandardStrategy s(this);
		QSignalSpy spy(&s, &Strategy::commandPrepared);

		QKeyEvent press(QEvent::KeyPress, Qt::Key_W, Qt::NoModifier);
		QKeyEvent release(QEvent::KeyRelease, Qt::Key_W, Qt::NoModifier);
		s.processEvent(&press);
		s.processEvent(&release);

		QVERIFY(spy.count() >= 2);
		QCOMPARE(spy.last().at(0).toString(), QString("pad 1 up\n"));
	}

	void release_Right_pad2()
	{
		StandardStrategy s(this);
		QSignalSpy spy(&s, &Strategy::commandPrepared);

		QKeyEvent press(QEvent::KeyPress, Qt::Key_Right, Qt::NoModifier);
		QKeyEvent release(QEvent::KeyRelease, Qt::Key_Right, Qt::NoModifier);
		s.processEvent(&press);
		s.processEvent(&release);

		QVERIFY(spy.count() >= 2);
		QCOMPARE(spy.last().at(0).toString(), QString("pad 2 up\n"));
	}

	void press_btn1()
	{
		StandardStrategy s(this);
		QSignalSpy spy(&s, &Strategy::commandPrepared);

		QKeyEvent press(QEvent::KeyPress, Qt::Key_1, Qt::NoModifier);
		s.processEvent(&press);

		QCOMPARE(spy.count(), 1);
		QCOMPARE(spy.at(0).at(0).toString(), QString("btn 1\n"));
	}

	void press_btn1_plus_btn5()
	{
		StandardStrategy s(this);
		QSignalSpy spy(&s, &Strategy::commandPrepared);

		QKeyEvent press1(QEvent::KeyPress, Qt::Key_1, Qt::NoModifier);
		QKeyEvent press5(QEvent::KeyPress, Qt::Key_5, Qt::NoModifier);
		s.processEvent(&press1);
		s.processEvent(&press5);

		QVERIFY(spy.count() >= 2);
		QStringList commands;
		for (int i = 0; i < spy.count(); ++i) {
			commands << spy.at(i).at(0).toString();
		}
		QVERIFY(commands.contains("btn 1\n"));
		QVERIFY(commands.contains("btn 5\n"));
	}

	void non_gamepad_key_ignored()
	{
		StandardStrategy s(this);
		QSignalSpy spy(&s, &Strategy::commandPrepared);

		QKeyEvent press(QEvent::KeyPress, Qt::Key_Escape, Qt::NoModifier);
		s.processEvent(&press);

		QCOMPARE(spy.count(), 0);
	}

	void reset_clears_state()
	{
		StandardStrategy s(this);
		QSignalSpy spy(&s, &Strategy::commandPrepared);

		QKeyEvent press(QEvent::KeyPress, Qt::Key_W, Qt::NoModifier);
		s.processEvent(&press);
		QVERIFY(spy.count() >= 1);

		s.reset();

		QKeyEvent release(QEvent::KeyRelease, Qt::Key_W, Qt::NoModifier);
		spy.clear();
		s.processEvent(&release);

		QCOMPARE(spy.count(), 0);
	}

	void release_unpressed_key()
	{
		StandardStrategy s(this);
		QSignalSpy spy(&s, &Strategy::commandPrepared);

		QKeyEvent release(QEvent::KeyRelease, Qt::Key_W, Qt::NoModifier);
		s.processEvent(&release);

		QCOMPARE(spy.count(), 0);
	}
};

QTEST_MAIN(TestStandardStrategy)
#include "testStandardStrategy.moc"