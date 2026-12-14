/**
  Author: sascha_lammers@gmx.de
*/

#pragma once

#include "remote_def.h"
#include "remote_event_queue.h"
#include <kfc_fw_config.h>
#include <stl_ext/array.h>
#include <MillisTimer.h>

class RemoteControlPlugin;

// for more information about MQTT device triggers check
// https://www.home-assistant.io/integrations/device_trigger.mqtt/
//
// those can be used without home assistant as well
// using UDP has the advantage to reduce lag when waking up. MQTT requires at least ~350ms to publish events, while UDP packets reach the remote server within ~205ms.
// (assuming WiFi Quick Connect works and connects within ~200ms)
// https://nodered.org/ is an easy solution to parse and handle incoming UDP packets


namespace RemoteControl {

    static constexpr uint32_t kButtonPinsMask = Interrupt::PinAndMask::mask_of(kButtonPins);

    // index of the pin in kButtonPins or kButtonPins.size() if the pin is not a button
    static inline constexpr size_t getButtonIndex(uint8_t pin)
    {
        for (size_t index = 0; index < kButtonPins.size(); index++) {
            if (pin == kButtonPins[index]) {
                return index;
            }
        }
        return kButtonPins.size();
    }

    // button combination used for maintenance mode
    // first and last PIN vom list
    static constexpr uint8_t kButtonSystemComboPins[2] = { kButtonPins.front(), kButtonPins.back() };
    // and the combined bit mask
    static constexpr uint16_t kButtonSystemComboBitMask = _BV(getButtonIndex(kButtonSystemComboPins[0])) | _BV(getButtonIndex(kButtonSystemComboPins[1]));
    static_assert(getButtonIndex(kButtonSystemComboPins[0]) < kButtonPins.size() && getButtonIndex(kButtonSystemComboPins[1]) < kButtonPins.size(), "system combo pins must be button pins");
    static constexpr uint16_t kGPIOSystemComboBitMask = _BV(kButtonSystemComboPins[0]) | _BV(kButtonSystemComboPins[1]);


    using EventNameType = Plugins::RemoteControl::RemoteControl::EventNameType;

    inline static EventNameType buttonEventToEventBitMask(Button::EventType type) {
        switch(type) {
            case Button::EventType::DOWN:
                return EventNameType::BV_BUTTON_DOWN;
            case Button::EventType::UP:
                return EventNameType::BV_BUTTON_UP;
            case Button::EventType::PRESSED:
                return EventNameType::BV_BUTTON_PRESS;
            case Button::EventType::LONG_PRESSED:
                return EventNameType::BV_BUTTON_LONG_PRESS;
            case Button::EventType::SINGLE_CLICK:
                return EventNameType::BV_BUTTON_SINGLE_CLICK;
            case Button::EventType::DOUBLE_CLICK:
                return EventNameType::BV_BUTTON_DOUBLE_CLICK;
            case Button::EventType::REPEATED_CLICK:
                return EventNameType::BV_BUTTON_MULTI_CLICK;
            case Button::EventType::HOLD:
            case Button::EventType::HOLD_START:
                return EventNameType::BV_BUTTON_HOLD_REPEAT;
            case Button::EventType::HOLD_RELEASE:
                return EventNameType::BV_BUTTON_HOLD_RELEASE;
            default:
                break;
        }
        return EventNameType::BV_NONE;
    }

    inline static uint16_t getEventBitmask(Button::EventType type) {
        return static_cast<uint16_t>(buttonEventToEventBitMask(type));
    }

    // 0 {button_name}-down
    // 1 {button_name}-up
    // 2 {button_name}-press
    // 3 {button_name}-long-press
    // 4 {button_name}-single-click
    // 5 {button_name}-double-click
    // 6 {button_name}-multi-{repeat}-click
    // 7 {button_name}-hold
    // 8 {button_name}-hold-release

    inline static EventNameType buttonEventToEventType(Button::EventType type)
    {
        using EventNameType = Plugins::RemoteControl::RemoteControl::EventNameType;
        switch(type) {
            case Button::EventType::DOWN:
                return EventNameType::BUTTON_DOWN;
            case Button::EventType::UP:
                return EventNameType::BUTTON_UP;
            case Button::EventType::PRESSED:
                return EventNameType::BUTTON_PRESS;
            case Button::EventType::LONG_PRESSED:
                return EventNameType::BUTTON_LONG_PRESS;
            case Button::EventType::SINGLE_CLICK:
                return EventNameType::BUTTON_SINGLE_CLICK;
            case Button::EventType::DOUBLE_CLICK:
                return EventNameType::BUTTON_DOUBLE_CLICK;
            case Button::EventType::REPEATED_CLICK:
                return EventNameType::BUTTON_MULTI_CLICK;
            case Button::EventType::HOLD_REPEAT:
                return EventNameType::BUTTON_HOLD_REPEAT;
            case Button::EventType::HOLD_RELEASE:
                return EventNameType::BUTTON_HOLD_RELEASE;
            default:
                break;
        }
        return EventNameType::ANY;
    }

    inline static uint16_t getEventTypeInt(Button::EventType type)
    {
        return static_cast<uint16_t>(buttonEventToEventType(type));
    }


    class Base {
    public:
        using EventType = Button::EventType;

        Base() :
            _config(),
            _autoSleepTimer(),
            _maxAwakeTimer(),
            // _buttonsLocked(~0),
            _systemButtonComboTime(0),
            _systemComboTimer(),
            _systemButtonComboState(ComboButtonStateType::NONE),
            _longPress(0),
            _comboButton(-1),
            _pressed(0),
            _autoDiscoveryRunOnce(true),
            _testMode(false),
            _signalWarning(false),
            _isCharging(false)
        {}

        // enable test mode
        void setTestMode(bool testMode) {
            _testMode = testMode;
        }

        bool isTestMode() const {
            return _testMode;
        }

        String createJsonEvent(const String &action, EventType type, uint8_t buttonNum, uint16_t eventCount, uint32_t eventTime, bool reset, const char *combo = nullptr) const;
        void queueEvent(EventType type, uint8_t buttonNum, uint16_t eventCount, uint32_t eventTime, uint16_t actionId);

        void timerCallback(Event::CallbackTimerPtr timer);

    public:
        ConfigType &_getConfig() {
            return _config;
        }

        bool _isPressed(uint8_t buttonNum) const {
            return _pressed & _getPressedMask(buttonNum);
        }

        uint8_t _getPressedMask(uint8_t buttonNum) const {
            return 1 << buttonNum;
        }

        bool _anyButton(uint8_t ignoreMask) const {
            return (_pressed & ~ignoreMask) != 0;
        }

        bool _anyButton() const {
            return _pressed != 0;
        }

        #if DEBUG_IOT_REMOTE_CONTROL
            const char *_getPressedButtons() const;
        #endif

        void event(BaseEventType type, StateType state);

    protected:
        // reset auto sleep timer and disable warning LED
        void _resetAutoSleep() {
            _setAutoSleepTimeout();
            if (_signalWarning && _isAutoSleepBlocked() == false) {
                KFCFWConfiguration::setWiFiConnectLedMode();
                _signalWarning = false;
            }
        }

        // reset auto sleep if auto sleep is not disabled. the timers store their start time and compare the elapsed
        // time, which works across the millis() overflow (an absolute end time did not)
        // forceDelay == 0 resets the timeout if not disabled
        // forceDelay == 1 resets it if disabled
        // forceDelay > 1 sets the timeout to "forceDelay" milliseconds even if disabled
        // maxAwakeExtraTimeSeconds == 0 does not change the max. awake timeout
        // maxAwakeExtraTimeSeconds > 0, the max. awake timeout ends n seconds after the auto sleep timeout
        // maxAwakeExtraTimeSeconds == ~0U, the default configuration will be used
        // the max. awake timeout is only changed if the new one ends later
        void _setAutoSleepTimeout(uint32_t forceDelay = 0, uint32_t maxAwakeExtraTimeSeconds = 0)
        {
            if (isAutoSleepEnabled() || forceDelay) {
                if (forceDelay) {
                    __DBG_printf("auto_sleep_left=%u _config.auto_sleep_time=%u forceDelay=%u", _autoSleepTimer.getTimeLeft(), _config.auto_sleep_time, forceDelay);
                }
                if (forceDelay <= 1) {
                    forceDelay = _config.auto_sleep_time * 1000U;
                }
                _autoSleepTimer.set(forceDelay);
                if (maxAwakeExtraTimeSeconds == ~0U) {
                    maxAwakeExtraTimeSeconds = _config.max_awake_time * 60U;
                }
                if (maxAwakeExtraTimeSeconds) {
                    uint32_t maxAwake = _autoSleepTimer.getDelay() + (maxAwakeExtraTimeSeconds * 1000U);
                    if (!_maxAwakeTimer.isActive() || maxAwake > _maxAwakeTimer.getTimeLeft()) {
                        _maxAwakeTimer.set(maxAwake);
                    }
                }
            }
        }

        inline __attribute__((__always_inline__))
        bool isAutoSleepEnabled() const {
            return _autoSleepTimer.isActive();
        }

        inline __attribute__((__always_inline__))
        bool isAutoSleepDisabled() const {
            return !_autoSleepTimer.isActive();
        }

        // disable auto sleep
        inline __attribute__((__always_inline__))
        void _disableAutoSleepTimeout() {
            _autoSleepTimer.disable();
        }

        // deep sleep is forced max_awake_time minutes from now (setup: after the boot)
        void _updateMaxAwakeTimeout() {
            uint32_t maxAwake = _config.max_awake_time * (60U * 1000U);
            if (!maxAwake) {
                _maxAwakeTimer.disable();
                return;
            }
            _maxAwakeTimer.set(maxAwake);
        }

        bool _isAutoSleepBlocked() const {
            return config.isSafeMode() || _isSystemComboActive();
        }

    public:
        enum class ComboButtonStateType {
            NONE = 0,
            PRESSED,
            RELEASED,
            RESET_MENU_TIMEOUT,
            CONFIRM_EXIT,
            CONFIRM_AUTO_SLEEP_OFF,
            CONFIRM_AUTO_SLEEP_ON,
            CONFIRM_DEEP_SLEEP,
            TIMEOUT,
            EXIT_MENU_TIMEOUT,
        };

        static constexpr uint32_t kSystemComboRebootTimeout = 3500;
        static constexpr uint32_t kSystemComboIgnoreTime = 750;    // events after releasing the buttons are ignored
        static constexpr uint32_t kSystemComboMenuTimeout = 30000;
        static constexpr uint32_t kSystemComboConfirmTimeout = 850;

        void systemButtonComboEvent(bool state, EventType type = EventType::DOWN, uint8_t button = 0, uint16_t repeatCount = 0, uint32_t eventTime = 0);

        inline bool _isSystemComboActive() const {
            return _systemComboTimer.isActive();
        }

    private:
        void _systemComboNextState(ComboButtonStateType state);
        void _updateSystemComboButton();
        void _updateSystemComboButtonLED();
        void _resetButtonState();

    protected:
        friend Button;
        friend RemoteControlPlugin;

        EventQueue _queue;
        Queue::Lock _lock;
        Event::Timer _queueTimer;
        ConfigType _config;
        MillisTimer _autoSleepTimer;            // not active: auto sleep is disabled
        MillisTimer _maxAwakeTimer;             // not active: no forced deep sleep
public://TODO
        // uint32_t _buttonsLocked;
        uint32_t _systemButtonComboTime;        // millis() when the buttons were released, see kSystemComboIgnoreTime
        MillisTimer _systemComboTimer;          // active while the system button combination or its menu is
        ComboButtonStateType _systemButtonComboState;
        uint8_t _longPress;
        int8_t _comboButton;
        uint8_t _pressed;
        bool _autoDiscoveryRunOnce;
        bool _testMode;
        bool _signalWarning;
        bool _isCharging;
    };

}
