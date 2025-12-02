/*
 *  ELM327_Emu.h
 *
 * Class emulates the serial comm of an ELM327 chip - Used to create an OBDII interface
 *
 * Created: 3/23/2017
 *  Author: Collin Kidder
 */

/*
 Copyright (c) 2017 Collin Kidder

Permission is hereby granted, free of charge, to any person obtaining
a copy of this software and associated documentation files (the
"Software"), to deal in the Software without restriction, including
without limitation the rights to use, copy, modify, merge, publish,
distribute, sublicense, and/or sell copies of the Software, and to
permit persons to whom the Software is furnished to do so, subject to
the following conditions:

The above copyright notice and this permission notice shall be included
in all copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND,
EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF
MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT.
IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY
CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER IN AN ACTION OF CONTRACT,
TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN CONNECTION WITH THE
SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.
 */

/*
List of AT commands to support:
AT E0 (turn echo off)
AT H (0/1) - Turn headers on or off - headers are used to determine how many ECU√≠s present (hint: only send one response to 0100 and emulate a single ECU system to save time coding)
AT L0 (Turn linefeeds off - just use CR)
AT Z (reset)
AT SH - Set header address - seems to set the ECU address to send to (though you may be able to ignore this if you wish)
AT @1 - Display device description - ELM327 returns: Designed by Andy Honecker 2011
AT I - Cause chip to output its ID: ELM327 says: ELM327 v1.3a
AT AT (0/1/2) - Set adaptive timing (though you can ignore this)
AT SP (set protocol) - you can ignore this
AT DP (get protocol by name) - (always return can11/500)
AT DPN (get protocol by number) - (always return 6)
AT RV (adapter voltage) - Send something like 14.4V
*/


#ifndef ELM327_H_
#define ELM327_H_

#include <Arduino.h>
#include <WiFi.h>
#include "commbuffer.h"
#if !defined(CONFIG_IDF_TARGET_ESP32S3) && !defined(CONFIG_IDF_TARGET_ESP32C6)
#include "BluetoothSerial.h"
#endif
#if defined(CONFIG_IDF_TARGET_ESP32S3) || defined(CONFIG_IDF_TARGET_ESP32C6)
#include <BLEDevice.h>
#include <BLEServer.h>
#include <BLEUtils.h>
#include <BLE2902.h>
#endif

class CAN_FRAME;

class ELM327Emu {
public:

    ELM327Emu();
    void setup(); //initialization on start up
    void handleTick(); //periodic processes
    void loop();
    void loopSerial(); //handle USB serial communication
    void setWiFiClient(WiFiClient *client);
    void sendCmd(String cmd);
    void processCANReply(CAN_FRAME &frame);
    bool getMonitorMode();

private:
#if !defined(CONFIG_IDF_TARGET_ESP32S3) && !defined(CONFIG_IDF_TARGET_ESP32C6)
    BluetoothSerial serialBT;
#endif
#if defined(CONFIG_IDF_TARGET_ESP32S3) || defined(CONFIG_IDF_TARGET_ESP32C6)
    BLEServer *pServer;
    BLEService *pService;
    BLECharacteristic *pRxCharacteristic;
    BLECharacteristic *pTxCharacteristic;
    bool bleClientConnected;
#endif
    WiFiClient *mClient;
    bool bUseSerial; //use USB serial for ELM327
    CommBuffer txBuffer;
    char incomingBuffer[128]; //storage for one incoming line
    char buffer[30]; // a buffer for various string conversions
    bool bLineFeed; //should we use line feeds?
    bool bHeader; //should we produce a header?
    bool bEcho; //should we echo back anything sent to us?
    bool bMonitorMode; //should we output all frames?
    bool bDLC; //output DLC?
    uint32_t ecuAddress;
    int tickCounter;
    int ibWritePtr;
    int currReply;

    void processCmd();
    String processELMCmd(char *cmd);
    void sendTxBuffer();
#if defined(CONFIG_IDF_TARGET_ESP32S3) || defined(CONFIG_IDF_TARGET_ESP32C6)
    void setupBLE();
    friend class ELM327BLECallbacks;
    friend class ELM327BLEServerCallbacks;
#endif
};

#if defined(CONFIG_IDF_TARGET_ESP32S3) || defined(CONFIG_IDF_TARGET_ESP32C6)
class ELM327BLECallbacks: public BLECharacteristicCallbacks {
public:
    ELM327BLECallbacks(ELM327Emu* emu) : elm(emu) {}
    void onWrite(BLECharacteristic *pCharacteristic);
private:
    ELM327Emu* elm;
};

class ELM327BLEServerCallbacks: public BLEServerCallbacks {
public:
    ELM327BLEServerCallbacks(ELM327Emu* emu) : elm(emu) {}
    void onConnect(BLEServer* pServer);
    void onDisconnect(BLEServer* pServer);
private:
    ELM327Emu* elm;
};
#endif

#endif
