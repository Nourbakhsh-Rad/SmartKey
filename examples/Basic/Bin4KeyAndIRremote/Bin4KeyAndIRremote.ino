/*
 * SmartKey Library - 4-bit binary key + an infrared (IR) remote Example
 * 
 * This example demonstrates how a 4-bit switch circuit and
 * an infrared remote control can be used together.
 * 
 * Hardware:
 * - Connect an infrared (IR) receiver to pin 15
 * - Connect a 4-bit switch circuit to pins 16, 17, 18 and 19
 * 
 * Author: SmartKey Project
 * License: MIT
 */

#include <IRremote.hpp>      // Arduino-IRremote 4.x
#include <SmartKey.h>

namespace SK = SmartKey;

const uint8_t IR_PIN = 15;                          // IR receiver output
const uint8_t CODE_PINS[4] = {16, 17, 18, 19};      // 4-bit code, bit 0 first, pull-ups

SK::BinaryCodeScanner codeScanner(CODE_PINS, 4);    // all lines HIGH = no key, keys = 1..15
SK::Manager binKeys, irKeys;                        // one manager per source

uint8_t irKey = SK::NO_KEY;                         // IR key that is "held" right now
unsigned long irLastFrame = 0;

void report(const char* source, uint8_t key, SK::Event event) {
    if (event == SK::Event::HoldRepeat) return;
    Serial.print(source);
    Serial.print(" key ");
    Serial.print(key);
    Serial.print(" (0x");
    Serial.print(key, HEX);
    Serial.print(") ");
    Serial.println(SK::eventToString(event));
}
void onBinKey(uint8_t key, SK::Event event) { report("BIN", key, event); }
void onIrKey(uint8_t key, SK::Event event)  { report("IR ", key, event); }

// IR sends frames only while a button is held: keep the key "pressed"
// until no frame arrived for 200 ms.
void pollIr(unsigned long now) {
    if (IrReceiver.decode()) {
        if (IrReceiver.decodedIRData.protocol != UNKNOWN) {
            if (!(IrReceiver.decodedIRData.flags & IRDATA_FLAGS_IS_REPEAT)) {
                IrReceiver.printIRResultShort(&Serial);          // protocol, address, command
                irKey = (uint8_t)IrReceiver.decodedIRData.command;
            }
            irLastFrame = now;
        }
        IrReceiver.resume();
    }
    if (irKey != SK::NO_KEY && now - irLastFrame > 200) irKey = SK::NO_KEY;
}

void setup() {
    Serial.begin(115200);

    codeScanner.begin();
    IrReceiver.begin(IR_PIN, DISABLE_LED_FEEDBACK);

    SK::Config cfg;
    cfg.enableDoubleClick = false;                  // immediate Click
    cfg.debounceTime = 30;                          // 4-bit lines: hide the skew between bits
    binKeys.setConfig(cfg);
    cfg.debounceTime = 0;                           // IR frames are clean
    irKeys.setConfig(cfg);

    binKeys.setEventCallback(onBinKey);
    irKeys.setEventCallback(onIrKey);
}

void loop() {
    const unsigned long now = millis();

    pollIr(now);
    binKeys.update(codeScanner.scan(), now);
    irKeys.update(irKey, now);
}