#include "KM16.h"
#include "src/RawHID.h"
#include "BadgeProbe.h"
#include "LedReport.h"


//#define DEV_RESET

class Test : public KM16
{
public:
    Test()
    {
    }

    #ifdef DEV_RESET
    bool _reset1Pressed = false;
    bool _reset2Pressed = false;
    #endif

    virtual void onKey(int key, bool pressed)
    {
        #if DEV_RESET
        // Press knob 2 and 3 to trigger reset
        if (key == 17)
            _reset1Pressed = pressed;
        if (key == 18)
            _reset2Pressed = pressed;
        if (_reset1Pressed && _reset2Pressed)
        {
            // Trigger MCU reset
            NVIC_SystemReset();
        }
        #endif

        // Send key event via Raw HID
        uint8_t report[64] = {0};
        report[0] = 0x01; // Report type: key event
        report[1] = key;
        report[2] = pressed ? 1 : 0;
        RawHID.send(report, 64);
    }

    virtual void onEncoder(int index, int delta)
    {
        // Send encoder event via Raw HID
        uint8_t report[64] = {0};
        report[0] = 0x02; // Report type: encoder event
        report[1] = index;
        report[2] = (int8_t)delta;
        RawHID.send(report, 64);
    }

    int ulc = 0;
    int klc = 0;
};

Test km;
BadgeProbe probe;

void setup()
{
    delay(1000);

    if (BadgeProbe::requested())
    {
        probe.run();
    }

    // Initialize Raw HID
    RawHID.begin();

    km.setup();

    // Start the red watchdog indicator until a host connects.
    km.setEnableLeds(true);
    km.setIndicatorColor(INDICATOR_COLOR_RED);
    
}

bool watchDogIndicator = true;
unsigned long lastTime = 0;
const unsigned long interval = 300;
unsigned short watchDogTimeOut = 0;      
bool watchDogTriggered = true;
unsigned long lastWatchDogPing = 0;


void loop()
{
    unsigned long now = millis();

    if (watchDogTriggered)
    {
        if (now - lastTime >= interval) {
            lastTime = now;  // reset timer
            watchDogIndicator = !watchDogIndicator;
            km.setIndicatorColor(watchDogIndicator ? INDICATOR_COLOR_RED : INDICATOR_COLOR_BLACK);
        }
    }
    else
    {
        if (watchDogTimeOut != 0 && now - lastWatchDogPing > watchDogTimeOut)
        {
            // Mark triggered
            watchDogTriggered = true;

            // Reset LEDs
            km.setKeyLeds(0);
            km.setUnderglow(0);
            km.setEnableUnderglow(false);
            km.setEnableKeyLeds(false);
            km.setEnableLeds(true);

            // Start watch dog indicator
            lastTime = now;  // reset timer
            km.setIndicatorColor(INDICATOR_COLOR_RED);
            watchDogIndicator = true;
        }
    }



    km.update();

    // Check for commands from host
    if (RawHID.available())
    {
        uint8_t buf[64];
        // Keep the USB ISR from replacing the current report mid-copy.
        noInterrupts();
        const int received = RawHID.recv(buf, sizeof(buf));
        interrupts();
        if (received != sizeof(buf))
            return;

        // Process command based on first byte
        switch (buf[0])
        {
            case 0x01:
                // Set/reset watchdog timer
                watchDogTimeOut = (buf[1] << 8) | buf[2];
                watchDogTriggered = false;
                lastWatchDogPing = now;
                break;

            case 0x02:
                // Enable/disable all LEDs
                km.setEnableLeds(!!buf[1]);
                break;

            case 0x03:
                // Enable LED chain
                switch (buf[1])
                {
                    case 0:
                        km.setEnableKeyLeds(!!buf[2]);
                        break;

                    case 1:
                        km.setEnableUnderglow(!!buf[2]);
                        break;

                    case 2:
                        // no option
                        break;
                }
                break;

            case 0x04: // Fill
            case 0x05: // Array
            case 0x06: // Single pixel
                applyLedReport(km, buf);
                break;


            case 0xFF:
                // Trigger MCU reset
                NVIC_SystemReset();
                break;
        }
    }
}
