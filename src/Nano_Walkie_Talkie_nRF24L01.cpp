/*
MIT License

Copyright (c) 2026 Alessandro Orlando

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.
*/

#include <Arduino.h>
#include <RF24.h>
#include <SPI.h>
#include <RF24Audio.h>
#include <U8g2lib.h>
#include <Wire.h>
#include "printf.h"

constexpr uint8_t CE_PIN = 7;
constexpr uint8_t CSN_PIN = 8;
constexpr uint8_t TALK_BUTTON_PIN = 3;
constexpr uint8_t CHANNEL_UP_BUTTON_PIN = 4;
constexpr uint8_t CHANNEL_DOWN_BUTTON_PIN = 5;
constexpr uint8_t RADIO_NUMBER = 0;
constexpr uint8_t CHANNEL_MIN = 1;
constexpr uint8_t CHANNEL_MAX = 125;
constexpr uint8_t DEFAULT_CHANNEL = 1;
constexpr unsigned long TALK_DEBOUNCE_MS = 20;
constexpr unsigned long CHANNEL_DEBOUNCE_MS = 80;
constexpr unsigned long UI_REFRESH_MS = 120;
constexpr unsigned long CHANNEL_ARROW_MS = 500;
constexpr bool USE_INPUT_PULLUP = true;

RF24 radio(CE_PIN, CSN_PIN);
RF24Audio rfAudio(radio, RADIO_NUMBER);
U8G2_SSD1306_128X64_NONAME_1_HW_I2C oled(U8G2_R0, U8X8_PIN_NONE);

const unsigned char ICON_RX[] U8X8_PROGMEM = {
  0x10, 0x30, 0x7E, 0xFF, 0x7E, 0x30, 0x10, 0x00
};

const unsigned char ICON_TX[] U8X8_PROGMEM = {
  0x08, 0x0C, 0x7E, 0xFF, 0x7E, 0x0C, 0x08, 0x00
};

const unsigned char ICON_CH_UP[] U8X8_PROGMEM = {
  0x10, 0x38, 0x7C, 0xFE, 0x10, 0x10, 0x10, 0x00
};

const unsigned char ICON_CH_DOWN[] U8X8_PROGMEM = {
  0x10, 0x10, 0x10, 0xFE, 0x7C, 0x38, 0x10, 0x00
};

volatile bool talkButtonChanged = false;
bool isTransmitting = false;
bool lastStableButtonState = false;
unsigned long lastTalkDebounceTime = 0;

bool lastChannelUpButtonState = false;
bool lastChannelDownButtonState = false;
unsigned long lastChannelUpDebounceTime = 0;
unsigned long lastChannelDownDebounceTime = 0;

uint8_t selectedChannel = DEFAULT_CHANNEL;
uint8_t signalStrength = 0;
unsigned long lastUiRefreshTime = 0;
int8_t lastChannelDirection = 0;
unsigned long lastChannelChangeTime = 0;

void talk();
void applyRadioMode(bool pressed);
bool isButtonPressed(bool rawPinState);
void handleTalkButton();
void handleChannelButtons();
void increaseChannel();
void decreaseChannel();
void updateSignalStrength();
void drawDisplay();

void setup() {
  Serial.begin(115200);
  printf_begin();
  radio.begin();
  radio.printDetails();
  rfAudio.begin();
  radio.setChannel(selectedChannel);

  pinMode(TALK_BUTTON_PIN, USE_INPUT_PULLUP ? INPUT_PULLUP : INPUT);
  pinMode(CHANNEL_UP_BUTTON_PIN, USE_INPUT_PULLUP ? INPUT_PULLUP : INPUT);
  pinMode(CHANNEL_DOWN_BUTTON_PIN, USE_INPUT_PULLUP ? INPUT_PULLUP : INPUT);

  lastStableButtonState = isButtonPressed(digitalRead(TALK_BUTTON_PIN));
  lastChannelUpButtonState = isButtonPressed(digitalRead(CHANNEL_UP_BUTTON_PIN));
  lastChannelDownButtonState = isButtonPressed(digitalRead(CHANNEL_DOWN_BUTTON_PIN));
  applyRadioMode(lastStableButtonState);

  attachInterrupt(digitalPinToInterrupt(TALK_BUTTON_PIN), talk, CHANGE);

  oled.begin();
  oled.setContrast(180);
  drawDisplay();
}

void talk() {
  talkButtonChanged = true;
}

void applyRadioMode(bool pressed) {
  if (pressed && !isTransmitting) {
    rfAudio.transmit();
    isTransmitting = true;
    return;
  }

  if (!pressed && isTransmitting) {
    rfAudio.receive();
    isTransmitting = false;
  }
}

bool isButtonPressed(bool rawPinState) {
  return USE_INPUT_PULLUP ? !rawPinState : rawPinState;
}

void loop() {
  handleTalkButton();
  handleChannelButtons();
  updateSignalStrength();

  unsigned long now = millis();
  if (now - lastUiRefreshTime >= UI_REFRESH_MS) {
    lastUiRefreshTime = now;
    drawDisplay();
  }
}

void handleTalkButton() {
  if (!talkButtonChanged) {
    return;
  }

  unsigned long now = millis();
  if (now - lastTalkDebounceTime < TALK_DEBOUNCE_MS) {
    return;
  }

  lastTalkDebounceTime = now;
  bool currentState = isButtonPressed(digitalRead(TALK_BUTTON_PIN));

  if (currentState != lastStableButtonState) {
    lastStableButtonState = currentState;
    applyRadioMode(currentState);
  }

  talkButtonChanged = false;
}

void handleChannelButtons() {
  unsigned long now = millis();
  bool currentUpState = isButtonPressed(digitalRead(CHANNEL_UP_BUTTON_PIN));
  bool currentDownState = isButtonPressed(digitalRead(CHANNEL_DOWN_BUTTON_PIN));

  if (currentUpState != lastChannelUpButtonState) {
    if (now - lastChannelUpDebounceTime >= CHANNEL_DEBOUNCE_MS) {
      lastChannelUpDebounceTime = now;
      lastChannelUpButtonState = currentUpState;

      if (currentUpState) {
        increaseChannel();
      }
    }
  }

  if (currentDownState != lastChannelDownButtonState) {
    if (now - lastChannelDownDebounceTime >= CHANNEL_DEBOUNCE_MS) {
      lastChannelDownDebounceTime = now;
      lastChannelDownButtonState = currentDownState;

      if (currentDownState) {
        decreaseChannel();
      }
    }
  }
}

void increaseChannel() {
  selectedChannel++;
  if (selectedChannel > CHANNEL_MAX) {
    selectedChannel = CHANNEL_MIN;
  }

  radio.setChannel(selectedChannel);
  signalStrength = 0;
  lastChannelDirection = 1;
  lastChannelChangeTime = millis();
}

void decreaseChannel() {
  if (selectedChannel <= CHANNEL_MIN) {
    selectedChannel = CHANNEL_MAX;
  } else {
    selectedChannel--;
  }

  radio.setChannel(selectedChannel);
  signalStrength = 0;
  lastChannelDirection = -1;
  lastChannelChangeTime = millis();
}

void updateSignalStrength() {
  if (isTransmitting) {
    return;
  }

  bool strongCarrier = radio.testRPD();

  if (strongCarrier) {
    if (signalStrength <= 79) {
      signalStrength += 20;
    } else {
      signalStrength = 100;
    }
    return;
  }

  if (signalStrength >= 4) {
    signalStrength -= 4;
  } else {
    signalStrength = 0;
  }
}

void drawDisplay() {
  oled.firstPage();
  do {
    oled.setFont(u8g2_font_6x12_tf);
    oled.drawStr(0, 12, "CH");
    oled.setCursor(20, 12);
    oled.print(selectedChannel);

    if (millis() - lastChannelChangeTime <= CHANNEL_ARROW_MS) {
      if (lastChannelDirection > 0) {
        oled.drawXBMP(44, 4, 8, 8, ICON_CH_UP);
      } else if (lastChannelDirection < 0) {
        oled.drawXBMP(44, 4, 8, 8, ICON_CH_DOWN);
      }
    }

    oled.drawStr(0, 28, "SIG");
    for (uint8_t bar = 0; bar < 4; bar++) {
      uint8_t x = 24 + (bar * 8);
      uint8_t h = (bar + 1) * 4;
      uint8_t y = 32 - h;
      oled.drawFrame(x, 32 - (bar + 1) * 5, 6, (bar + 1) * 5);

      uint8_t threshold = (bar + 1) * 25;
      if (signalStrength >= threshold) {
        oled.drawBox(x + 1, y + 1, 4, h - 1);
      }
    }

    oled.drawFrame(88, 2, 38, 16);
    if (isTransmitting) {
      oled.drawXBMP(92, 6, 8, 8, ICON_TX);
      oled.drawStr(102, 12, "TX");
    } else {
      oled.drawXBMP(92, 6, 8, 8, ICON_RX);
      oled.drawStr(102, 12, "RX");
    }

    oled.drawFrame(2, 48, 56, 14);
    if (lastChannelUpButtonState) {
      oled.drawBox(3, 49, 54, 12);
      oled.setDrawColor(0);
      oled.drawStr(20, 58, "UP");
      oled.setDrawColor(1);
    } else {
      oled.drawStr(20, 58, "UP");
    }

    oled.drawFrame(68, 48, 58, 14);
    if (lastChannelDownButtonState) {
      oled.drawBox(69, 49, 56, 12);
      oled.setDrawColor(0);
      oled.drawStr(84, 58, "DOWN");
      oled.setDrawColor(1);
    } else {
      oled.drawStr(84, 58, "DOWN");
    }
  } while (oled.nextPage());
}
