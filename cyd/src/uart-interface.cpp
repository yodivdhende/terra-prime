#include <Arduino.h>
#include <log.h>
#include <globals.h>
#include <mqtt-client.h>

unsigned long lastMessageTimeStamp = 0;
String lastMessage = "";
String receivedMessage = "";
int timeUnit = 1000;

void uartSerialSetup()
{
#ifdef DOCK_RX_PIN
    DOCK_SERIAL.begin(115200, SERIAL_8N1, DOCK_RX_PIN, DOCK_TX_PIN);
#endif
}

void uartSerialLoop()
{
    if (DOCK_SERIAL.available())
    {
        Serial.print('-');
        char incommingChar = DOCK_SERIAL.read();
        if (incommingChar == '\n')
        {
            Serial.println("SerialMessage: ");
            Serial.println(receivedMessage);
            lastMessage = receivedMessage;
            receivedMessage = "";
            lastMessageTimeStamp = millis();
            publishPortConnected(lastMessage);
        }
        if(isAscii(incommingChar))
        {
            receivedMessage += incommingChar;
        }
    }
    // if(Serial.available() == false || lastMessageTimeStamp - millis() >= 1500)
    // {
    //     receivedMessage = "";
    //     lastMessageTimeStamp = 0;
    //     publishPortDisconnected(lastMessage);
    // }
}
