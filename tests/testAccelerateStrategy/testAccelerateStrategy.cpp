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

#include "accelerateStrategy.h"

class TestAccelerateStrategy : public QObject
{
	Q_OBJECT

private slots:
	void press_W_immediate()
	{
		AccelerateStrategy s(300, this);
		QSignalSpy spy(&s, &Strategy::commandPrepared);

		QKeyEvent press(QEvent::KeyPress, Qt::Key_W, Qt::NoModifier);
		s.processEvent(&press);

		// Wait for one timer tick to get first command
		QTest::qWait(350);
		QVERIFY(spy.count() >= 1);
		// First tick adds 10, so value should be 10
		QCOMPARE(spy.at(0).at(0).toString(), QString("pad 1 0 10 \n"));
	}

	void hold_W_ramps_up()
	{
		AccelerateStrategy s(300, this);
		QSignalSpy spy(&s, &Strategy::commandPrepared);

		QKeyEvent press(QEvent::KeyPress, Qt::Key_W, Qt::NoModifier);
		s.processEvent(&press);

		// Wait for ~1 second = ~3 ticks, values should increase
		QTest::qWait(1100);

		QVERIFY(spy.count() >= 3);
		int v1 = spy.at(0).at(0).toString().section(' ', 3, 3).trimmed().toInt();
		int vLast = spy.last().at(0).toString().section(' ', 3, 3).trimmed().toInt();
		QVERIFY(vLast > v1);
	}

	void hold_W_clamps_at_100()
	{
		AccelerateStrategy s(300, this);
		QSignalSpy spy(&s, &Strategy::commandPrepared);

		QKeyEvent press(QEvent::KeyPress, Qt::Key_W, Qt::NoModifier);
		s.processEvent(&press);

		// Wait for ~3 seconds = ~10 ticks, value should be clamped at 100
		QTest::qWait(3200);

		QVERIFY(spy.count() >= 1);
		for (int i = 0; i < spy.count(); ++i) {
			int y = spy.at(i).at(0).toString().section(' ', 3, 3).trimmed().toInt();
			QVERIFY2(y <= 100, QString("Value %1 exceeds 100 at tick %2").arg(y).arg(i).toLatin1());
			QVERIFY2(y >= -100, QString("Value %1 below -100 at tick %2").arg(y).arg(i).toLatin1());
		}
	}

	void release_W_after_hold()
	{
		AccelerateStrategy s(300, this);
		QSignalSpy spy(&s, &Strategy::commandPrepared);

		QKeyEvent press(QEvent::KeyPress, Qt::Key_W, Qt::NoModifier);
		s.processEvent(&press);
		QTest::qWait(500);

		QKeyEvent release(QEvent::KeyRelease, Qt::Key_W, Qt::NoModifier);
		s.processEvent(&release);

		// After release, stop timer fires after 2*speed+100 = 700ms
		QTest::qWait(800);
		QVERIFY(spy.count() >= 2);
		QCOMPARE(spy.last().at(0).toString(), QString("pad 1 up\n"));
	}

	void press_btn3()
	{
		AccelerateStrategy s(300, this);
		QSignalSpy spy(&s, &Strategy::commandPrepared);

		QKeyEvent press(QEvent::KeyPress, Qt::Key_3, Qt::NoModifier);
		s.processEvent(&press);

		QCOMPARE(spy.count(), 1);
		QCOMPARE(spy.at(0).at(0).toString(), QString("btn 3\n"));
	}

	void release_unpressed_key()
	{
		AccelerateStrategy s(300, this);
		QSignalSpy spy(&s, &Strategy::commandPrepared);

		QKeyEvent release(QEvent::KeyRelease, Qt::Key_W, Qt::NoModifier);
		s.processEvent(&release);

		QTest::qWait(350);
		QCOMPARE(spy.count(), 0);
	}

	void reset_clears_state()
	{
		AccelerateStrategy s(300, this);
		QSignalSpy spy(&s, &Strategy::commandPrepared);

		QKeyEvent press(QEvent::KeyPress, Qt::Key_W, Qt::NoModifier);
		s.processEvent(&press);
		QTest::qWait(500);
		QVERIFY(spy.count() >= 1);

		s.reset();
		spy.clear();

		// Wait to ensure no further emissions
		QTest::qWait(1000);
		QCOMPARE(spy.count(), 0);
	}

	void non_gamepad_key_ignored()
	{
		AccelerateStrategy s(300, this);
		QSignalSpy spy(&s, &Strategy::commandPrepared);

		QKeyEvent press(QEvent::KeyPress, Qt::Key_Escape, Qt::NoModifier);
		s.processEvent(&press);

		QTest::qWait(350);
		QCOMPARE(spy.count(), 0);
	}

	void setSpeed_changes_tick_rate()
	{
		AccelerateStrategy s(300, this);
		s.setSpeed(100);
		QSignalSpy spy(&s, &Strategy::commandPrepared);

		QKeyEvent press(QEvent::KeyPress, Qt::Key_W, Qt::NoModifier);
		s.processEvent(&press);

		// With speed=100, 3 ticks in 300ms => value should be 30
		QTest::qWait(350);

		QVERIFY(spy.count() >= 1);
		int lastY = spy.last().at(0).toString().section(' ', 3, 3).trimmed().toInt();
		QVERIFY(lastY >= 30);
	}

	void auto_repeat_key_ignored()
	{
		AccelerateStrategy s(300, this);
		QSignalSpy spy(&s, &Strategy::commandPrepared);

		QKeyEvent press(QEvent::KeyPress, Qt::Key_W, Qt::NoModifier);
		s.processEvent(&press);
		QTest::qWait(350);
		int afterFirstPress = spy.count();
		QVERIFY(afterFirstPress >= 1);

		QKeyEvent autoRepeat(QEvent::KeyPress, Qt::Key_W, Qt::NoModifier, QString(), true);
		s.processEvent(&autoRepeat);

		QTest::qWait(350);
		QCOMPARE(spy.count(), afterFirstPress + 1);
	}
};

QTEST_MAIN(TestAccelerateStrategy)
#include "testAccelerateStrategy.moc"