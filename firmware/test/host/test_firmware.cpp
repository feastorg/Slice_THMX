// The firmware against a model of the LTC2983 on the board's pins.
#include <Arduino.h>
#include <string.h>
#include <vector>
#include "check.h"
#include "../../src/main.cpp"

// The README's table: the channel of terminal 1 to 12.
static const int CHANNEL[13] = {0, 2, 1, 5, 4, 8, 7, 11, 10, 14, 13, 17, 16};

// Faults the hooks see: each is checked once, at the end.
static bool lockedAccess, badTransfer;

struct Ltc2983
{
    bool fitted = true;
    int stuck = 0;         // MISO when it is not
    bool hang = false;     // conversions do not end
    uint8_t ram[0x250];
    unsigned long resetMs = 0, startMs = 0;
    int converting = 0;    // the channel
    int resets = 0;
    std::vector<uint8_t> sent;
    double room = 22.5;    // every cold junction
    double probe[21];      // each channel's thermocouple, above its cold junction
    bool open[21];
    Ltc2983()
    {
        memset(ram, 0, sizeof ram);
        for (int i = 0; i < 21; i++)
            probe[i] = 0, open[i] = true;
    }
    uint32_t word(int channel) const
    {
        const uint8_t *p = ram + 0x200 + 4 * (channel - 1);
        return (uint32_t)p[0] << 24 | (uint32_t)p[1] << 16 | p[2] << 8 | p[3];
    }
    void powerOn() { memset(ram, 0, sizeof ram); resetMs = hostMs; converting = 0; }
    // 000h: silent for 100 ms, then 80h until 200 ms, then 40h.
    void tick()
    {
        const unsigned long up = hostMs - resetMs;
        if (hostLevel[9] == LOW || up < 100)
            ram[0] = 0;
        else if (up < 200)
            ram[0] = 0x80;
        else if (ram[0] == 0 || ram[0] == 0x80)
            ram[0] = 0x40;
        if (converting && !hang && hostMs - startMs >= 251)
        {
            const uint32_t w = word(converting);
            uint32_t r = 0;
            if (w == 0xE7000000)
                r = 0x01000000 | ((int32_t)(room * 1024) & 0xFFFFFF);
            else if ((w & 0xF83FFFFF) == 0x10300000 && word(w >> 22 & 31) == 0xE7000000)
                r = open[converting] ? 0x81000000 | (-999 * 1024 & 0xFFFFFF)
                                     : 0x01000000 | ((int32_t)((room + probe[converting]) * 1024) & 0xFFFFFF);
            for (int i = 0; i < 4; i++)
                ram[0x010 + 4 * (converting - 1) + i] = r >> (24 - 8 * i);
            ram[0] = 0x40 | converting;
            converting = 0;
        }
        hostLevel[6] = fitted && up >= 200 && !converting ? HIGH : LOW;
    }
    uint8_t transfer(uint8_t out)
    {
        sent.push_back(out);
        const int n = sent.size();
        if (n <= 3)
            return 0;
        const int a = (sent[1] << 8 | sent[2]) + n - 4;
        const bool ready = hostMs - resetMs >= 200 && !converting;
        if (a >= (int)sizeof ram || (sent[0] != 2 && sent[0] != 3))
        {
            badTransfer = true;
            return 0;
        }
        if (sent[0] == 3)
        {
            lockedAccess = lockedAccess || (a != 0 && !ready);
            return ram[a];
        }
        lockedAccess = lockedAccess || !ready;
        ram[a] = out;
        if (a == 0)
        {
            badTransfer = badTransfer || (out & 0xE0) != 0x80;
            converting = out & 31;
            startMs = hostMs;
        }
        return 0;
    }
};
static Ltc2983 ltc;

static uint8_t spi(uint8_t out)
{
    if (hostLevel[10] != LOW || hostLevel[9] != HIGH)
        badTransfer = true;
    return ltc.fitted ? ltc.transfer(out) : ltc.stuck;
}
static void onWrite(uint8_t pin, uint8_t v)
{
    if (pin == 10 && v == LOW && hostLevel[10] == HIGH)
        ltc.sent.clear();
    if (pin == 9 && v == HIGH && hostLevel[9] == LOW)
        ltc.powerOn(), ltc.resets++;
}

static bool led(int r, int g, int b)
{
    const uint8_t *f = bsc_host_led_frame; // green, red, blue
    return f[0] == g && f[1] == r && f[2] == b;
}
static size_t mostPrinted = 0; // in one pass
static std::string run(int ms)
{
    Serial.out.clear();
    while (ms--)
    {
        hostMs++;
        ltc.tick();
        const size_t before = Serial.out.size();
        loop();
        if (Serial.out.size() - before > mostPrinted)
            mostPrinted = Serial.out.size() - before;
    }
    return Serial.out;
}
static std::string fmt(const char *f, int a, int b = 0)
{
    char s[80];
    snprintf(s, sizeof s, f, a, b);
    return std::string(s) + "\r\n";
}
// A whole round, from Q1 to terminal 12, with one text for all open terminals.
static std::string round(const char *q, int closed = 0, const char *text = "")
{
    std::string s;
    for (int pair = 0; pair < 6; pair++)
    {
        s += fmt((std::string("Q%d CH%d ") + q).c_str(), pair + 1, 3 * pair + 3);
        for (int t = 2 * pair + 1; t <= 2 * pair + 2; t++)
            s += fmt((std::string("terminal %d CH%d ") +
                      (t == closed ? text : "D6:1 fault:81 -999.00 C")).c_str(), t, CHANNEL[t]);
    }
    return s;
}
static const int ROUND = 18 * 260; // 251 ms each, seen at the next look, every 10 ms

int main()
{
    // The sheet's table 9A, and its fault result.
    CHECK(celsius(0x017FFFFF) > 8191.99f && celsius(0x017FFFFF) <= 8192.0f);
    CHECK(celsius(0x01100000) == 1024.0f);
    CHECK(celsius(0x01000400) == 1.0f);
    CHECK(celsius(0x01000001) == 1.0f / 1024);
    CHECK(celsius(0x01000000) == 0.0f);
    CHECK(celsius(0x01FFFFFF) == -1.0f / 1024);
    CHECK(celsius(0x01FFFC00) == -1.0f);
    CHECK(celsius(0x01FBBB67) > -273.16f && celsius(0x01FBBB67) < -273.14f);
    CHECK(celsius(0x81F06400) == -999.0f);

    // Power-up with J1 pin 6 open: a stop.
    hostSpi = spi;
    hostOnWrite = onWrite;
    static bool blue = true; // all through the boot wait
    static bool inReset = true;
    hostOnRead = [] { blue = blue && led(0, 0, 50); inReset = inReset && hostLevel[9] == LOW; };
    hostMsStep = 1;
    setup();
    hostMsStep = 0;
    hostOnRead = nullptr;
    CHECK(blue && inReset);
    CHECK(Serial.baud == 115200);
    CHECK(SPI.begun);
    CHECK(hostMs >= 1000);
    CHECK(estop.asserted()); // the boot wait sampled the line

    // The watchdog went off before anything else, and came on after the wait.
    CHECK(hostWdtWentOff && hostWdtOffFirst);
    CHECK(hostWdtOn && hostWdtTimeout == WDTO_1S);
    CHECK(hostWdtOnMs >= 1000);

    // Inputs without pull-ups; the select HIGH and the reset LOW from the first
    // moment as outputs. The LED's D5 is set in its own header.
    for (int p = 0; p < 22; p++)
        CHECK(hostMode[p] == (p == 9 || p == 10 ? OUTPUT : (p >= 2 && p <= 4) || p == 6 ? INPUT : -1));
    CHECK(hostFirstLevel[10] == HIGH && hostFirstLevel[9] == LOW);

    // The status after the start-up, once, then a line for each channel.
    CHECK(run(300).empty());
    CHECK(run(1) == "status 40\r\n");
    CHECK(SPI.last.mode == SPI_MODE0 && SPI.last.clock == 1000000);
    // The page's example, and every other word by the README's table.
    CHECK(ltc.word(2) == 0x10F00000);
    for (int t = 1; t <= 12; t++)
        CHECK(ltc.word(CHANNEL[t]) == 0x10300000u + 0x400000u * (3 * ((t + 1) / 2)));
    for (int ch = 3; ch <= 18; ch += 3)
        CHECK(ltc.word(ch) == 0xE7000000);
    CHECK(ltc.word(19) == 0 && ltc.word(20) == 0);
    hostWdtResets = 0;
    CHECK(run(ROUND) == round("D6:1 fault:01 22.50 C"));
    CHECK(hostWdtResets == ROUND); // every pass
    CHECK(led(50, 0, 0));

    // The copper wire of step 8 on each terminal in turn, and a probe in ice water.
    for (int t = 1; t <= 12; t++)
    {
        ltc.open[CHANNEL[t]] = false;
        CHECK(run(ROUND) == round("D6:1 fault:01 22.50 C", t, "D6:1 fault:01 22.50 C"));
        ltc.probe[CHANNEL[t]] = -23.75;
        CHECK(run(ROUND) == round("D6:1 fault:01 22.50 C", t, "D6:1 fault:01 -1.25 C"));
        ltc.open[CHANNEL[t]] = true;
    }
    CHECK(ltc.resets == 1);

    // A result with no valid bit and no fault is no temperature.
    ltc.ram[0x208] = 0;
    CHECK(run(260) == "Q1 CH3 D6:1 fault:00 no result\r\n");
    ltc.ram[0x208] = 0xE7;

    // One conversion that does not end: 1 s, then a reset, the setup again and the
    // next channel.
    ltc.hang = true;
    CHECK(run(990).empty());
    CHECK(run(20) == "terminal 1 CH2 timeout\r\n");
    CHECK(hostLevel[9] == LOW);
    ltc.hang = false;
    CHECK(run(401) == "status 40\r\n");
    CHECK(ltc.resets == 2);
    CHECK(run(260) == "terminal 2 CH1 D6:1 fault:81 -999.00 C\r\n");

    // The +5VA goes and comes back with the Nano still running.
    ltc.fitted = false;
    CHECK(run(1500) == "Q2 CH6 timeout\r\nstatus 00\r\n");
    CHECK(run(3000) == "status 00\r\nstatus 00\r\nstatus 00\r\n");
    ltc.stuck = 0xFF;
    CHECK(run(1000) == "status FF\r\n");
    ltc.fitted = true;
    ltc.powerOn();
    CHECK(run(1000) == "status 40\r\n");
    CHECK(run(200) == "terminal 3 CH5 D6:1 fault:81 -999.00 C\r\n");
    // A dip that only resets it, in the middle of a conversion.
    ltc.powerOn();
    CHECK(run(1500) == "terminal 4 CH4 timeout\r\nstatus 40\r\n");
    ltc.open[8] = false;
    ltc.probe[8] = 77.5;
    run(260);
    CHECK(run(260) == "terminal 5 CH8 D6:1 fault:01 100.00 C\r\n");

    // MISO stuck at 40h, so that it looks ready: no temperature comes.
    ltc.fitted = false;
    ltc.stuck = 0x40;
    run(1500);
    CHECK(run(10000).find(" C\r") == std::string::npos);
    ltc.fitted = true;
    run(3000);

    // Released: green once the line has been high for the debounce time.
    hostLevel[2] = HIGH;
    run(20);
    CHECK(led(50, 0, 0));
    run(20);
    CHECK(led(0, 25, 0));
    // Pressed: red in the same pass, and the lines go on.
    hostLevel[2] = LOW;
    run(1);
    CHECK(led(50, 0, 0));
    CHECK(!run(300).empty());

    CHECK(mostPrinted <= 63); // fits the empty transmit buffer
    CHECK(hostWrites[2] + hostWrites[3] + hostWrites[4] + hostWrites[6] == 0); // no pull-up that way
    CHECK(!lockedAccess); // nothing but 000h during the start-up or a conversion
    CHECK(!badTransfer);
    return checkReport("test_firmware");
}
