/*
    Arduino-Based NEC 78K Programmer
    06/04/2024
    James.Todd@nottingham.ac.uk
*/

#include "NEC78K0-Programmer.h"

int             PROG_PIN_SCK;           // Connects to: TX
int             PROG_PIN_RX;            // Connects to: SO10
int             PROG_PIN_TX;            // Connects to: RX
int             PROG_PIN_RESET;         // Connects to: RESET
int             PROG_PIN_EN;            // Connects to: VPP
int             PROG_PIN_VDD;           // Connects to: VDD

PROG_STATUS     PROG_STATUS_CURRENT     = PROG_STATUS_READY;    // Current Status

void InitialiseProgrammer(int PIN_SCK, int PIN_RX, int PIN_TX, int PIN_RESET, int PIN_VPP, int PIN_VDD) {
    
    OutputToConsole(F("Initialising Programmer."));

    // Assign the Pins.
    PROG_PIN_SCK = PIN_SCK;
    PROG_PIN_RX = PIN_RX;
    PROG_PIN_TX = PIN_TX;
    PROG_PIN_RESET = PIN_RESET;
    PROG_PIN_EN = PIN_VPP;
    PROG_PIN_VDD = PIN_VDD;

    // Set the Pin Modes.
    pinMode(PROG_PIN_EN, OUTPUT);
    pinMode(PROG_PIN_VDD, OUTPUT);
    pinMode(PROG_PIN_RESET, OUTPUT);
    pinMode(PROG_PIN_SCK, OUTPUT);
    pinMode(PROG_PIN_TX, OUTPUT);
    pinMode(PROG_PIN_RX, INPUT);

}

void PowerOnChip() {
    
    OutputToConsole(F("Powering On Chip in Programming Mode."));

    // Connect the RESET pin to ground.
    OutputToConsoleDebug("RESET = LOW");
    digitalWrite(PROG_PIN_RESET, LOW);
    Delay(PROG_DELAY_POWERON);

    // Apply power to the VDD Pin.
    OutputToConsoleDebug("VDD = HIGH");
    digitalWrite(PROG_PIN_VDD, HIGH);
    Delay(PROG_DELAY_POWERON);

    // Apply power to the SCK Pin.
    OutputToConsoleDebug("SCK = HIGH");
    digitalWrite(PROG_PIN_SCK, HIGH);

    // Apply 10V to the VPP (Write Enable) Pin.
    OutputToConsoleDebug("VPP (ENABLE) = HIGH");
    digitalWrite(PROG_PIN_EN, HIGH);
    Delay(PROG_DELAY_POWERON);

    // Connect RESET to VDD to clear the reset.
    OutputToConsoleDebug("RESET = HIGH");
    digitalWrite(PROG_PIN_RESET, HIGH);
    Delay(PROG_DELAY_POWERON);

}

void SelectCommunicationMethod(PROG_MODE ProgrammingMode) {

    // Use a stack buffer for debug to avoid temporary String allocations
    char dbgBuf[40];
    snprintf(dbgBuf, sizeof(dbgBuf), "Selecting Communication Method: %d.", (int)ProgrammingMode);
    OutputToConsoleDebug(dbgBuf);

    for (int i = 0; i < ProgrammingMode; i++)
    {
        OutputToConsoleDebug(F("VPP (ENABLE) = LOW"));
        digitalWrite(PROG_PIN_EN, LOW);
        Delay(PROG_DELAY_PROGMODE, true);
        OutputToConsoleDebug(F("VPP (ENABLE) = HIGH"));
        digitalWrite(PROG_PIN_EN, HIGH);
        Delay(PROG_DELAY_PROGMODE, true);
    }    
}

bool SynchronisationDetectionProcessing() {
    
    // Wait for the chip to Initialise.
    OutputToConsole(F("Waiting for Chip Initialisation"));
    Delay(PROG_DELAY_CHIPINIT);

    // Send the Reset Command.
    for (int i = 0; i < 16; i++)
    {
        char dbgBuf[40];
        snprintf(dbgBuf, sizeof(dbgBuf), "Sending Reset Command, Attempt: %d", i + 1);
        OutputToConsoleDebug(dbgBuf);
        SendCommand(PROG_CMD_RESET);
        Delay(PROG_DELAY_COMACK);

        if (ReceiveCommand(PROG_CMD_RETURN_ACK)) {
            Delay(PROG_DELAY_ACKCOM);
            OutputToConsoleDebug(F("Received Acknowledgement Response from Microcontroller."));
            return true;
        }
        if (ReceiveCommand(PROG_CMD_RETURN_NACK)) {
            continue;
        }

        Delay(PROG_DELAY_ACKCOM);
        return false;
    }
    
    // An issue has occurred
    OutputToConsole(F("Acknowledgement not received from Microcontroller."));
    return false;

}

bool OscillationFrequencySetting(int High, int Mid, int Low, int Exp) {
    
    OutputToConsole(F("Setting Oscillation Frequency."));

    // Send the Oscillation Frequency command.
    OutputToConsoleDebug(F("Sending Oscillation Frequency Setting Command."));
    SendCommand(PROG_CMD_OSC_FREQ);
    Delay(PROG_DELAY_COMACK);
    
    // Check if the command was acknowledged.
    if (ReceiveCommand(PROG_CMD_RETURN_ACK)) {
        OutputToConsoleDebug(F("Received Oscillation Frequency Setting Acknowledgement."));

        Delay(PROG_DELAY_ACKDAT);

        OutputToConsoleDebug("Sending High Byte: " + String(High));
        SendData(High);
        Delay(PROG_DELAY_DATDAT);
        
        OutputToConsoleDebug("Sending Mid Byte: " + String(Mid));
        SendData(Mid);
        Delay(PROG_DELAY_DATDAT);
        
        OutputToConsoleDebug("Sending Low Byte: " + String(Low));
        SendData(Low);
        Delay(PROG_DELAY_DATDAT);
        
        OutputToConsoleDebug("Sending Exponent Byte: " + String(Exp));
        SendData(Exp);
        Delay(PROG_DELAY_FRQCAL);

        OutputToConsoleDebug(F("Sending Oscillation Frequency Set Command."));
        if (ReceiveCommand(PROG_CMD_RETURN_ACK)) {
            OutputToConsoleDebug(F("Received Oscillation Frequency Setting Acknowledgement."));
            Delay(PROG_DELAY_ACKCOM);
            return true;
        }
    }
    
    Delay(PROG_DELAY_ACKCOM);
    OutputToConsole(F("Oscillation Frequency Setting Failed."));
    return false;

}

bool FlashEraseTimeSetting(int High, int Mid, int Low, int Exp) {

    OutputToConsole(F("Setting Flash Erase Time."));

    // Send the Oscillation Frequency command.
    OutputToConsoleDebug(F("Sending Flash Erase Time Command."));
    SendCommand(PROG_CMD_ERASE_TIME);
    Delay(PROG_DELAY_COMACK);
    
    // Check if the command was acknowledged.
    if (ReceiveCommand(PROG_CMD_RETURN_ACK)) {
        OutputToConsoleDebug(F("Received Flash Erase Time Acknowledgement."));

        Delay(PROG_DELAY_ACKDAT);

        OutputToConsoleDebug("Sending High Byte: " + String(High));
        SendData(High);
        Delay(PROG_DELAY_DATDAT);
        
        OutputToConsoleDebug("Sending Mid Byte: " + String(Mid));
        SendData(Mid);
        Delay(PROG_DELAY_DATDAT);
        
        OutputToConsoleDebug("Sending Low Byte: " + String(Low));
        SendData(Low);
        Delay(PROG_DELAY_DATDAT);
        
        OutputToConsoleDebug("Sending Exponent Byte: " + String(Exp));
        SendData(Exp);
        Delay(PROG_DELAY_ERASETMSET);

        OutputToConsoleDebug(F("Sending Flash Erase Time Set Command."));
        if (ReceiveCommand(PROG_CMD_RETURN_ACK)) {
            OutputToConsoleDebug(F("Received Flash Erase Time Setting Acknowledgement."));
            Delay(PROG_DELAY_ACKCOM);
            OutputToConsoleDebug(F("Flash Erase Time Set."));
            return true;
        }
    }
    
    Delay(PROG_DELAY_ACKCOM);
    OutputToConsole(F("Flash Erase Time Setting Failed."));
    return false;

}

bool GetSiliconSignatureData() {

    OutputToConsole(F("Requesting Silicon Signature."));

    // Send the Silicon Signature command.
    OutputToConsoleDebug(F("Sending Silicon Signature Command."));
    SendCommand(PROG_CMD_SIL_SIG);
    Delay(PROG_DELAY_COMACK);

    // Check if the command was acknowledged
    if (ReceiveCommand(PROG_CMD_RETURN_ACK)) {
        OutputToConsoleDebug(F("Received Silicon Signature Acknowledgement."));
        Delay(PROG_DELAY_ACKDAT);

        OutputToConsoleDebug(F("Reading Vendor Code"));
        PROG_SIL_SIG_TABLE.PROG_SIL_SIG_VENDOR = ReceiveData();
        Delay(PROG_DELAY_DATDAT);

        OutputToConsoleDebug(F("Reading ID Code Data"));
        PROG_SIL_SIG_TABLE.PROG_SIL_SIG_ID = ReceiveData();
        Delay(PROG_DELAY_DATDAT);

        OutputToConsoleDebug(F("Reading Electrical Information Data"));
        PROG_SIL_SIG_TABLE.PROG_SIL_SIG_ELEC_INFO = ReceiveData();
        Delay(PROG_DELAY_DATDAT);

        OutputToConsoleDebug(F("Reading Last Address Data"));
        PROG_SIL_SIG_TABLE.PROG_SIL_SIG_LAST_ADDR[0] = ReceiveData();
        Delay(PROG_DELAY_DATDAT);
        PROG_SIL_SIG_TABLE.PROG_SIL_SIG_LAST_ADDR[1] = ReceiveData();
        Delay(PROG_DELAY_DATDAT);
        PROG_SIL_SIG_TABLE.PROG_SIL_SIG_LAST_ADDR[2] = ReceiveData();
        Delay(PROG_DELAY_DATDAT);

        OutputToConsoleDebug(F("Reading Device Name Data"));
        PROG_SIL_SIG_TABLE.PROG_SIL_SIG_DEV_NAME[0] = ReceiveData();
        Delay(PROG_DELAY_DATDAT);
        PROG_SIL_SIG_TABLE.PROG_SIL_SIG_DEV_NAME[1] = ReceiveData();
        Delay(PROG_DELAY_DATDAT);
        PROG_SIL_SIG_TABLE.PROG_SIL_SIG_DEV_NAME[2] = ReceiveData();
        Delay(PROG_DELAY_DATDAT);
        PROG_SIL_SIG_TABLE.PROG_SIL_SIG_DEV_NAME[3] = ReceiveData();
        Delay(PROG_DELAY_DATDAT);
        PROG_SIL_SIG_TABLE.PROG_SIL_SIG_DEV_NAME[4] = ReceiveData();
        Delay(PROG_DELAY_DATDAT);
        PROG_SIL_SIG_TABLE.PROG_SIL_SIG_DEV_NAME[5] = ReceiveData();
        Delay(PROG_DELAY_DATDAT);
        PROG_SIL_SIG_TABLE.PROG_SIL_SIG_DEV_NAME[6] = ReceiveData();
        Delay(PROG_DELAY_DATDAT);
        PROG_SIL_SIG_TABLE.PROG_SIL_SIG_DEV_NAME[7] = ReceiveData();
        Delay(PROG_DELAY_DATDAT);
        PROG_SIL_SIG_TABLE.PROG_SIL_SIG_DEV_NAME[8] = ReceiveData();
        Delay(PROG_DELAY_DATDAT);
        PROG_SIL_SIG_TABLE.PROG_SIL_SIG_DEV_NAME[9] = ReceiveData();
        Delay(PROG_DELAY_DATDAT);
    
        OutputToConsoleDebug(F("Reading Block Info Data"));
        PROG_SIL_SIG_TABLE.PROG_SIL_SIG_BLOCK_INFO = ReceiveData();
        Delay(PROG_DELAY_DATACK);

        if (ReceiveCommand(PROG_CMD_RETURN_ACK)) {
            Delay(PROG_DELAY_ACKCOM);
            OutputToConsoleDebug(F("Received Silicon Signature Successfully."));
            return true;
        }

        ReceiveCommand(PROG_CMD_RETURN_ACK);
    }

    Delay(PROG_DELAY_ACKCOM);
    OutputToConsole(F("Silicon Signature Request Failed."));
    return false;

}

bool GetCurrentStatus() {

    OutputToConsole(F("Requesting Current Status."));

    // Send the Status Check Command
    OutputToConsoleDebug(F("Sending Status Check Command."));
    SendCommand(PROG_CMD_STATUS_CHK);
    Delay(PROG_DELAY_COMACK);

    // Check if the command was acknowledged.
    if (ReceiveCommand(PROG_CMD_RETURN_ACK)) {
        OutputToConsoleDebug(F("Received Status Check Acknowledgement"));
        Delay(PROG_DELAY_ACKDAT);

        OutputToConsoleDebug(F("Reading Status Data"));
        PROG_STATUS_CURRENT = static_cast<PROG_STATUS>(ReceiveData());

        Delay(PROG_DELAY_DATACK);
        OutputToConsoleDebug(F("Reading Status Data Acknowledgement"));
        if (ReceiveCommand(PROG_CMD_RETURN_ACK)) {
            OutputToConsoleDebug(F("Received Final Status Check Acknowledgement"));
            Delay(PROG_DELAY_ACKCOM);

            PrintCurrentStatus();

            return true;
        }
    }

    Delay(PROG_DELAY_ACKCOM);
    OutputToConsole(F("Status Check Request Failed."));
    return false;

}

bool Write(byte Low, byte Mid, byte High, byte Data) {

    OutputToConsole("Writing to Flash: High: 0x" + Upper(String(High, HEX)) + " Mid: 0x" + Upper(String(Mid, HEX)) + " Low: 0x" + Upper(String(Low, HEX)) + " Data: 0x" + Upper(String(Data, HEX)) + ".");

    // Send the Write Command
    OutputToConsoleDebug(F("Sending Write Request Command."));
    SendCommand(PROG_CMD_HS_WRITE);
    Delay(PROG_DELAY_COMACK);

    if (ReceiveCommand(PROG_CMD_RETURN_ACK)) {
        OutputToConsoleDebug(F("Received Write Request Acknowledgement."));
        Delay(PROG_DELAY_ACKDAT);

        // Send Location Data
        SendData(High);
        Delay(PROG_DELAY_DATDAT);
        SendData(Mid);
        Delay(PROG_DELAY_DATDAT);
        SendData(Low);
        Delay(PROG_DELAY_DATDAT);

        // Send Size
        SendData(0x01);
        Delay(PROG_DELAY_DATDAT);

        // Send Data
        SendData(Data);
        Delay(PROG_DELAY_DATDAT);

        // Check for Acknowledgement
        if (ReceiveCommand(PROG_CMD_RETURN_ACK)) {
            // Writing has started
            OutputToConsoleDebug(F("Microcontroller is Writing"));
            Delay(PROG_DELAY_WRITE);

            // Get the status of the Microcontroller
            for (int i = 0; i < 16; i++)
            {
                if (GetCurrentStatus()) {
                    PrintCurrentStatus();
                    switch (PROG_STATUS_CURRENT) {
                    case PROG_STATUS_READY:
                        OutputToConsole(F("Writing Successful"));
                        return true;
                    case PROG_STATUS_WRITING_FAILED:
                        OutputToConsole(F("Writing Failed"));
                        return false;
                    case PROG_STATUS_WRITING:
                        Delay(PROG_DELAY_WRITE);
                        break;
                    }
                }
            }

            OutputToConsole(F("Get Status Failed."));
            return false;
        }

        Delay(PROG_DELAY_ACKCOM);
        OutputToConsole(F("Write Parameters Invalid."));
        return false;
    }

    Delay(PROG_DELAY_ACKCOM);
    OutputToConsole(F("Write Request Failed."));
    return false;

}

bool BulkWrite(const byte* dataArray, int length, bool blankIgnore = false) {
    OutputToConsole(F("Beginning Bulk Write"));

    char logBuffer[50];  // Pre-allocate buffer for logging
    bool success = true;

    for (int i = 0; i < length && success; i++) {
        uint8_t low  = (uint8_t)(i & 0xFF);
        uint8_t mid  = (uint8_t)((i >> 8) & 0xFF);
        uint8_t high = (uint8_t)((i >> 16) & 0xFF);
        uint8_t data = pgm_read_byte(&dataArray[i]);

        if (data == 0xFF && blankIgnore) {
            OutputToConsole("Skipping Blank Location");
            continue;
        }

        snprintf(logBuffer, sizeof(logBuffer), "Writing block at %02X:%02X:%02X", high, mid, low);
        OutputToConsole(logBuffer);

        // Only log every 16 bytes to reduce memory usage from string operations
        // if (i % 16 == 0) {
        //     snprintf(logBuffer, sizeof(logBuffer), "Writing block at %02X:%02X:%02X", high, mid, low);
        //     OutputToConsole(logBuffer);
        // }

        success = Write(low, mid, high, data);
        if (!success) {
            OutputToConsole(F("Bulk Write failed"));
            return false;
        }
    }

    OutputToConsole(F("Bulk Write completed successfully"));
    return true;
}

bool PreWrite() {
    int msPrewriteDelay = CalculatePreWriteTime();
    OutputToConsole("Pre-Writing Flash");

    // Send the Pre-Write Command
    OutputToConsoleDebug(F("Sending Pre-Write Request Command."));
    SendCommand(PROG_CMD_PRE_WRITE);
    Delay(PROG_DELAY_COMACK);

    if (ReceiveCommand(PROG_CMD_RETURN_ACK)) {
        Delay(msPrewriteDelay);
        for (int i = 0; i < 16; i++)
        {
            GetCurrentStatus();
            if (PROG_STATUS_CURRENT == PROG_STATUS_PREWRITING) {
                continue;
            }
            else if (PROG_STATUS_CURRENT == PROG_STATUS_WRITING_FAILED) {
                OutputToConsole(F("PreWrite Failed."));
                return false;
            }
            else
            {
                OutputToConsole(F("PreWrite Successfully Completed."));
                return true;
            }
        }
        return false;        
    } else {
        Delay(PROG_DELAY_ACKCOM);
        OutputToConsole(F("PreWrite Request Failed."));
        return false;
    }
}

bool Erase() {
    int msEraseDelay = CalculateEraseTime(CPU_FLASH_SIZE);
    OutputToConsole("Erasing Flash");

    // Send the Prewrite Command
    if (!PreWrite()) {
        return false;
    }
    Delay(CPU_DELAY_COM_COM);

erase:
    // Send the Erase Command
    OutputToConsoleDebug(F("Sending Erase Request Command."));
    SendCommand(PROG_CMD_ERASE);
    Delay(PROG_DELAY_COMACK);

    if (ReceiveCommand(PROG_CMD_RETURN_ACK)) {
        Delay(15000);
        for (int i = 0; i < 16; i++)
        {
            if (!GetCurrentStatus()) {
                return false;
            }

            if (PROG_STATUS_CURRENT == PROG_STATUS_READY) {
                // Done
                OutputToConsole(F("Erasing Successfully Completed"));
                return true;
            }
            else if (PROG_STATUS_CURRENT == PROG_STATUS_ERASING) {
                continue;
            }
            else if (PROG_STATUS_CURRENT == PROG_STATUS_ERASING_FAILED) {
                OutputToConsole(F("Erasing Failed"));
                return false;
            }
            else if (PROG_STATUS_CURRENT == PROG_STATUS_BLANKCHK) {
                continue;
            }
            else if (PROG_STATUS_CURRENT == PROG_STATUS_BLANKCHK_FAILED) {
                goto erase;
            }
            else
            {
                OutputToConsole(F("Unexpected error"));
                continue;
            }
        }
    } else {
        return false;
    }
}

void PowerDownChip() {

    OutputToConsole(F("Powering Down Chip."));

    // Connect the RESET pin to ground.
    OutputToConsoleDebug(F("RESET = LOW"));
    digitalWrite(PROG_PIN_RESET, LOW);

    OutputToConsoleDebug(F("SCK = LOW"));
    digitalWrite(PROG_PIN_SCK, LOW);

    // Disconnect power from the VPP Pin.
    OutputToConsoleDebug(F("VPP (ENABLE) = LOW"));
    digitalWrite(PROG_PIN_EN, LOW);

    // Disconnect power from the VDD Pin.
    OutputToConsoleDebug(F("VDD = LOW"));
    digitalWrite(PROG_PIN_VDD, LOW);

}

int CalculateEraseTime(int WriteSize) {
    int ClockCompensation = 1;
    int n = 0;
    int WriteRetries = 1;

    // Calculate the compensation for the clock speed.

    if (( 100 <= CPU_CLOCK_SPEED ) && (128 >= CPU_CLOCK_SPEED)) {
        n = (2 + 4);
    }
    else if ((128 < CPU_CLOCK_SPEED ) && (256 >= CPU_CLOCK_SPEED)) {
        n = (3 + 4);
    }
    else if ((256 < CPU_CLOCK_SPEED ) && (512 >= CPU_CLOCK_SPEED)) {
        n = (4 + 4);
    }
    else if ((512 < CPU_CLOCK_SPEED ) && (1000 >= CPU_CLOCK_SPEED)) {
        n = (5 + 4);
    }

    ClockCompensation <<= n;
    OutputToConsoleDebug("Clock Compensation: " + String(ClockCompensation));

    // Calculate the wait time, including clock speed compensation and per-byte write speed compensation. Then calculate this in ms.

    // int WaitTime = CPU_PER_BYTE_WRITE_DELAY; // 1010
    // OutputToConsole(String(WaitTime));
    // WaitTime += ClockCompensation;
    // OutputToConsole(String(WaitTime));
    // WaitTime *= WriteRetries;
    // OutputToConsole(String(WaitTime));
    // WaitTime += (ClockCompensation * 2);
    // OutputToConsole(String(WaitTime));
    // WaitTime *= WriteSize;
    // OutputToConsole(String(WaitTime));

    // OutputToConsole("Erase Wait Time Calculated: " + String(WaitTime) + " ms");
    return 1000;
}

int CalculatePreWriteTime() {
    int ClockCompensation = 1;
    int n = 0;

    // Calculate the compensation for the clock speed.

    if (( 100 <= CPU_CLOCK_SPEED ) && (128 >= CPU_CLOCK_SPEED)) {
        n = (2 + 4);
    }
    else if ((128 < CPU_CLOCK_SPEED ) && (256 >= CPU_CLOCK_SPEED)) {
        n = (3 + 4);
    }
    else if ((256 < CPU_CLOCK_SPEED ) && (512 >= CPU_CLOCK_SPEED)) {
        n = (4 + 4);
    }
    else if ((512 < CPU_CLOCK_SPEED ) && (1000 >= CPU_CLOCK_SPEED)) {
        n = (5 + 4);
    }

    ClockCompensation <<= n;
    OutputToConsoleDebug("Clock Compensation: " + String(ClockCompensation));

    // Calculate the wait time, including clock speed compensation and per-byte write speed compensation. Then calculate this in ms.

    int WaitTime = (((CPU_PER_BYTE_PREWRITE_DELAY + ClockCompensation) * CPU_FLASH_SIZE) / CPU_CLOCK_SPEED) / 10;
    
    OutputToConsole("PreWrite Wait Time Calculated: " + String(WaitTime) + " ms");

    return 1000;
}

void FindBlankAreas() {
    byte High = 0x00;
    byte Mid = 0x00;
    byte Low = 0x00;


    while (!(High == 0xFF && Mid == 0xFF && Low == 0xFF)) {
        // if (!SDOpenFile("ba.csv")) {
        //     OutputToConsole("File Opening Error");
        //     return;
        // }

        if (Write(Low, Mid, High, 0xFF)) {
            //SDWriteLineFile(String(High, HEX) + ", " + String(Mid, HEX) + ", " + String(Low, HEX) + ", 0xFF");
            OutputToConsole(String(High, HEX) + ", " + String(Mid, HEX) + ", " + String(Low, HEX) + ", 0xFF");
        }
        else
        {
            //SDWriteLineFile(String(High, HEX) + ", " + String(Mid, HEX) + ", " + String(Low, HEX) + ", 0x??");
            OutputToConsole(String(High, HEX) + ", " + String(Mid, HEX) + ", " + String(Low, HEX) + ", 0x??");
        }

        if (Low != 0xFF) {
            Low += 0x01;
        }
        else {
            if (Mid != 0xFF) {
                Low = 0x00;
                Mid += 0x01;
            }
            else {
                if (High != 0xFF) {
                    Low = 0x00;
                    Mid = 0x00;
                    High += 0x01;
                }
            }
        }
        SDCloseFile();
    }

    // Done
    return;
}


void Delay(PROG_DELAY Delay, bool Microseconds) {

    if (!Microseconds) {
        delay(Delay);
    }
    else
    {
        delayMicroseconds(Delay);
    }

}

void Delay(int Milliseconds) {
    delay(Milliseconds);
}

void ClockPulse() {

    // Pulse the Clock for one tick.

    // Tick
    digitalWrite(PROG_PIN_SCK, LOW);
    delay(PROG_DELAY_SCKFREQ);
    digitalWrite(PROG_PIN_SCK, HIGH);
    delay(PROG_DELAY_SCKFREQ);
}

void SendCommand(PROG_CMD Command) {

    // Send each bit of the byte, whilst ticking the clock.

    for (int i = 7; i >= 0; i--)
    {
        digitalWrite(PROG_PIN_TX, ((Command >> i) & 0x01));
        ClockPulse();
    }

    // Set the TX Pin back to 0.
    digitalWrite(PROG_PIN_TX, LOW);
}

void SendData(byte Data) {
    
    // Send each bit of the byte, whilst ticking the clock.

    for (int i = 7; i >= 0; i--)
    {
        digitalWrite(PROG_PIN_TX, ((Data >> i) & 0x01));
        ClockPulse();
    }

    // Set the TX Pin back to 0.
    digitalWrite(PROG_PIN_TX, LOW);

}

bool ReceiveCommand(PROG_CMD_RETURN ReturnCode) {

    // Receive each bit of the byte after each clock pulse.

    byte Command = 0;

    for (int i = 7; i >= 0; i--)
    {
        ClockPulse();
        int CurrentByte = digitalRead(PROG_PIN_RX);

        //OutputToConsoleDebug("Read (Bit): " + String(CurrentByte));

        if (CurrentByte == 1) {
            bitSet(Command, i);
        }
    }

    char dbgBuf[32];
    snprintf(dbgBuf, sizeof(dbgBuf), "Read (Byte): %u", Command);
    OutputToConsoleDebug(dbgBuf);

    // Check if the response from the Microcontroller is the expected one.
    return Command == ReturnCode;

}

byte ReceiveData() {
    // Receive each bit of the byte after each clock pulse.

    byte Data = 0;

    for (int i = 7; i >= 0; i--)
    {
        ClockPulse();
        int CurrentByte = digitalRead(PROG_PIN_RX);

        //OutputToConsoleDebug("Read (Bit): " + String(CurrentByte));

        if (CurrentByte == 1) {
            bitSet(Data, i);
        }
    }

    OutputToConsoleDebug("Read (Byte): " + String(Data));

    return Data;
}



void PrintSiliconSignature() {
    
    // Title
    OutputToConsole(F(""));
    OutputToConsole(F("Silicon Signature: -------------------------- "));

    // Vendor Code
    if (PROG_SIL_SIG_TABLE.PROG_SIL_SIG_VENDOR == PROG_VENDOR_NEC) {
        OutputToConsole("Vendor Code: " + Upper(String(PROG_SIL_SIG_TABLE.PROG_SIL_SIG_VENDOR, HEX)) + " (NEC)");
    }
    else
    {
        OutputToConsole("Vendor Code: " + Upper(String(PROG_SIL_SIG_TABLE.PROG_SIL_SIG_VENDOR, HEX)));
    }

    // ID Code
    OutputToConsole("ID Code: " + Upper(String(PROG_SIL_SIG_TABLE.PROG_SIL_SIG_ID, HEX)));

    // Electrical Information
    OutputToConsole("Electrical Information: " + Upper(String(PROG_SIL_SIG_TABLE.PROG_SIL_SIG_ELEC_INFO, HEX)));

    // Flash Size & Last Address
    byte sizeLow = PROG_SIL_SIG_TABLE.PROG_SIL_SIG_LAST_ADDR[0];
    bitClear(sizeLow, 7);
    //OutputToConsoleDebug("Low: " + String(sizeLow, HEX));
    byte sizeMid = PROG_SIL_SIG_TABLE.PROG_SIL_SIG_LAST_ADDR[1];
    bitClear(sizeMid, 7);
    //OutputToConsoleDebug("Mid: " + String(sizeMid, HEX));
    byte sizeHigh = PROG_SIL_SIG_TABLE.PROG_SIL_SIG_LAST_ADDR[2];
    bitClear(sizeHigh, 7);
    //OutputToConsoleDebug("High: " + String(sizeHigh, HEX));
    unsigned long int flashSize = (sizeHigh << 16) | (sizeMid << 8) | sizeLow;

    OutputToConsole("Last Memory Address: " + Upper(String(flashSize, HEX)));
    OutputToConsole("Flash Memory Size: " + String(flashSize / 1000) + "KB");

    // Model Code
    String modelCode = "";

    for (int i = 0; i < 10; i++)
    {
        byte currentByte = PROG_SIL_SIG_TABLE.PROG_SIL_SIG_DEV_NAME[i];
        bitClear(currentByte, 7);
        modelCode += (char) currentByte;
    }

    OutputToConsole("Model Code: " + Upper(modelCode));

    // Block Count
    OutputToConsole("Block Count: " + Upper(String(PROG_SIL_SIG_TABLE.PROG_SIL_SIG_BLOCK_INFO)));

    // Bottom of the Banner
    OutputToConsole(F("---------------------------------------------"));
    OutputToConsole(F(""));

}

void PrintCurrentStatus() {
    switch(PROG_STATUS_CURRENT) {
        case PROG_STATUS_ERASING:
            OutputToConsole(F("Current Status: Erasing"));
            break;
        case PROG_STATUS_WRITING:
            OutputToConsole(F("Current Status: Writing"));
            break;
        case PROG_STATUS_VERIFYING:
            OutputToConsole(F("Current Status: Verifying"));
            break;
        case PROG_STATUS_BLANKCHK:
            OutputToConsole(F("Current Status: Blank Checking"));
            break;
        case PROG_STATUS_ERASING_FAILED:
            OutputToConsole(F("Current Status: Erasing Failed"));
            break;
        case PROG_STATUS_WRITING_FAILED:
            OutputToConsole(F("Current Status: Writing Failed"));
            break;
        case PROG_STATUS_VERIFYING_FAILED:
            OutputToConsole(F("Current Status: Verifying Failed"));
            break;
        case PROG_STATUS_BLANKCHK_FAILED:
            OutputToConsole(F("Current Status: Blank Checking Failed"));
            break;
        case PROG_STATUS_READY:
            OutputToConsole(F("Current Status: Ready"));
            break;
    }
}

String Upper(String Input) {
    Input.toUpperCase();
    return Input;
}