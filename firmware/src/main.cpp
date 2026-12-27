// Slice_THMX bench test sketch, for the steps of docs/testing.md. It is not the
// product firmware: type K and single-ended on all twelve terminals, no
// calibration, nothing on I2C.
//
// Serial, 115200 baud. First the LTC2983's status, once a second until it is 40:
//   status 40
// Then one line for each channel as it is read, about four a second, for ever:
//   Q1 CH3 D6:1 fault:01 22.50 C
//   terminal 1 CH2 D6:1 fault:01 22.61 C
// Q1 to Q6 are the cold junctions. fault is the result's first byte, 01 = good.
// A conversion that does not end prints this, and the LTC2983 is started again:
//   terminal 1 CH2 timeout
#include <Arduino.h>
#include <SPI.h>
#include <avr/wdt.h>
#include <bread_slice_core.h>
#include <bsc_status_led.h>

static const uint8_t ESTOP_PIN = 2;
static const uint8_t INT_PIN = 3;
static const uint8_t SYNC_PIN = 4;
static const uint8_t LTC_INT_PIN = 6;
static const uint8_t RESET_PIN = 9;
static const uint8_t CS_PIN = 10;

// LTC2983 data sheet Rev. D, tables 2B, 3, 6 and 8.
static const uint8_t SPI_WRITE = 0x02;
static const uint8_t SPI_READ = 0x03;
static const uint16_t ADDR_STATUS = 0x000;
static const uint16_t ADDR_RESULT = 0x010;
static const uint16_t ADDR_ASSIGN = 0x200;
static const uint8_t START = 0x80;
static const uint8_t DONE = 0x40;
// Tables 17 to 20: diode, single-ended, three readings, averaging, 10 uA,
// ideality 1.003.
static const uint32_t COLD_JUNCTION = 0xE7000000;
// Tables 12 to 14: type K, single-ended, open-circuit check at 10 uA. Bits 26 to
// 22 are the cold junction's channel.
static const uint32_t TYPE_K = 0x10300000;

static const unsigned long RESET_MS = 100;
static const unsigned long START_UP_MS = 300; // 200 at most
static const unsigned long STATUS_MS = 1000;
static const unsigned long POLL_MS = 10;
static const unsigned long TIMEOUT_MS = 1000; // a conversion takes 255 at most

// Six pairs of terminals, three inputs each: the cold junction on the pair's
// third channel, the odd terminal on the second, the even one on the first.
static const uint8_t INPUTS = 18;
static uint8_t coldJunctionOf(uint8_t input) { return input / 3 * 3 + 3; }
static uint8_t channelOf(uint8_t input) { return coldJunctionOf(input) - input % 3; }

// No internal pull-up, as on every Slice. The board drives no outputs, so a stop
// only shows; readings go on.
static bsc::EStop estop(ESTOP_PIN, bsc::EStop::NoPullUp);
static bsc::StatusLed statusLed;

// Four bytes, most significant first; the status is one.
static uint32_t transfer(uint8_t instruction, uint16_t address, uint32_t data, uint8_t bytes)
{
    uint32_t in = 0;
    SPI.beginTransaction(SPISettings(1000000, MSBFIRST, SPI_MODE0));
    digitalWrite(CS_PIN, LOW);
    SPI.transfer(instruction);
    SPI.transfer(address >> 8);
    SPI.transfer(address & 0xFF);
    while (bytes--)
        in = in << 8 | SPI.transfer(data >> (8 * bytes) & 0xFF);
    digitalWrite(CS_PIN, HIGH);
    SPI.endTransaction();
    return in;
}

static uint8_t readStatus() { return transfer(SPI_READ, ADDR_STATUS, 0, 1); }

static void assignChannels()
{
    for (uint8_t input = 0; input < INPUTS; input++)
    {
        const uint8_t channel = channelOf(input);
        const uint8_t coldJunction = coldJunctionOf(input);
        transfer(SPI_WRITE, ADDR_ASSIGN + 4 * (channel - 1),
                 channel == coldJunction ? COLD_JUNCTION : TYPE_K | (uint32_t)coldJunction << 22, 4);
    }
}

// Bits 23 to 0, signed, in 1/1024 C.
static float celsius(uint32_t result)
{
    return ((int32_t)(result << 8) >> 8) / 1024.0f;
}

static void printHex(uint8_t value)
{
    if (value < 0x10)
        Serial.print('0');
    Serial.print(value, HEX);
}

static void printInput(uint8_t input)
{
    if (input % 3 == 0)
        Serial.print('Q');
    else
        Serial.print(F("terminal "));
    Serial.print(input % 3 == 0 ? input / 3 + 1 : input / 3 * 2 + input % 3);
    Serial.print(F(" CH"));
    Serial.print(channelOf(input));
}

static void printResult(uint8_t input)
{
    const uint32_t result = transfer(SPI_READ, ADDR_RESULT + 4 * (channelOf(input) - 1), 0, 4);
    const uint8_t fault = result >> 24;
    printInput(input);
    Serial.print(F(" D6:"));
    Serial.print(digitalRead(LTC_INT_PIN));
    Serial.print(F(" fault:"));
    printHex(fault);
    if (fault == 0) // neither a fault nor the valid bit
    {
        Serial.println(F(" no result"));
        return;
    }
    Serial.print(' ');
    Serial.print(celsius(result));
    Serial.println(F(" C"));
}

// One step of the measurement. Each prints one line at most, 43 characters, and
// the next line comes POLL_MS later at the earliest, so printing never waits.
static void measure(unsigned long now)
{
    static enum : uint8_t { IN_RESET, STARTING, CONVERTING } state = IN_RESET;
    static unsigned long last = 0;
    static unsigned long wait = 0;
    static unsigned long started = 0;
    static uint8_t input = 0;

    if (now - last < wait)
        return;
    last = now;

    if (state == IN_RESET)
    {
        digitalWrite(RESET_PIN, HIGH);
        state = STARTING;
        wait = START_UP_MS;
        return;
    }
    const uint8_t status = readStatus();
    if (state == STARTING)
    {
        Serial.print(F("status "));
        printHex(status);
        Serial.println();
        if (status != DONE)
        {
            wait = STATUS_MS;
            return;
        }
        assignChannels();
        state = CONVERTING;
    }
    else
    {
        const bool done = status == (DONE | channelOf(input));
        if (!done && now - started < TIMEOUT_MS)
            return;
        if (done)
            printResult(input);
        else
        {
            printInput(input);
            Serial.println(F(" timeout"));
        }
        input = (input + 1) % INPUTS;
        if (!done)
        {
            digitalWrite(RESET_PIN, LOW);
            state = IN_RESET;
            wait = RESET_MS;
            return;
        }
    }
    transfer(SPI_WRITE, ADDR_STATUS, START | channelOf(input), 1);
    started = now;
    wait = POLL_MS;
}

void setup()
{
    // The flag of a watchdog reset keeps the watchdog on, at 16 ms, whatever
    // wdt_disable() does. Without a bootloader nothing else clears it.
    MCUSR = 0;
    wdt_disable();
    // Both go straight to the slot bus, which other Slices share.
    pinMode(INT_PIN, INPUT);
    pinMode(SYNC_PIN, INPUT);
    pinMode(LTC_INT_PIN, INPUT);
    // The LTC2983 stays in reset through the boot wait.
    digitalWrite(RESET_PIN, LOW);
    pinMode(RESET_PIN, OUTPUT);
    digitalWrite(CS_PIN, HIGH);
    pinMode(CS_PIN, OUTPUT);
    SPI.begin();
    estop.begin();
    statusLed.begin();
    statusLed.set(bsc::StatusLed::Boot);
    Serial.begin(115200);
    bsc::bootWait(estop, 1000, nullptr);
    wdt_enable(WDTO_1S);
}

void loop()
{
    wdt_reset();
    const unsigned long now = millis();
    estop.poll(now);
    statusLed.set(bsc::StatusLed::stateFor(estop.asserted(), false));
    measure(now);
}
