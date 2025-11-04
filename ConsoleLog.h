#pragma once

#include <Arduino.h>

extern bool Enabled;
extern bool Debug;

void InitialiseConsole(int BaudRate = 9600, bool DebugOutput = false);

// Console output helpers - prefer these to avoid heap allocations
void OutputToConsole(const char* text);
void OutputToConsole(const __FlashStringHelper* text);
void OutputToConsole(const String& text);

void OutputToConsoleDebug(const char* text);
void OutputToConsoleDebug(const __FlashStringHelper* text);
void OutputToConsoleDebug(const String& text);