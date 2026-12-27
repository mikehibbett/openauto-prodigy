#pragma once

#include <QString>
#include <QVector>

namespace oap {

class InputDeviceScanner {
public:
    struct DeviceInfo {
        QString path;   // e.g. "/dev/input/event4"
        QString name;   // e.g. "DFRobot USB Multi Touch"
        bool isTouchscreen = false;  // has INPUT_PROP_DIRECT
        bool isSingleTouch = false;  // absolute single-contact panel, see below
    };

    /// Capabilities that identify a single-touch panel whose driver does not
    /// set INPUT_PROP_DIRECT.
    struct Capabilities {
        bool absXY = false;        // ABS_X and ABS_Y
        bool relXY = false;        // REL_X or REL_Y
        bool btnTouch = false;     // BTN_TOUCH
        bool btnLeft = false;      // BTN_LEFT
        bool toolPen = false;      // BTN_TOOL_PEN
        bool propPointer = false;  // INPUT_PROP_POINTER (touchpads)
    };

    /// True for an absolute device with a contact key that is not a pen tablet,
    /// touchpad or relative mouse. Covers resistive controllers such as the
    /// Microchip AR1100, including its default absolute-mouse mode.
    static bool isSingleTouchPanel(const Capabilities& caps);

    /// Pick the touch device: the first INPUT_PROP_DIRECT touchscreen, else the
    /// first single-touch panel. Empty string if there is neither.
    static QString selectTouchDevice(const QVector<DeviceInfo>& devices);

    /// Scan /dev/input/event0..event31 and return info for each accessible device.
    static QVector<DeviceInfo> listInputDevices();

    /// Scan and return selectTouchDevice()'s choice.
    static QString findTouchDevice();
};

} // namespace oap
