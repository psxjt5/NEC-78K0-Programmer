#include "ConsoleLog.h"

bool Enabled = false;
bool Debug = false;

void InitialiseConsole(int BaudRate, bool DebugOutput) {
    Serial.begin(BaudRate);
    Enabled = true;
    Debug = DebugOutput;
}

// Prefer the const char* and Flash string overloads to avoid dynamic allocation
void OutputToConsole(const char* text) {
    if (Enabled) {
        Serial.println(text);
    }
}

void OutputToConsole(const __FlashStringHelper* text) {
    if (Enabled) {
        Serial.println(text);
    }
}

void OutputToConsole(const String& text) {
    if (Enabled) {
        Serial.println(text);
    }
}

void OutputToConsoleDebug(const char* text) {
    if (Enabled && Debug) {
        Serial.print(F("DEBUG: "));
        Serial.println(text);
    }
}

void OutputToConsoleDebug(const __FlashStringHelper* text) {
    if (Enabled && Debug) {
        Serial.print(F("DEBUG: "));
        Serial.println(text);
    }
}

void OutputToConsoleDebug(const String& text) {
    if (Enabled && Debug) {
        Serial.print(F("DEBUG: "));
        Serial.println(text);
    }
}