#include <QTest>
#include "core/InputDeviceScanner.hpp"

class TestInputDeviceScanner : public QObject {
    Q_OBJECT

private slots:
    void findTouchDevice_returnsStringPath()
    {
        // On dev VM there may or may not be a touchscreen.
        // Just verify the function runs without crashing and returns a QString.
        QString result = oap::InputDeviceScanner::findTouchDevice();
        // result is either empty (no touchscreen) or a /dev/input/eventN path
        if (!result.isEmpty()) {
            QVERIFY(result.startsWith("/dev/input/event"));
        }
    }

    void listInputDevices_returnsVector()
    {
        auto devices = oap::InputDeviceScanner::listInputDevices();
        // Should return some devices on any Linux system
        // Each entry has path and name
        for (const auto& dev : devices) {
            QVERIFY(dev.path.startsWith("/dev/input/event"));
            // name may be empty if permission denied, that's ok
        }
    }

    void singleTouchPanelClassification_data()
    {
        QTest::addColumn<bool>("absXY");
        QTest::addColumn<bool>("relXY");
        QTest::addColumn<bool>("btnTouch");
        QTest::addColumn<bool>("btnLeft");
        QTest::addColumn<bool>("toolPen");
        QTest::addColumn<bool>("propPointer");
        QTest::addColumn<bool>("expected");

        //                                  abs    rel    touch  left   pen    pointer
        QTest::newRow("ar1100-mouse")    << true  << false << false << true  << false << false << true;
        QTest::newRow("single-touch")    << true  << false << true  << false << false << false << true;
        QTest::newRow("ordinary-mouse")  << false << true  << false << true  << false << false << false;
        QTest::newRow("touchpad")        << true  << false << true  << true  << false << true  << false;
        QTest::newRow("pen-tablet")      << true  << false << true  << false << true  << false << false;
        QTest::newRow("gamepad")         << true  << false << false << false << false << false << false;
    }

    void singleTouchPanelClassification()
    {
        QFETCH(bool, absXY);
        QFETCH(bool, relXY);
        QFETCH(bool, btnTouch);
        QFETCH(bool, btnLeft);
        QFETCH(bool, toolPen);
        QFETCH(bool, propPointer);
        QFETCH(bool, expected);
        QCOMPARE(oap::InputDeviceScanner::isSingleTouchPanel(
                     {absXY, relXY, btnTouch, btnLeft, toolPen, propPointer}),
                 expected);
    }

    void multiTouchPanelPreferredOverSingleTouch()
    {
        const oap::InputDeviceScanner::DeviceInfo keyboard{"/dev/input/event0", "kbd", false, false};
        const oap::InputDeviceScanner::DeviceInfo single{"/dev/input/event1", "AR1100", false, true};
        const oap::InputDeviceScanner::DeviceInfo multi{"/dev/input/event2", "MT", true, false};

        using Scanner = oap::InputDeviceScanner;
        QCOMPARE(Scanner::selectTouchDevice({keyboard, single, multi}), multi.path);
        QCOMPARE(Scanner::selectTouchDevice({keyboard, single}), single.path);
        QVERIFY(Scanner::selectTouchDevice({keyboard}).isEmpty());
    }
};

QTEST_MAIN(TestInputDeviceScanner)
#include "test_input_device_scanner.moc"
