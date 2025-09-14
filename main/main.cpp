#define USE_BLINKS

#include <Arduino.h>
#include <WiFi.h>
#ifdef USE_BLINKS
#include "blinks.h"
#endif

constexpr uint8_t LED_PIN = 2;
constexpr uint8_t LED_LEVEL = LOW;
#ifdef USE_BLINKS
constexpr uint8_t LED_BRIGHT = 127; // 50%
#endif

constexpr uint8_t BTN_PIN = 9;
constexpr uint8_t BTN_LEVEL = LOW;

constexpr uint32_t SLEEP_TIME = 5000; // 5 sec.

#ifdef USE_BLINKS
blinks_handle_t blinks = nullptr;
#endif

static void wifiScan(void) {
  int16_t n;

  WiFi.persistent(false);
  WiFi.mode(WIFI_STA);
//  WiFi.setTxPower(WIFI_POWER_15dBm);
#ifdef USE_BLINKS
  ESP_ERROR_CHECK(blinks_update(blinks, 0, BLINK_4HZ, LED_BRIGHT));
#endif
  WiFi.scanNetworks(true);
  Serial.print("Scanning WiFi");
  while ((n = WiFi.scanComplete()) < 0) {
    if (n == WIFI_SCAN_FAILED) {
      Serial.println(" FAIL!");
      break;
    }
#ifndef USE_BLINKS
    digitalWrite(LED_PIN, LED_LEVEL);
    delay(50);
    digitalWrite(LED_PIN, ! LED_LEVEL);
#endif
    Serial.write('.');
#ifdef USE_BLINKS
    delay(250);
#else
    delay(250 - 50);
#endif
  }
#ifdef USE_BLINKS
  ESP_ERROR_CHECK(blinks_update(blinks, 0, BLINK_OFF, LED_BRIGHT));
#endif
  if (n >= 0) {
    Serial.printf(" OK (%d network(s) found)\n", n);
    for (auto i = 0; i < n; ++i) {
      Serial.printf("%ld\t%s\n", WiFi.channel(i), WiFi.SSID(i).c_str());
    }
  }
  WiFi.scanDelete();
}

void setup() {
#if CONFIG_XTAL_FREQ == 26
  Serial.begin(74880);
#else
  Serial.begin(115200);
#endif

#ifdef USE_BLINKS
  blinks = blinks_init();
  assert(blinks);
  ESP_ERROR_CHECK(blinks_add(blinks, (gpio_num_t)LED_PIN, LED_LEVEL, nullptr));
#else
  pinMode(LED_PIN, OUTPUT);
  digitalWrite(LED_PIN, ! LED_LEVEL);
#endif
  pinMode(BTN_PIN, INPUT_PULLUP);

#ifdef USE_BLINKS
  ESP_ERROR_CHECK(blinks_update(blinks, 0, BLINK_1HZ, LED_BRIGHT));
  delay(5000);
#else
  for (uint8_t i = 0; i < 10; ++i) { // Blinks 5 sec.
    digitalWrite(LED_PIN, ! digitalRead(LED_PIN));
    delay(500);
  }
#endif

  wifiScan();
  WiFi.mode(WIFI_OFF);

  gpio_wakeup_enable((gpio_num_t)BTN_PIN, BTN_LEVEL ? GPIO_INTR_HIGH_LEVEL : GPIO_INTR_LOW_LEVEL);
  esp_sleep_enable_gpio_wakeup();
  esp_sleep_enable_timer_wakeup(SLEEP_TIME * 1000);
  while (digitalRead(BTN_PIN) == BTN_LEVEL) {
    delay(1);
  }
#ifdef USE_BLINKS
  ESP_ERROR_CHECK(blinks_update(blinks, 0, BLINK_BREATH, LED_BRIGHT));
#endif
  Serial.println("Light sleep");
  Serial.flush();
  esp_light_sleep_start();
  esp_sleep_disable_wakeup_source(ESP_SLEEP_WAKEUP_GPIO);
#if CONFIG_XTAL_FREQ == 26
  Serial.begin(74880);
#else
  Serial.begin(115200);
#endif
  Serial.println("End of light sleep");

#ifdef USE_BLINKS
  ESP_ERROR_CHECK(blinks_update(blinks, 0, BLINK_ON, LED_BRIGHT));
#else
  digitalWrite(LED_PIN, LED_LEVEL);
#endif
  Serial.println("Deep sleep");
//  Serial.flush();
  delay(50);
//  esp_deep_sleep_disable_rom_logging();
  esp_deep_sleep_start();
}

void loop() {}
