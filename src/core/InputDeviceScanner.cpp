#include "InputDeviceScanner.hpp"

#include <fcntl.h>
#include <unistd.h>
#include <linux/input.h>
#include <sys/ioctl.h>
#include <cstring>

#ifndef INPUT_PROP_DIRECT
#define INPUT_PROP_DIRECT 0x01
#endif

#ifndef INPUT_PROP_POINTER
#define INPUT_PROP_POINTER 0x00
#endif

namespace oap {

namespace {

constexpr int kBitsPerLong = 8 * sizeof(unsigned long);

template <int Count>
struct EventBits {
    unsigned long words[(Count + kBitsPerLong - 1) / kBitsPerLong] = {};

    bool test(int bit) const
    {
        return words[bit / kBitsPerLong] & (1UL << (bit % kBitsPerLong));
    }
};

InputDeviceScanner::Capabilities readCapabilities(int fd, bool propPointer)
{
    EventBits<ABS_CNT> abs;
    EventBits<REL_CNT> rel;
    EventBits<KEY_CNT> key;
    // A failed query leaves the bits clear, i.e. "capability absent".
    ::ioctl(fd, EVIOCGBIT(EV_ABS, sizeof(abs.words)), abs.words);
    ::ioctl(fd, EVIOCGBIT(EV_REL, sizeof(rel.words)), rel.words);
    ::ioctl(fd, EVIOCGBIT(EV_KEY, sizeof(key.words)), key.words);

    InputDeviceScanner::Capabilities caps;
    caps.absXY = abs.test(ABS_X) && abs.test(ABS_Y);
    caps.relXY = rel.test(REL_X) || rel.test(REL_Y);
    caps.btnTouch = key.test(BTN_TOUCH);
    caps.btnLeft = key.test(BTN_LEFT);
    caps.toolPen = key.test(BTN_TOOL_PEN);
    caps.propPointer = propPointer;
    return caps;
}

} // namespace

bool InputDeviceScanner::isSingleTouchPanel(const Capabilities& caps)
{
    return caps.absXY && (caps.btnTouch || caps.btnLeft)
        && !caps.relXY && !caps.toolPen && !caps.propPointer;
}

QString InputDeviceScanner::selectTouchDevice(const QVector<DeviceInfo>& devices)
{
    for (const auto& dev : devices) {
        if (dev.isTouchscreen)
            return dev.path;
    }
    for (const auto& dev : devices) {
        if (dev.isSingleTouch)
            return dev.path;
    }
    return {};
}

QVector<InputDeviceScanner::DeviceInfo> InputDeviceScanner::listInputDevices()
{
    QVector<DeviceInfo> devices;

    for (int i = 0; i < 32; ++i) {
        QString path = QStringLiteral("/dev/input/event%1").arg(i);

        int fd = ::open(path.toUtf8().constData(), O_RDONLY | O_NONBLOCK);
        if (fd < 0)
            continue;

        DeviceInfo info;
        info.path = path;

        // Read device name
        char nameBuf[256] = {};
        if (::ioctl(fd, EVIOCGNAME(sizeof(nameBuf)), nameBuf) >= 0) {
            info.name = QString::fromUtf8(nameBuf);
        }

        EventBits<INPUT_PROP_CNT> props;
        ::ioctl(fd, EVIOCGPROP(sizeof(props.words)), props.words);
        info.isTouchscreen = props.test(INPUT_PROP_DIRECT);
        info.isSingleTouch = isSingleTouchPanel(
            readCapabilities(fd, props.test(INPUT_PROP_POINTER)));

        ::close(fd);
        devices.append(info);
    }

    return devices;
}

QString InputDeviceScanner::findTouchDevice()
{
    return selectTouchDevice(listInputDevices());
}

} // namespace oap
