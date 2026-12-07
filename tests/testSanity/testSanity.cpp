#include <QtTest>
#include "gamepadForm.h"

class TestSanity : public QObject
{
    Q_OBJECT
private slots:
    void testSanity() {
        GamepadForm form;
    }
};

QTEST_MAIN(TestSanity)
#include "testSanity.moc"
