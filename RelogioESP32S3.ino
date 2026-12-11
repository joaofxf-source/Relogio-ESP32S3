#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>
#include <Arduino_GFX_Library.h>
#include <BLEDevice.h>
#include <BLEServer.h>
#include <BLEUtils.h>
#include <Preferences.h>
#include "qrcode_local.h"
#include <Wire.h>
#include <math.h>
#include <time.h>
#include <sys/time.h>
#include <esp_system.h>
#include "secrets.h"
#include <OpenFontRender.h>
#include "ArialRegularTTF.h"
#include "NotoSans_Bold.h"
#include "IconAssets.h"

const int DISPLAY_WIDTH = 320;
const int DISPLAY_HEIGHT = 480;
const int BACKLIGHT_PIN = 1;
const int TOUCH_SDA_PIN = 4;
const int TOUCH_SCL_PIN = 8;
const uint8_t TOUCH_ADDRESS = 0x3B;

const uint8_t QR_VERSION = 8;
uint8_t qrModules[600];
Arduino_DataBus* displayBus = new Arduino_ESP32QSPI(45, 47, 21, 48, 40, 39);
Arduino_GFX* displayPanel = new Arduino_AXS15231B(displayBus, GFX_NOT_DEFINED, 0, false, DISPLAY_WIDTH, DISPLAY_HEIGHT);
Arduino_Canvas* display = new Arduino_Canvas(DISPLAY_WIDTH, DISPLAY_HEIGHT, displayPanel, 0, 0, 0);
OpenFontRender fontRenderer;
bool fontRendererReady = false;

const char* WIFI_SSID_1 = SECRET_WIFI_SSID_1;
const char* WIFI_PASS_1 = SECRET_WIFI_PASS_1;
const char* WIFI_SSID_2 = SECRET_WIFI_SSID_2;
const char* WIFI_PASS_2 = SECRET_WIFI_PASS_2;
const char* WIFI_SSID_3 = SECRET_WIFI_SSID_3;
const char* WIFI_PASS_3 = SECRET_WIFI_PASS_3;
const uint8_t MAX_SAVED_WIFI_NETWORKS = 5;
struct StoredWifiNetwork { String ssid; String password; };
StoredWifiNetwork savedWifiNetworks[MAX_SAVED_WIFI_NETWORKS];
uint8_t savedWifiNetworkCount = 0;

// Coordenadas padrão de Itaguaí - RJ. A cidade é confirmada pela geocodificação
// antes da primeira consulta do clima e também quando for alterada via BLE.
const float DEFAULT_WEATHER_LATITUDE = -22.8522f;
const float DEFAULT_WEATHER_LONGITUDE = -43.7753f;
float weatherLatitude = DEFAULT_WEATHER_LATITUDE;
float weatherLongitude = DEFAULT_WEATHER_LONGITUDE;
String locationName = "Regiao metropolitana";
bool locationFromPhone = false;
bool customLocationName = false;
String firmwareUploadDate = "--/--/----";
String firmwareUploadTime = "--:--:--";

const uint16_t COLOR_BG = 0x0841;
const uint16_t COLOR_PANEL = 0x10A3;
const uint16_t COLOR_WHITE = 0xFFFF;
const uint16_t COLOR_MUTED = 0x9CF3;
const uint16_t COLOR_MINT = 0x0539;
const uint16_t COLOR_FRAME_END = 0x0A8E;
const uint16_t COLOR_YELLOW = 0xFEA0;
const uint16_t COLOR_CORAL = 0xF2A6;
uint16_t accentColor = COLOR_MINT;
uint16_t dimAccentColor = COLOR_FRAME_END;
uint16_t clockColor = COLOR_WHITE;
uint16_t dateColor = COLOR_WHITE;
uint16_t temperatureColor = COLOR_WHITE;
uint16_t cityColor = COLOR_WHITE;
uint16_t syncColor = COLOR_WHITE;
uint16_t networkColor = COLOR_WHITE;
uint16_t weatherColor = COLOR_WHITE;
uint16_t infoColor = COLOR_WHITE;
uint8_t fontFamily = 0; // 0 = Arial, 1 = Noto Sans Bold
bool fontBold = false;
uint16_t clockFontSize = 120;
uint16_t dateFontSize = 26;
uint16_t temperatureFontSize = 20;
uint16_t cityFontSize = 20;
uint16_t syncFontSize = 20;
uint16_t networkFontSize = 16;
uint16_t weatherDetailFontSize = 16;
uint8_t accentMode = 0; // 0 = interface, 1 = somente relogio e borda

const char* FIRMWARE_VERSION = "12.1";
const char* FIRMWARE_BUILD_ID = __DATE__ " " __TIME__;
const char* CONFIG_PAGE_URL = "https://rawcdn.githack.com/joaofxf-source/Relogio-ESP32S3/b16bd95044a7dc14b1abcc8bab5d91a839f585ff/config.html";
const char* BLE_DEVICE_NAME = "Relogio-ESP32S3";
const char* BLE_SERVICE_UUID = "a11b0001-6f7a-4f4a-a534-4e8d1c6a9c01";
const char* BLE_CLOCK_FONT_UUID = "a11b0002-6f7a-4f4a-a534-4e8d1c6a9c01";
const char* BLE_DATE_FONT_UUID = "a11b0003-6f7a-4f4a-a534-4e8d1c6a9c01";
const char* BLE_ACCENT_UUID = "a11b0004-6f7a-4f4a-a534-4e8d1c6a9c01";
const char* BLE_CITY_UUID = "a11b0005-6f7a-4f4a-a534-4e8d1c6a9c01";
const char* BLE_LATITUDE_UUID = "a11b0006-6f7a-4f4a-a534-4e8d1c6a9c01";
const char* BLE_LONGITUDE_UUID = "a11b0007-6f7a-4f4a-a534-4e8d1c6a9c01";
const char* BLE_TEMPERATURE_FONT_UUID = "a11b0008-6f7a-4f4a-a534-4e8d1c6a9c01";
const char* BLE_CITY_FONT_UUID = "a11b0009-6f7a-4f4a-a534-4e8d1c6a9c01";
const char* BLE_SYNC_FONT_UUID = "a11b000a-6f7a-4f4a-a534-4e8d1c6a9c01";
const char* BLE_NETWORK_FONT_UUID = "a11b000b-6f7a-4f4a-a534-4e8d1c6a9c01";
const char* BLE_WEATHER_DETAIL_FONT_UUID = "a11b000c-6f7a-4f4a-a534-4e8d1c6a9c01";
const char* BLE_ACCENT_MODE_UUID = "a11b000d-6f7a-4f4a-a534-4e8d1c6a9c01";
const char* BLE_DATE_COLOR_UUID = "a11b000e-6f7a-4f4a-a534-4e8d1c6a9c01";
const char* BLE_TEMPERATURE_COLOR_UUID = "a11b000f-6f7a-4f4a-a534-4e8d1c6a9c01";
const char* BLE_CITY_COLOR_UUID = "a11b0010-6f7a-4f4a-a534-4e8d1c6a9c01";
const char* BLE_SYNC_COLOR_UUID = "a11b0011-6f7a-4f4a-a534-4e8d1c6a9c01";
const char* BLE_NETWORK_COLOR_UUID = "a11b0012-6f7a-4f4a-a534-4e8d1c6a9c01";
const char* BLE_WEATHER_COLOR_UUID = "a11b0013-6f7a-4f4a-a534-4e8d1c6a9c01";
const char* BLE_INFO_COLOR_UUID = "a11b0014-6f7a-4f4a-a534-4e8d1c6a9c01";
const char* BLE_LOCATION_MODE_UUID = "a11b0015-6f7a-4f4a-a534-4e8d1c6a9c01";
const char* BLE_FONT_FAMILY_UUID = "a11b0016-6f7a-4f4a-a534-4e8d1c6a9c01";
const char* BLE_FONT_BOLD_UUID = "a11b0017-6f7a-4f4a-a534-4e8d1c6a9c01";
const char* BLE_CLOCK_COLOR_UUID = "a11b0018-6f7a-4f4a-a534-4e8d1c6a9c01";
const char* BLE_WIFI_NETWORK_UUID = "a11b0019-6f7a-4f4a-a534-4e8d1c6a9c01";
const char* BLE_WIFI_LIST_UUID = "a11b001a-6f7a-4f4a-a534-4e8d1c6a9c01";
const char* BLE_CALENDAR_EVENT_UUID = "a11b001b-6f7a-4f4a-a534-4e8d1c6a9c01";
const char* BLE_CALENDAR_LIST_UUID = "a11b001c-6f7a-4f4a-a534-4e8d1c6a9c01";
const char* BLE_CALENDAR_NOTIFY_UUID = "a11b001d-6f7a-4f4a-a534-4e8d1c6a9c01";
const char* BLE_NTFY_TOPIC_UUID = "a11b001e-6f7a-4f4a-a534-4e8d1c6a9c01";
const char* BLE_NTFY_ENABLED_UUID = "a11b001f-6f7a-4f4a-a534-4e8d1c6a9c01";
const char* BLE_NTFY_TEST_UUID = "a11b0020-6f7a-4f4a-a534-4e8d1c6a9c01";
const char* BLE_PUSH_SCHEDULE_UUID = "a11b0022-6f7a-4f4a-a534-4e8d1c6a9c01";
const char* BLE_ALARM_SCHEDULE_UUID = "a11b0023-6f7a-4f4a-a534-4e8d1c6a9c01";
const char* BLE_CAL_MONTH_FONT_UUID = "a11b0024-6f7a-4f4a-a534-4e8d1c6a9c01";
const char* BLE_CAL_WEEK_FONT_UUID = "a11b0025-6f7a-4f4a-a534-4e8d1c6a9c01";
const char* BLE_CAL_DAY_FONT_UUID = "a11b0026-6f7a-4f4a-a534-4e8d1c6a9c01";
const char* BLE_CAL_MONTH_COLOR_UUID = "a11b0027-6f7a-4f4a-a534-4e8d1c6a9c01";
const char* BLE_CAL_WEEK_COLOR_UUID = "a11b0028-6f7a-4f4a-a534-4e8d1c6a9c01";
const char* BLE_CAL_DAY_COLOR_UUID = "a11b0029-6f7a-4f4a-a534-4e8d1c6a9c01";
const char* BLE_CAL_EVENT_COLOR_UUID = "a11b002a-6f7a-4f4a-a534-4e8d1c6a9c01";
const char* BLE_ALARM_LABEL_UUIDS[] = {
  "a11b002b-6f7a-4f4a-a534-4e8d1c6a9c01",
  "a11b002c-6f7a-4f4a-a534-4e8d1c6a9c01",
  "a11b002d-6f7a-4f4a-a534-4e8d1c6a9c01",
  "a11b002e-6f7a-4f4a-a534-4e8d1c6a9c01",
  "a11b002f-6f7a-4f4a-a534-4e8d1c6a9c01"
};
const char* BLE_CLOSE_SIZE_UUID = "a11b0030-6f7a-4f4a-a534-4e8d1c6a9c01";
const char* BLE_CLOSE_COLOR_UUID = "a11b0031-6f7a-4f4a-a534-4e8d1c6a9c01";
const char* BLE_QUICK_ALARM_UUID = "a11b0032-6f7a-4f4a-a534-4e8d1c6a9c01";
const char* BLE_TIMER_PRESET_UUID = "a11b0033-6f7a-4f4a-a534-4e8d1c6a9c01";
const char* BLE_TIMER_ACTION_UUID = "a11b0034-6f7a-4f4a-a534-4e8d1c6a9c01";
const char* BLE_STOPWATCH_ACTION_UUID = "a11b0035-6f7a-4f4a-a534-4e8d1c6a9c01";
const char* BLE_HOLIDAY_COUNTRY_UUID = "a11b0036-6f7a-4f4a-a534-4e8d1c6a9c01";
const char* BLE_HOLIDAY_REGION_UUID = "a11b0037-6f7a-4f4a-a534-4e8d1c6a9c01";
const char* BLE_HOLIDAY_CITY_UUID = "a11b0038-6f7a-4f4a-a534-4e8d1c6a9c01";
const char* BLE_ALARM_ICON_COLOR_UUID = "a11b0039-6f7a-4f4a-a534-4e8d1c6a9c01";
const char* BLE_TOOL_NUMBER_COLOR_UUID = "a11b003a-6f7a-4f4a-a534-4e8d1c6a9c01";
const char* BLE_TOOL_NUMBER_SIZE_UUID = "a11b003b-6f7a-4f4a-a534-4e8d1c6a9c01";
const char* BLE_TOOL_ICON_SIZE_UUID = "a11b003c-6f7a-4f4a-a534-4e8d1c6a9c01";
const char* BLE_WEATHER_REFRESH_UUID = "a11b003d-6f7a-4f4a-a534-4e8d1c6a9c01";
static const char NTFY_ROOT_CA[] PROGMEM = R"CERT(-----BEGIN CERTIFICATE-----
MIIFazCCA1OgAwIBAgIRAIIQz7DSQONZRGPgu2OCiwAwDQYJKoZIhvcNAQELBQAw
TzELMAkGA1UEBhMCVVMxKTAnBgNVBAoTIEludGVybmV0IFNlY3VyaXR5IFJlc2Vh
cmNoIEdyb3VwMRUwEwYDVQQDEwxJU1JHIFJvb3QgWDEwHhcNMTUwNjA0MTEwNDM4
WhcNMzUwNjA0MTEwNDM4WjBPMQswCQYDVQQGEwJVUzEpMCcGA1UEChMgSW50ZXJu
ZXQgU2VjdXJpdHkgUmVzZWFyY2ggR3JvdXAxFTATBgNVBAMTDElTUkcgUm9vdCBY
MTCCAiIwDQYJKoZIhvcNAQEBBQADggIPADCCAgoCggIBAK3oJHP0FDfzm54rVygc
h77ct984kIxuPOZXoHj3dcKi/vVqbvYATyjb3miGbESTtrFj/RQSa78f0uoxmyF+
0TM8ukj13Xnfs7j/EvEhmkvBioZxaUpmZmyPfjxwv60pIgbz5MDmgK7iS4+3mX6U
A5/TR5d8mUgjU+g4rk8Kb4Mu0UlXjIB0ttov0DiNewNwIRt18jA8+o+u3dpjq+sW
T8KOEUt+zwvo/7V3LvSye0rgTBIlDHCNAymg4VMk7BPZ7hm/ELNKjD+Jo2FR3qyH
B5T0Y3HsLuJvW5iB4YlcNHlsdu87kGJ55tukmi8mxdAQ4Q7e2RCOFvu396j3x+UC
B5iPNgiV5+I3lg02dZ77DnKxHZu8A/lJBdiB3QW0KtZB6awBdpUKD9jf1b0SHzUv
KBds0pjBqAlkd25HN7rOrFleaJ1/ctaJxQZBKT5ZPt0m9STJEadao0xAH0ahmbWn
OlFuhjuefXKnEgV4We0+UXgVCwOPjdAvBbI+e0ocS3MFEvzG6uBQE3xDk3SzynTn
jh8BCNAw1FtxNrQHusEwMFxIt4I7mKZ9YIqioymCzLq9gwQbooMDQaHWBfEbwrbw
qHyGO0aoSCqI3Haadr8faqU9GY/rOPNk3sgrDQoo//fb4hVC1CLQJ13hef4Y53CI
rU7m2Ys6xt0nUW7/vGT1M0NPAgMBAAGjQjBAMA4GA1UdDwEB/wQEAwIBBjAPBgNV
HRMBAf8EBTADAQH/MB0GA1UdDgQWBBR5tFnme7bl5AFzgAiIyBpY9umbbjANBgkq
hkiG9w0BAQsFAAOCAgEAVR9YqbyyqFDQDLHYGmkgJykIrGF1XIpu+ILlaS/V9lZL
ubhzEFnTIZd+50xx+7LSYK05qAvqFyFWhfFQDlnrzuBZ6brJFe+GnY+EgPbk6ZGQ
3BebYhtF8GaV0nxvwuo77x/Py9auJ/GpsMiu/X1+mvoiBOv/2X/qkSsisRcOj/KK
NFtY2PwByVS5uCbMiogziUwthDyC3+6WVwW6LLv3xLfHTjuCvjHIInNzktHCgKQ5
ORAzI4JMPJ+GslWYHb4phowim57iaztXOoJwTdwJx4nLCgdNbOhdjsnvzqvHu7Ur
TkXWStAmzOVyyghqpZXjFaH3pO3JLF+l+/+sKAIuvtd7u+Nxe5AW0wdeRlN8NwdC
jNPElpzVmbUq4JUagEiuTDkHzsxHpFKVK7q4+63SM1N95R1NbdWhscdCb+ZAJzVc
oyi3B43njTOQ5yOf+1CceWxG1bQVs5ZufpsMljq4Ui0/1lvh+wjChP4kqKOJ2qxq
4RgqsahDYVvTH9w7jXbyLeiNdd8XM2w9U/t7y0Ff/9yi0GE44Za4rF2LN9d11TPA
mRGunUHBcnWEvgJBQl9nJEiU0Zsnvgc/ubhPgXRR4Xq37Z0j4r7g1SgEEzwxA57d
emyPxgcYxn/eR44/KJ4EBs+lVDR3veyJm+kXQ99b21/+jh5Xos1AnX5iItreGCc=
-----END CERTIFICATE-----
)CERT";
Preferences settingsPreferences;
BLECharacteristic* bleClockFont = nullptr;
BLECharacteristic* bleDateFont = nullptr;
BLECharacteristic* bleAccent = nullptr;
BLECharacteristic* bleCity = nullptr;
BLECharacteristic* bleLatitude = nullptr;
BLECharacteristic* bleLongitude = nullptr;
BLECharacteristic* bleTemperatureFont = nullptr;
BLECharacteristic* bleCityFont = nullptr;
BLECharacteristic* bleSyncFont = nullptr;
BLECharacteristic* bleNetworkFont = nullptr;
BLECharacteristic* bleWeatherDetailFont = nullptr;
BLECharacteristic* bleAccentMode = nullptr;
BLECharacteristic* bleDateColor = nullptr;
BLECharacteristic* bleTemperatureColor = nullptr;
BLECharacteristic* bleCityColor = nullptr;
BLECharacteristic* bleSyncColor = nullptr;
BLECharacteristic* bleNetworkColor = nullptr;
BLECharacteristic* bleWeatherColor = nullptr;
BLECharacteristic* bleInfoColor = nullptr;
BLECharacteristic* bleLocationMode = nullptr;
BLECharacteristic* bleFontFamily = nullptr;
BLECharacteristic* bleFontBold = nullptr;
BLECharacteristic* bleClockColor = nullptr;
BLECharacteristic* bleWifiList = nullptr;
BLECharacteristic* bleCalendarList = nullptr;
BLECharacteristic* bleCalendarNotify = nullptr;
BLECharacteristic* bleNtfyTopic = nullptr;
BLECharacteristic* bleNtfyEnabled = nullptr;
BLECharacteristic* bleNtfyTest = nullptr;
BLECharacteristic* blePushSchedule = nullptr;
BLECharacteristic* bleAlarmSchedule = nullptr;
BLECharacteristic* bleAlarmLabels[5] = {};
BLECharacteristic* bleCloseSize = nullptr;
BLECharacteristic* bleCloseColor = nullptr;
BLECharacteristic* bleQuickAlarm = nullptr;
BLECharacteristic* bleTimerPreset = nullptr;
BLECharacteristic* bleTimerAction = nullptr;
BLECharacteristic* bleStopwatchAction = nullptr;
BLECharacteristic* bleHolidayCountry = nullptr;
BLECharacteristic* bleHolidayRegion = nullptr;
BLECharacteristic* bleHolidayCity = nullptr;
BLECharacteristic* bleAlarmIconColor = nullptr;
BLECharacteristic* bleToolNumberColor = nullptr;
BLECharacteristic* bleToolNumberSize = nullptr;
BLECharacteristic* bleToolIconSize = nullptr;
BLECharacteristic* bleWeatherRefresh = nullptr;
BLECharacteristic* bleCalendarMonthFont = nullptr;
BLECharacteristic* bleCalendarWeekFont = nullptr;
BLECharacteristic* bleCalendarDayFont = nullptr;
BLECharacteristic* bleCalendarMonthColor = nullptr;
BLECharacteristic* bleCalendarWeekColor = nullptr;
BLECharacteristic* bleCalendarDayColor = nullptr;
BLECharacteristic* bleCalendarEventColor = nullptr;
QueueHandle_t bleSettingsQueue = nullptr;
volatile bool bleClientConnected = false;
bool lastBLEInfoState = false;
unsigned long lastBLEInfoRefreshMs = 0;

struct BLESettingMessage {
  uint8_t setting;
  char value[110];
};

enum BLESetting : uint8_t {
  BLE_SETTING_CLOCK_FONT,
  BLE_SETTING_DATE_FONT,
  BLE_SETTING_ACCENT,
  BLE_SETTING_CITY,
  BLE_SETTING_LATITUDE,
  BLE_SETTING_LONGITUDE,
  BLE_SETTING_TEMPERATURE_FONT,
  BLE_SETTING_CITY_FONT,
  BLE_SETTING_SYNC_FONT,
  BLE_SETTING_NETWORK_FONT,
  BLE_SETTING_WEATHER_DETAIL_FONT,
  BLE_SETTING_ACCENT_MODE,
  BLE_SETTING_DATE_COLOR,
  BLE_SETTING_TEMPERATURE_COLOR,
  BLE_SETTING_CITY_COLOR,
  BLE_SETTING_SYNC_COLOR,
  BLE_SETTING_NETWORK_COLOR,
  BLE_SETTING_WEATHER_COLOR,
  BLE_SETTING_INFO_COLOR,
  BLE_SETTING_LOCATION_MODE,
  BLE_SETTING_FONT_FAMILY,
  BLE_SETTING_FONT_BOLD,
  BLE_SETTING_CLOCK_COLOR,
  BLE_SETTING_WIFI_NETWORK,
  BLE_SETTING_CALENDAR_EVENT,
  BLE_SETTING_CALENDAR_NOTIFY,
  BLE_SETTING_NTFY_TOPIC,
  BLE_SETTING_NTFY_ENABLED,
  BLE_SETTING_NTFY_TEST,
  BLE_SETTING_PUSH_SCHEDULE,
  BLE_SETTING_ALARM_SCHEDULE,
  BLE_SETTING_ALARM_LABEL_1,
  BLE_SETTING_ALARM_LABEL_2,
  BLE_SETTING_ALARM_LABEL_3,
  BLE_SETTING_ALARM_LABEL_4,
  BLE_SETTING_ALARM_LABEL_5,
  BLE_SETTING_CAL_MONTH_FONT,
  BLE_SETTING_CAL_WEEK_FONT,
  BLE_SETTING_CAL_DAY_FONT,
  BLE_SETTING_CAL_MONTH_COLOR,
  BLE_SETTING_CAL_WEEK_COLOR,
  BLE_SETTING_CAL_DAY_COLOR,
  BLE_SETTING_CAL_EVENT_COLOR,
  BLE_SETTING_CLOSE_SIZE, BLE_SETTING_CLOSE_COLOR, BLE_SETTING_QUICK_ALARM,
  BLE_SETTING_TIMER_PRESET, BLE_SETTING_TIMER_ACTION, BLE_SETTING_STOPWATCH_ACTION,
  BLE_SETTING_HOLIDAY_COUNTRY, BLE_SETTING_HOLIDAY_REGION, BLE_SETTING_HOLIDAY_CITY,
  BLE_SETTING_ALARM_ICON_COLOR, BLE_SETTING_TOOL_NUMBER_COLOR,
  BLE_SETTING_TOOL_NUMBER_SIZE, BLE_SETTING_TOOL_ICON_SIZE, BLE_SETTING_WEATHER_REFRESH
};

class SettingsCharacteristicCallbacks : public BLECharacteristicCallbacks {
  void onWrite(BLECharacteristic* characteristic) override {
    String uuid = characteristic->getUUID().toString();
    BLESettingMessage message{};
    if (uuid == BLE_CLOCK_FONT_UUID) message.setting = BLE_SETTING_CLOCK_FONT;
    else if (uuid == BLE_DATE_FONT_UUID) message.setting = BLE_SETTING_DATE_FONT;
    else if (uuid == BLE_ACCENT_UUID) message.setting = BLE_SETTING_ACCENT;
    else if (uuid == BLE_CITY_UUID) message.setting = BLE_SETTING_CITY;
    else if (uuid == BLE_LATITUDE_UUID) message.setting = BLE_SETTING_LATITUDE;
    else if (uuid == BLE_LONGITUDE_UUID) message.setting = BLE_SETTING_LONGITUDE;
    else if (uuid == BLE_TEMPERATURE_FONT_UUID) message.setting = BLE_SETTING_TEMPERATURE_FONT;
    else if (uuid == BLE_CITY_FONT_UUID) message.setting = BLE_SETTING_CITY_FONT;
    else if (uuid == BLE_SYNC_FONT_UUID) message.setting = BLE_SETTING_SYNC_FONT;
    else if (uuid == BLE_NETWORK_FONT_UUID) message.setting = BLE_SETTING_NETWORK_FONT;
    else if (uuid == BLE_WEATHER_DETAIL_FONT_UUID) message.setting = BLE_SETTING_WEATHER_DETAIL_FONT;
    else if (uuid == BLE_ACCENT_MODE_UUID) message.setting = BLE_SETTING_ACCENT_MODE;
    else if (uuid == BLE_DATE_COLOR_UUID) message.setting = BLE_SETTING_DATE_COLOR;
    else if (uuid == BLE_TEMPERATURE_COLOR_UUID) message.setting = BLE_SETTING_TEMPERATURE_COLOR;
    else if (uuid == BLE_CITY_COLOR_UUID) message.setting = BLE_SETTING_CITY_COLOR;
    else if (uuid == BLE_SYNC_COLOR_UUID) message.setting = BLE_SETTING_SYNC_COLOR;
    else if (uuid == BLE_NETWORK_COLOR_UUID) message.setting = BLE_SETTING_NETWORK_COLOR;
    else if (uuid == BLE_WEATHER_COLOR_UUID) message.setting = BLE_SETTING_WEATHER_COLOR;
    else if (uuid == BLE_INFO_COLOR_UUID) message.setting = BLE_SETTING_INFO_COLOR;
    else if (uuid == BLE_LOCATION_MODE_UUID) message.setting = BLE_SETTING_LOCATION_MODE;
    else if (uuid == BLE_FONT_FAMILY_UUID) message.setting = BLE_SETTING_FONT_FAMILY;
    else if (uuid == BLE_FONT_BOLD_UUID) message.setting = BLE_SETTING_FONT_BOLD;
    else if (uuid == BLE_CLOCK_COLOR_UUID) message.setting = BLE_SETTING_CLOCK_COLOR;
    else if (uuid == BLE_WIFI_NETWORK_UUID) message.setting = BLE_SETTING_WIFI_NETWORK;
    else if (uuid == BLE_CALENDAR_EVENT_UUID) message.setting = BLE_SETTING_CALENDAR_EVENT;
    else if (uuid == BLE_CALENDAR_NOTIFY_UUID) message.setting = BLE_SETTING_CALENDAR_NOTIFY;
    else if (uuid == BLE_NTFY_TOPIC_UUID) message.setting = BLE_SETTING_NTFY_TOPIC;
    else if (uuid == BLE_NTFY_ENABLED_UUID) message.setting = BLE_SETTING_NTFY_ENABLED;
    else if (uuid == BLE_NTFY_TEST_UUID) message.setting = BLE_SETTING_NTFY_TEST;
    else if (uuid == BLE_PUSH_SCHEDULE_UUID) message.setting = BLE_SETTING_PUSH_SCHEDULE;
    else if (uuid == BLE_ALARM_SCHEDULE_UUID) message.setting = BLE_SETTING_ALARM_SCHEDULE;
    else if (uuid == BLE_ALARM_LABEL_UUIDS[0]) message.setting = BLE_SETTING_ALARM_LABEL_1;
    else if (uuid == BLE_ALARM_LABEL_UUIDS[1]) message.setting = BLE_SETTING_ALARM_LABEL_2;
    else if (uuid == BLE_ALARM_LABEL_UUIDS[2]) message.setting = BLE_SETTING_ALARM_LABEL_3;
    else if (uuid == BLE_ALARM_LABEL_UUIDS[3]) message.setting = BLE_SETTING_ALARM_LABEL_4;
    else if (uuid == BLE_ALARM_LABEL_UUIDS[4]) message.setting = BLE_SETTING_ALARM_LABEL_5;
    else if (uuid == BLE_CAL_MONTH_FONT_UUID) message.setting = BLE_SETTING_CAL_MONTH_FONT;
    else if (uuid == BLE_CAL_WEEK_FONT_UUID) message.setting = BLE_SETTING_CAL_WEEK_FONT;
    else if (uuid == BLE_CAL_DAY_FONT_UUID) message.setting = BLE_SETTING_CAL_DAY_FONT;
    else if (uuid == BLE_CAL_MONTH_COLOR_UUID) message.setting = BLE_SETTING_CAL_MONTH_COLOR;
    else if (uuid == BLE_CAL_WEEK_COLOR_UUID) message.setting = BLE_SETTING_CAL_WEEK_COLOR;
    else if (uuid == BLE_CAL_DAY_COLOR_UUID) message.setting = BLE_SETTING_CAL_DAY_COLOR;
    else if (uuid == BLE_CAL_EVENT_COLOR_UUID) message.setting = BLE_SETTING_CAL_EVENT_COLOR;
    else if (uuid == BLE_CLOSE_SIZE_UUID) message.setting = BLE_SETTING_CLOSE_SIZE;
    else if (uuid == BLE_CLOSE_COLOR_UUID) message.setting = BLE_SETTING_CLOSE_COLOR;
    else if (uuid == BLE_QUICK_ALARM_UUID) message.setting = BLE_SETTING_QUICK_ALARM;
    else if (uuid == BLE_TIMER_PRESET_UUID) message.setting = BLE_SETTING_TIMER_PRESET;
    else if (uuid == BLE_TIMER_ACTION_UUID) message.setting = BLE_SETTING_TIMER_ACTION;
    else if (uuid == BLE_STOPWATCH_ACTION_UUID) message.setting = BLE_SETTING_STOPWATCH_ACTION;
    else if (uuid == BLE_HOLIDAY_COUNTRY_UUID) message.setting = BLE_SETTING_HOLIDAY_COUNTRY;
    else if (uuid == BLE_HOLIDAY_REGION_UUID) message.setting = BLE_SETTING_HOLIDAY_REGION;
    else if (uuid == BLE_HOLIDAY_CITY_UUID) message.setting = BLE_SETTING_HOLIDAY_CITY;
    else if (uuid == BLE_ALARM_ICON_COLOR_UUID) message.setting = BLE_SETTING_ALARM_ICON_COLOR;
    else if (uuid == BLE_TOOL_NUMBER_COLOR_UUID) message.setting = BLE_SETTING_TOOL_NUMBER_COLOR;
    else if (uuid == BLE_TOOL_NUMBER_SIZE_UUID) message.setting = BLE_SETTING_TOOL_NUMBER_SIZE;
    else if (uuid == BLE_TOOL_ICON_SIZE_UUID) message.setting = BLE_SETTING_TOOL_ICON_SIZE;
    else if (uuid == BLE_WEATHER_REFRESH_UUID) message.setting = BLE_SETTING_WEATHER_REFRESH;
    else return;

    String value = characteristic->getValue();
    bool alarmLabelCharacteristic = false;
    for (const char* labelUuid : BLE_ALARM_LABEL_UUIDS) {
      if (uuid == labelUuid) { alarmLabelCharacteristic = true; break; }
    }
    if ((value.isEmpty() && uuid != BLE_ALARM_SCHEDULE_UUID && uuid != BLE_PUSH_SCHEDULE_UUID && !alarmLabelCharacteristic) || value.length() >= sizeof(message.value)) return;
    value.toCharArray(message.value, sizeof(message.value));
    if (bleSettingsQueue && xQueueSend(bleSettingsQueue, &message, pdMS_TO_TICKS(100)) != pdTRUE) {
      Serial.println("Fila BLE cheia: configuracao descartada para proteger o relogio.");
    }
  }
};

class ClockBLEServerCallbacks : public BLEServerCallbacks {
  void onConnect(BLEServer*) override {
    bleClientConnected = true;
  }

  void onDisconnect(BLEServer* server) override {
    bleClientConnected = false;
    server->startAdvertising();
  }
};

enum ClockFrameMode : uint8_t {
  FRAME_AROUND_TIME,
  FRAME_AROUND_SCREEN
};

const ClockFrameMode CLOCK_FRAME_MODE = FRAME_AROUND_SCREEN;

struct WeatherData {
  float current = NAN;
  float minimum = NAN;
  float maximum = NAN;
  float cloudCover = NAN;
  float precipitation = NAN;
  float rain = NAN;
  int rainProbability = -1;
  int code = -1;
  int isDay = 1;
  float nextMinimum[2] = {NAN, NAN};
  float nextMaximum[2] = {NAN, NAN};
  int nextCode[2] = {-1, -1};
  String nextDate[2];
  bool valid = false;
};

const uint8_t MAX_CALENDAR_EVENTS = 8;
const uint8_t MAX_CALENDAR_TITLE_LENGTH = 32;
struct CalendarEvent { String date; String title; };
CalendarEvent calendarEvents[MAX_CALENDAR_EVENTS];
uint8_t calendarEventCount = 0;
struct PublicHoliday { String date; String name; };
PublicHoliday publicHolidays[48];
uint8_t publicHolidayCount = 0;
String holidayCountry = "BR";
String holidayRegion = "BR-RJ";
String holidayCity = "Itaguai";
int holidayLoadedYear = 0;
unsigned long lastHolidayFetchMs = 0;
unsigned long lastHolidayAttemptMs = 0;
int calendarViewYear = 2026;
int calendarViewMonth = 0;
int selectedCalendarDay = 1;

WeatherData weather;
int activePage = 0; // 0 home, 1 Wi-Fi, 2 weather, 3 info, 4 calendar, 5 notifications, 6-9 alarm tools
int lastClockMinute = -1;
unsigned long lastFramePaintMs = 0;
float lastFrameProgress = 0.0f;
unsigned long lastWeatherUpdate = 0;
const unsigned long WEATHER_INTERVAL_MS = 30UL * 60UL * 1000UL;
bool manualWeatherUpdateRequested = false;
bool usbWeatherRequestPending = false;
unsigned long usbWeatherRequestMs = 0;
String usbWeatherInput;
bool locationNeedsLookup = true;
bool calendarReminderEnabled = true;
bool pushNotificationsEnabled = false;
bool ntfyTestRequested = false;
bool alarmActive = false;
bool alarmInvertPhase = false;
String alarmScheduleTimes;
String alarmDescriptions[5];
String activeAlarmDescription;
int closeIconSize = 22;
uint16_t closeIconColor = COLOR_WHITE;
uint16_t alarmIconColor = COLOR_WHITE;
uint16_t toolNumberColor = COLOR_WHITE;
uint8_t toolNumberSize = 36;
uint8_t toolIconSize = 14;
bool quickAlarmSet = false;
int quickAlarmHour = 7;
int quickAlarmMinute = 0;
String quickAlarmDate;
bool stopwatchRunning = false;
unsigned long stopwatchStartedMs = 0;
unsigned long stopwatchElapsedMs = 0;
bool timerRunning = false;
uint32_t timerSetSeconds = 300;
unsigned long timerStartedMs = 0;
unsigned long timerRemainingMs = 300000;
String lastAlarmMarker;
unsigned long lastAlarmBlinkMs = 0;
String ntfyTopic;
String lastCalendarPushMarker;
unsigned long lastCalendarPushAttemptMs = 0;
unsigned long calendarPushRetryDelayMs = 300000UL;
String pushNotificationTimes = "08:00";
String calendarNotificationScreenDate;
uint8_t calendarMonthFontSize = 21;
uint8_t calendarWeekdayFontSize = 13;
uint8_t calendarDayFontSize = 16;
uint16_t calendarMonthColor = COLOR_WHITE;
uint16_t calendarWeekdayColor = COLOR_MUTED;
uint16_t calendarDayColor = COLOR_WHITE;
uint16_t calendarEventColor = COLOR_MINT;
bool wifiAttemptActive = false;
bool wifiWasConnected = false;
int wifiAttemptIndex = 0;
unsigned long wifiAttemptStartedMs = 0;
unsigned long wifiNextCycleMs = 0;
bool clockHasCachedTime = false;
struct tm cachedClockTime = {};
unsigned long cachedClockAtMs = 0;

bool touchIsDown = false;
uint8_t touchReleaseReads = 0;
int touchStartX = 0;
int touchStartY = 0;
int touchLastX = 0;
int touchLastY = 0;

const char* weekdays[] = {"DOM", "SEG", "TER", "QUA", "QUI", "SEX", "SAB"};

int getWifiCandidateCount() {
  return 3 + savedWifiNetworkCount;
}

bool getWifiCandidate(int index, String& ssid, String& password) {
  const char* builtInSsids[] = {WIFI_SSID_3, WIFI_SSID_1, WIFI_SSID_2};
  const char* builtInPasswords[] = {WIFI_PASS_3, WIFI_PASS_1, WIFI_PASS_2};
  if (index >= 0 && index < 3) {
    ssid = builtInSsids[index];
    password = builtInPasswords[index];
  } else {
    int savedIndex = index - 3;
    if (savedIndex < 0 || savedIndex >= savedWifiNetworkCount) return false;
    ssid = savedWifiNetworks[savedIndex].ssid;
    password = savedWifiNetworks[savedIndex].password;
  }
  return !ssid.isEmpty();
}

void loadSavedWifiNetworks() {
  Preferences wifiPreferences;
  wifiPreferences.begin("clockwifi", true);
  savedWifiNetworkCount = min((int)wifiPreferences.getUChar("count", 0), (int)MAX_SAVED_WIFI_NETWORKS);
  for (uint8_t index = 0; index < savedWifiNetworkCount; index++) {
    char ssidKey[8];
    char passKey[8];
    snprintf(ssidKey, sizeof(ssidKey), "ssid%u", index);
    snprintf(passKey, sizeof(passKey), "pass%u", index);
    savedWifiNetworks[index].ssid = wifiPreferences.getString(ssidKey, "");
    savedWifiNetworks[index].password = wifiPreferences.getString(passKey, "");
  }
  wifiPreferences.end();
}

bool persistSavedWifiNetworks() {
  Preferences wifiPreferences;
  if (!wifiPreferences.begin("clockwifi", false)) return false;
  bool saved = true;
  for (uint8_t index = 0; index < savedWifiNetworkCount; index++) {
    char ssidKey[8];
    char passKey[8];
    snprintf(ssidKey, sizeof(ssidKey), "ssid%u", index);
    snprintf(passKey, sizeof(passKey), "pass%u", index);
    saved = wifiPreferences.putString(ssidKey, savedWifiNetworks[index].ssid) > 0 && saved;
    saved = wifiPreferences.putString(passKey, savedWifiNetworks[index].password) > 0 && saved;
  }
  if (saved) saved = wifiPreferences.putUChar("count", savedWifiNetworkCount) == sizeof(uint8_t);
  wifiPreferences.end();
  return saved;
}

String getSavedWifiNames();

bool removeSavedWifiNetwork(uint8_t index) {
  if (index >= savedWifiNetworkCount) return false;
  StoredWifiNetwork previous[MAX_SAVED_WIFI_NETWORKS];
  const uint8_t previousCount = savedWifiNetworkCount;
  for (uint8_t item = 0; item < previousCount; item++) previous[item] = savedWifiNetworks[item];
  for (uint8_t item = index; item + 1 < savedWifiNetworkCount; item++) savedWifiNetworks[item] = savedWifiNetworks[item + 1];
  savedWifiNetworkCount--;
  if (!persistSavedWifiNetworks()) {
    savedWifiNetworkCount = previousCount;
    for (uint8_t item = 0; item < previousCount; item++) savedWifiNetworks[item] = previous[item];
    return false;
  }
  Preferences wifiPreferences;
  if (wifiPreferences.begin("clockwifi", false)) {
    char staleSsidKey[8];
    char stalePassKey[8];
    snprintf(staleSsidKey, sizeof(staleSsidKey), "ssid%u", previousCount - 1);
    snprintf(stalePassKey, sizeof(stalePassKey), "pass%u", previousCount - 1);
    wifiPreferences.remove(staleSsidKey);
    wifiPreferences.remove(stalePassKey);
    wifiPreferences.end();
  }
  if (bleWifiList) bleWifiList->setValue(getSavedWifiNames());
  return true;
}

String getSavedWifiNames() {
  String names;
  for (uint8_t index = 0; index < savedWifiNetworkCount; index++) {
    if (!names.isEmpty()) names += '\n';
    names += savedWifiNetworks[index].ssid;
  }
  return names;
}

bool isLeapYear(int year) {
  return (year % 4 == 0 && year % 100 != 0) || year % 400 == 0;
}

String normalizeLocationName(const String& input);

int daysInCalendarMonth(int year, int month) {
  static const uint8_t monthDays[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
  if (month < 1 || month > 12) return 0;
  if (month == 2 && isLeapYear(year)) return 29;
  return monthDays[month - 1];
}

bool isValidCalendarDate(const String& date) {
  if (date.length() != 10 || date[4] != '-' || date[7] != '-') return false;
  for (uint8_t i = 0; i < date.length(); i++) {
    if (i == 4 || i == 7) continue;
    if (!isDigit(date[i])) return false;
  }
  int year = date.substring(0, 4).toInt();
  int month = date.substring(5, 7).toInt();
  int day = date.substring(8, 10).toInt();
  return year >= 2000 && month >= 1 && month <= 12 && day >= 1 && day <= daysInCalendarMonth(year, month);
}

String getCalendarEventList() {
  String result;
  for (uint8_t i = 0; i < calendarEventCount; i++) {
    if (i) result += '\n';
    result += calendarEvents[i].date;
    result += '|';
    result += calendarEvents[i].title;
  }
  return result;
}

bool persistCalendarEvents(const String& serialized) {
  Preferences preferences;
  if (!preferences.begin("clockcal", false)) return false;
  bool saved = preferences.putString("events", serialized) > 0;
  preferences.end();
  return saved;
}

void loadCalendarEvents() {
  Preferences preferences;
  if (!preferences.begin("clockcal", true)) return;
  String serialized = preferences.getString("events", "");
  preferences.end();
  calendarEventCount = 0;
  int start = 0;
  while (start < serialized.length() && calendarEventCount < MAX_CALENDAR_EVENTS) {
    int end = serialized.indexOf('\n', start);
    if (end < 0) end = serialized.length();
    String row = serialized.substring(start, end);
    int separator = row.indexOf('|');
    if (separator == 10) {
      String date = row.substring(0, separator);
      String title = row.substring(separator + 1);
      if (isValidCalendarDate(date) && !title.isEmpty() && title.length() <= MAX_CALENDAR_TITLE_LENGTH) {
        calendarEvents[calendarEventCount].date = date;
        calendarEvents[calendarEventCount].title = title;
        calendarEventCount++;
      }
    }
    start = end + 1;
  }
  if (bleCalendarList) bleCalendarList->setValue(getCalendarEventList());
}

bool storeCalendarEvent(const String& value) {
  if (value == "CLEAR") {
    if (!persistCalendarEvents("")) return false;
    calendarEventCount = 0;
    if (bleCalendarList) bleCalendarList->setValue("");
    return true;
  }

  int separator = value.indexOf('|');
  if (separator != 10) return false;
  String date = value.substring(0, separator);
  String title = normalizeLocationName(value.substring(separator + 1));
  if (!isValidCalendarDate(date) || title.isEmpty() || title.length() > MAX_CALENDAR_TITLE_LENGTH || title.indexOf('\n') >= 0) return false;
  for (uint8_t i = 0; i < calendarEventCount; i++) {
    if (calendarEvents[i].date == date && calendarEvents[i].title == title) return true;
  }
  if (calendarEventCount >= MAX_CALENDAR_EVENTS) return false;
  calendarEvents[calendarEventCount].date = date;
  calendarEvents[calendarEventCount].title = title;
  calendarEventCount++;
  if (!persistCalendarEvents(getCalendarEventList())) {
    calendarEventCount--;
    calendarEvents[calendarEventCount].date = "";
    calendarEvents[calendarEventCount].title = "";
    return false;
  }
  if (bleCalendarList) bleCalendarList->setValue(getCalendarEventList());
  return true;
}

uint8_t countEventsOnDate(const String& date) {
  uint8_t count = 0;
  for (uint8_t i = 0; i < calendarEventCount; i++) if (calendarEvents[i].date == date) count++;
  return count;
}

uint8_t countHolidaysOnDate(const String& date) {
  uint8_t count = 0;
  for (uint8_t i = 0; i < publicHolidayCount; i++) if (publicHolidays[i].date == date) count++;
  return count;
}

String firstHolidayOnDate(const String& date) {
  for (uint8_t i = 0; i < publicHolidayCount; i++) if (publicHolidays[i].date == date) return publicHolidays[i].name;
  return "";
}

String firstEventOnDate(const String& date) {
  for (uint8_t i = 0; i < calendarEventCount; i++) if (calendarEvents[i].date == date) return calendarEvents[i].title;
  return "";
}

bool storeWifiNetwork(const String& ssid, const String& password) {
  if (ssid.isEmpty() || ssid.length() > 32 || password.length() > 63) return false;
  const uint8_t previousCount = savedWifiNetworkCount;
  int target = -1;
  for (uint8_t index = 0; index < savedWifiNetworkCount; index++) {
    if (savedWifiNetworks[index].ssid == ssid) { target = index; break; }
  }
  if (target < 0) {
    if (savedWifiNetworkCount >= MAX_SAVED_WIFI_NETWORKS) return false;
    target = savedWifiNetworkCount++;
  }
  const String previousSsid = savedWifiNetworks[target].ssid;
  const String previousPassword = savedWifiNetworks[target].password;
  savedWifiNetworks[target].ssid = ssid;
  savedWifiNetworks[target].password = password;
  if (!persistSavedWifiNetworks()) {
    savedWifiNetworkCount = previousCount;
    savedWifiNetworks[target].ssid = previousSsid;
    savedWifiNetworks[target].password = previousPassword;
    return false;
  }
  if (bleWifiList) bleWifiList->setValue(getSavedWifiNames());
  return true;
}

void startWifiAttempt() {
  if (WiFi.status() == WL_CONNECTED || wifiAttemptActive) return;
  int candidateCount = getWifiCandidateCount();
  if (candidateCount == 0) return;
  if (wifiAttemptIndex >= candidateCount) {
    wifiAttemptIndex = 0;
    wifiNextCycleMs = millis() + 15000;
    return;
  }
  String ssid;
  String password;
  if (!getWifiCandidate(wifiAttemptIndex, ssid, password)) {
    wifiAttemptIndex++;
    return;
  }
  Serial.printf("Tentando Wi-Fi salvo (%d/%d)\n", wifiAttemptIndex + 1, candidateCount);
  WiFi.disconnect(false, false);
  WiFi.begin(ssid.c_str(), password.c_str());
  wifiAttemptStartedMs = millis();
  wifiAttemptActive = true;
}

void connectToKnownNetworks() {
  loadSavedWifiNetworks();
  WiFi.mode(WIFI_STA);
  WiFi.setSleep(false);
  WiFi.setAutoReconnect(true);
  wifiAttemptIndex = 0;
  wifiAttemptActive = false;
  wifiNextCycleMs = 0;
  startWifiAttempt();
}

void serviceWifiConnection() {
  if (WiFi.status() == WL_CONNECTED) {
    wifiAttemptActive = false;
    wifiAttemptIndex = 0;
    if (!wifiWasConnected) {
      wifiWasConnected = true;
      Serial.printf("Wi-Fi conectado: %s | IP: %s\n", WiFi.SSID().c_str(), WiFi.localIP().toString().c_str());
      syncClock();
      lastWeatherUpdate = millis() - WEATHER_INTERVAL_MS;
    }
    return;
  }
  wifiWasConnected = false;
  if (wifiAttemptActive && millis() - wifiAttemptStartedMs >= 12000) {
    WiFi.disconnect(false, false);
    wifiAttemptActive = false;
    wifiAttemptIndex++;
  }
  if (!wifiAttemptActive && (wifiNextCycleMs == 0 || (long)(millis() - wifiNextCycleMs) >= 0)) startWifiAttempt();
}

void syncClock() {
  configTzTime("BRT3", "pool.ntp.org", "time.google.com");
}

bool getCurrentLocalTime(struct tm& now) {
  struct tm systemTime;
  if (getLocalTime(&systemTime, 0)) {
    cachedClockTime = systemTime;
    cachedClockAtMs = millis();
    clockHasCachedTime = true;
    now = systemTime;
    return true;
  }
  if (!clockHasCachedTime) {
    now = {};
    return false;
  }
  unsigned long elapsedMs = millis() - cachedClockAtMs;
  unsigned long elapsedSeconds = elapsedMs / 1000;
  if (elapsedSeconds > 0) {
    time_t epoch = mktime(&cachedClockTime) + elapsedSeconds;
    localtime_r(&epoch, &cachedClockTime);
    cachedClockAtMs += elapsedSeconds * 1000;
  }
  now = cachedClockTime;
  return true;
}

void updateFirmwareUploadDate() {
  static unsigned long lastCheckMs = 0;
  if (millis() - lastCheckMs < 10000) return;
  lastCheckMs = millis();

  struct tm now;
  if (!getLocalTime(&now, 0)) return;

  settingsPreferences.begin("clockcfg", false);
  String previousBuild = settingsPreferences.getString("fwBuild", "");
  firmwareUploadDate = settingsPreferences.getString("uploadDate", "");
  firmwareUploadTime = settingsPreferences.getString("uploadTime", "");
  if (previousBuild != FIRMWARE_BUILD_ID || firmwareUploadDate.isEmpty()) {
    char dateText[11];
    strftime(dateText, sizeof(dateText), "%d/%m/%Y", &now);
    firmwareUploadDate = dateText;
    char timeText[9];
    strftime(timeText, sizeof(timeText), "%H:%M:%S", &now);
    firmwareUploadTime = timeText;
    settingsPreferences.putString("fwBuild", FIRMWARE_BUILD_ID);
    settingsPreferences.putString("uploadDate", firmwareUploadDate);
    settingsPreferences.putString("uploadTime", firmwareUploadTime);
  }
  if (firmwareUploadTime.isEmpty()) firmwareUploadTime = "--:--:--";
  settingsPreferences.end();
}

uint16_t parseAccentColor(const String& value) {
  if (value.length() != 7 || value[0] != '#') return accentColor;
  char* end = nullptr;
  unsigned long rgb = strtoul(value.c_str() + 1, &end, 16);
  if (end == value.c_str() + 1 || *end != '\0') return accentColor;
  uint8_t red = (rgb >> 16) & 0xFF;
  uint8_t green = (rgb >> 8) & 0xFF;
  uint8_t blue = rgb & 0xFF;
  return ((red & 0xF8) << 8) | ((green & 0xFC) << 3) | (blue >> 3);
}

String accentColorToString(uint16_t color) {
  char value[8];
  snprintf(value, sizeof(value), "#%02X%02X%02X",
           ((color >> 11) & 0x1F) * 255 / 31,
           ((color >> 5) & 0x3F) * 255 / 63,
           (color & 0x1F) * 255 / 31);
  return String(value);
}

uint16_t getDimAccentColor(uint16_t color) {
  uint8_t red = ((color >> 11) & 0x1F) * 0.42f;
  uint8_t green = ((color >> 5) & 0x3F) * 0.42f;
  uint8_t blue = (color & 0x1F) * 0.42f;
  return (red << 11) | (green << 5) | blue;
}

String normalizeLocationName(const String& input) {
  String output;
  for (size_t index = 0; index < input.length(); index++) {
    uint8_t character = static_cast<uint8_t>(input[index]);
    if (character == 0xC3 && index + 1 < input.length()) {
      uint8_t accent = static_cast<uint8_t>(input[++index]);
      switch (accent) {
        case 0x80: case 0x81: case 0x82: case 0x83: case 0x84: case 0x85: output += 'A'; break;
        case 0xA0: case 0xA1: case 0xA2: case 0xA3: case 0xA4: case 0xA5: output += 'a'; break;
        case 0x87: output += 'C'; break;
        case 0xA7: output += 'c'; break;
        case 0x88: case 0x89: case 0x8A: case 0x8B: output += 'E'; break;
        case 0xA8: case 0xA9: case 0xAA: case 0xAB: output += 'e'; break;
        case 0x8C: case 0x8D: case 0x8E: case 0x8F: output += 'I'; break;
        case 0xAC: case 0xAD: case 0xAE: case 0xAF: output += 'i'; break;
        case 0x91: output += 'N'; break;
        case 0xB1: output += 'n'; break;
        case 0x92: case 0x93: case 0x94: case 0x95: case 0x96: output += 'O'; break;
        case 0xB2: case 0xB3: case 0xB4: case 0xB5: case 0xB6: output += 'o'; break;
        case 0x99: case 0x9A: case 0x9B: case 0x9C: output += 'U'; break;
        case 0xB9: case 0xBA: case 0xBB: case 0xBC: output += 'u'; break;
        case 0x9D: output += 'Y'; break;
        case 0xBD: case 0xBF: output += 'y'; break;
        default: break;
      }
    } else if (character < 128) {
      output += static_cast<char>(character);
    }
  }
  output.trim();
  return output;
}

String urlEncode(const String& value) {
  const char hex[] = "0123456789ABCDEF";
  String encoded;
  for (size_t index = 0; index < value.length(); index++) {
    uint8_t character = static_cast<uint8_t>(value[index]);
    if ((character >= 'A' && character <= 'Z') ||
        (character >= 'a' && character <= 'z') ||
        (character >= '0' && character <= '9') ||
        character == '-' || character == '_' || character == '.' || character == '~') {
      encoded += static_cast<char>(character);
    } else {
      encoded += '%';
      encoded += hex[character >> 4];
      encoded += hex[character & 0x0F];
    }
  }
  return encoded;
}

String generateNtfyTopic() {
  char suffix[33];
  snprintf(suffix, sizeof(suffix), "%08lx%08lx%08lx%08lx",
           static_cast<unsigned long>(esp_random()), static_cast<unsigned long>(esp_random()),
           static_cast<unsigned long>(esp_random()), static_cast<unsigned long>(esp_random()));
  return String("relogio-") + suffix;
}

bool isValidNtfyTopic(const String& topic) {
  if (topic.length() < 8 || topic.length() > 64) return false;
  for (size_t i = 0; i < topic.length(); i++) {
    char value = topic[i];
    if (!((value >= 'a' && value <= 'z') || (value >= 'A' && value <= 'Z') ||
          (value >= '0' && value <= '9') || value == '-' || value == '_')) return false;
  }
  return true;
}

bool isValidSchedule(const String& schedule, uint8_t maximumEntries) {
  if (schedule.isEmpty()) return true;
  int start = 0;
  int previousMinute = -1;
  uint8_t count = 0;
  while (start < schedule.length()) {
    int end = schedule.indexOf(',', start);
    if (end < 0) end = schedule.length();
    String value = schedule.substring(start, end);
    if (value.length() != 5 || value[2] != ':' || !isDigit(value[0]) || !isDigit(value[1]) || !isDigit(value[3]) || !isDigit(value[4])) return false;
    int hour = value.substring(0, 2).toInt();
    int minute = value.substring(3, 5).toInt();
    int totalMinutes = hour * 60 + minute;
    if (hour > 23 || minute > 59 || totalMinutes <= previousMinute) return false;
    previousMinute = totalMinutes;
    if (++count > maximumEntries) return false;
    start = end + 1;
  }
  return count > 0;
}

bool isValidPushSchedule(const String& schedule) {
  return isValidSchedule(schedule, 4);
}

bool isValidAlarmSchedule(const String& schedule) {
  return isValidSchedule(schedule, 5);
}

bool sendNtfyMessage(const String& message, const char* title) {
  if (WiFi.status() != WL_CONNECTED || !isValidNtfyTopic(ntfyTopic)) return false;
  if (time(nullptr) < 1760000000) return false; // TLS requires the clock to be synchronized.
  WiFiClientSecure client;
  client.setCACert(NTFY_ROOT_CA);
  HTTPClient http;
  http.setTimeout(7000);
  http.setConnectTimeout(5000);
  String url = "https://ntfy.sh/";
  url += ntfyTopic;
  if (!http.begin(client, url)) return false;
  http.addHeader("Content-Type", "text/plain; charset=utf-8");
  http.addHeader("Title", title);
  http.addHeader("Priority", "default");
  http.addHeader("Tags", "calendar");
  int status = http.POST(message);
  http.end();
  return status >= 200 && status < 300;
}

void loadDeviceSettings() {
  settingsPreferences.begin("clockcfg", true);
  int storedClockFont = settingsPreferences.getInt("clockFont", 120);
  int storedDateFont = settingsPreferences.getInt("dateFont", 26);
  clockFontSize = storedClockFont <= 14 ? 120 : constrain(storedClockFont, 80, 160);
  dateFontSize = storedDateFont <= 5 ? 26 : constrain(storedDateFont, 16, 42);
  temperatureFontSize = constrain(settingsPreferences.getInt("tempFont", 20), 12, 40);
  cityFontSize = constrain(settingsPreferences.getInt("cityFont", 20), 12, 40);
  syncFontSize = constrain(settingsPreferences.getInt("syncFont", 20), 12, 40);
  networkFontSize = constrain(settingsPreferences.getInt("netFont", 16), 12, 20);
  weatherDetailFontSize = constrain(settingsPreferences.getInt("weatherFont", 16), 12, 28);
  accentMode = constrain(settingsPreferences.getInt("accentMode", 0), 0, 1);
  weatherLatitude = settingsPreferences.getFloat("latitude", weatherLatitude);
  weatherLongitude = settingsPreferences.getFloat("longitude", weatherLongitude);
  locationName = settingsPreferences.getString("city", locationName);
  accentColor = parseAccentColor(settingsPreferences.getString("accent", "#00A6C8"));
  clockColor = parseAccentColor(settingsPreferences.getString("clockColor", "#FFFFFF"));
  dateColor = parseAccentColor(settingsPreferences.getString("dateColor", "#FFFFFF"));
  temperatureColor = parseAccentColor(settingsPreferences.getString("tempColor", "#FFFFFF"));
  cityColor = parseAccentColor(settingsPreferences.getString("cityColor", "#FFFFFF"));
  syncColor = parseAccentColor(settingsPreferences.getString("syncColor", "#FFFFFF"));
  networkColor = parseAccentColor(settingsPreferences.getString("netColor", "#FFFFFF"));
  weatherColor = parseAccentColor(settingsPreferences.getString("weatherColor", "#FFFFFF"));
  infoColor = parseAccentColor(settingsPreferences.getString("infoColor", "#FFFFFF"));
  fontFamily = constrain(settingsPreferences.getInt("fontFamily", 0), 0, 1);
  fontBold = settingsPreferences.getBool("fontBold", false);
  calendarReminderEnabled = settingsPreferences.getBool("calNotify", true);
  pushNotificationsEnabled = settingsPreferences.getBool("pushEnabled", false);
  ntfyTopic = settingsPreferences.getString("ntfyTopic", "");
  lastCalendarPushMarker = settingsPreferences.getString("pushMark", "");
  pushNotificationTimes = settingsPreferences.getString("pushTimes", "08:00");
  alarmScheduleTimes = settingsPreferences.getString("alarmTimes", "");
  quickAlarmSet = settingsPreferences.getBool("quickAlarm", false);
  quickAlarmHour = constrain(settingsPreferences.getUChar("quickHour", 7), 0, 23);
  quickAlarmMinute = constrain(settingsPreferences.getUChar("quickMin", 0), 0, 59);
  quickAlarmDate = settingsPreferences.getString("quickDate", "");
  lastAlarmMarker = settingsPreferences.getString("alarmMark", "");
  for (uint8_t i = 0; i < 5; i++) {
    String key = "alarmDesc" + String(i + 1);
    alarmDescriptions[i] = settingsPreferences.getString(key.c_str(), "");
  }
  calendarMonthFontSize = constrain(settingsPreferences.getUChar("calMonthSize", 21), 14, 32);
  calendarWeekdayFontSize = constrain(settingsPreferences.getUChar("calWeekSize", 13), 10, 20);
  calendarDayFontSize = constrain(settingsPreferences.getUChar("calDaySize", 16), 12, 28);
  calendarMonthColor = parseAccentColor(settingsPreferences.getString("calMonthColor", "#FFFFFF"));
  calendarWeekdayColor = parseAccentColor(settingsPreferences.getString("calWeekColor", "#9CF3"));
  calendarDayColor = parseAccentColor(settingsPreferences.getString("calDayColor", "#FFFFFF"));
  calendarEventColor = parseAccentColor(settingsPreferences.getString("calEventColor", "#00A6C8"));
  closeIconSize = constrain(settingsPreferences.getInt("closeSize", 22), 14, 36);
  closeIconColor = parseAccentColor(settingsPreferences.getString("closeColor", "#FFFFFF"));
  alarmIconColor = parseAccentColor(settingsPreferences.getString("alarmIconColor", "#FFFFFF"));
  toolNumberColor = parseAccentColor(settingsPreferences.getString("toolNumColor", "#FFFFFF"));
  toolNumberSize = constrain(settingsPreferences.getUChar("toolNumSize", 36), 24, 48);
  toolIconSize = constrain(settingsPreferences.getUChar("toolIconSize", 14), 8, 22);
  timerSetSeconds = constrain(settingsPreferences.getUInt("timerSec", 300), 1UL, 359999UL);
  timerRemainingMs = (unsigned long)timerSetSeconds * 1000UL;
  holidayCountry = settingsPreferences.getString("holidayCountry", "BR");
  holidayRegion = settingsPreferences.getString("holidayRegion", "BR-RJ");
  holidayCity = settingsPreferences.getString("holidayCity", "Itaguai");
  locationFromPhone = settingsPreferences.getBool("locationPhone", false);
  customLocationName = settingsPreferences.getBool("customCity", false);
  settingsPreferences.end();

  if (!isValidNtfyTopic(ntfyTopic)) {
    ntfyTopic = generateNtfyTopic();
    settingsPreferences.begin("clockcfg", false);
    settingsPreferences.putString("ntfyTopic", ntfyTopic);
    settingsPreferences.end();
  }
  if (!isValidPushSchedule(pushNotificationTimes)) pushNotificationTimes = "08:00";
  if (!isValidAlarmSchedule(alarmScheduleTimes)) alarmScheduleTimes = "";

  // Migra a configuração original que vinha gravada como São Paulo.
  if (locationName.equalsIgnoreCase("SAO PAULO") &&
      fabsf(weatherLatitude + 23.5505f) < 0.02f &&
      fabsf(weatherLongitude + 46.6333f) < 0.02f) {
    weatherLatitude = DEFAULT_WEATHER_LATITUDE;
    weatherLongitude = DEFAULT_WEATHER_LONGITUDE;
    locationName = "Itaguai";
  }
  locationName = normalizeLocationName(locationName);
  if (!locationFromPhone && !customLocationName) locationName = "Regiao metropolitana";
  locationNeedsLookup = true;
  dimAccentColor = getDimAccentColor(accentColor);
}

void saveDeviceSettings() {
  settingsPreferences.begin("clockcfg", false);
  settingsPreferences.putInt("clockFont", clockFontSize);
  settingsPreferences.putInt("dateFont", dateFontSize);
  settingsPreferences.putInt("tempFont", temperatureFontSize);
  settingsPreferences.putInt("cityFont", cityFontSize);
  settingsPreferences.putInt("syncFont", syncFontSize);
  settingsPreferences.putInt("netFont", networkFontSize);
  settingsPreferences.putInt("weatherFont", weatherDetailFontSize);
  settingsPreferences.putInt("accentMode", accentMode);
  settingsPreferences.putInt("fontFamily", fontFamily);
  settingsPreferences.putBool("fontBold", fontBold);
  settingsPreferences.putBool("calNotify", calendarReminderEnabled);
  settingsPreferences.putBool("pushEnabled", pushNotificationsEnabled);
  settingsPreferences.putString("ntfyTopic", ntfyTopic);
  settingsPreferences.putString("pushMark", lastCalendarPushMarker);
  settingsPreferences.putString("pushTimes", pushNotificationTimes);
  settingsPreferences.putString("alarmTimes", alarmScheduleTimes);
  settingsPreferences.putBool("quickAlarm", quickAlarmSet);
  settingsPreferences.putUChar("quickHour", quickAlarmHour);
  settingsPreferences.putUChar("quickMin", quickAlarmMinute);
  settingsPreferences.putString("quickDate", quickAlarmDate);
  settingsPreferences.putString("alarmMark", lastAlarmMarker);
  for (uint8_t i = 0; i < 5; i++) {
    String key = "alarmDesc" + String(i + 1);
    settingsPreferences.putString(key.c_str(), alarmDescriptions[i]);
  }
  settingsPreferences.putUChar("calMonthSize", calendarMonthFontSize);
  settingsPreferences.putUChar("calWeekSize", calendarWeekdayFontSize);
  settingsPreferences.putUChar("calDaySize", calendarDayFontSize);
  settingsPreferences.putString("calMonthColor", accentColorToString(calendarMonthColor));
  settingsPreferences.putString("calWeekColor", accentColorToString(calendarWeekdayColor));
  settingsPreferences.putString("calDayColor", accentColorToString(calendarDayColor));
  settingsPreferences.putString("calEventColor", accentColorToString(calendarEventColor));
  settingsPreferences.putInt("closeSize", closeIconSize);
  settingsPreferences.putString("closeColor", accentColorToString(closeIconColor));
  settingsPreferences.putString("alarmIconColor", accentColorToString(alarmIconColor));
  settingsPreferences.putString("toolNumColor", accentColorToString(toolNumberColor));
  settingsPreferences.putUChar("toolNumSize", toolNumberSize);
  settingsPreferences.putUChar("toolIconSize", toolIconSize);
  settingsPreferences.putUInt("timerSec", timerSetSeconds);
  settingsPreferences.putString("holidayCountry", holidayCountry);
  settingsPreferences.putString("holidayRegion", holidayRegion);
  settingsPreferences.putString("holidayCity", holidayCity);
  settingsPreferences.putString("clockColor", accentColorToString(clockColor));
  settingsPreferences.putString("dateColor", accentColorToString(dateColor));
  settingsPreferences.putString("tempColor", accentColorToString(temperatureColor));
  settingsPreferences.putString("cityColor", accentColorToString(cityColor));
  settingsPreferences.putString("syncColor", accentColorToString(syncColor));
  settingsPreferences.putString("netColor", accentColorToString(networkColor));
  settingsPreferences.putString("weatherColor", accentColorToString(weatherColor));
  settingsPreferences.putString("infoColor", accentColorToString(infoColor));
  settingsPreferences.putBool("locationPhone", locationFromPhone);
  settingsPreferences.putBool("customCity", customLocationName);
  settingsPreferences.putFloat("latitude", weatherLatitude);
  settingsPreferences.putFloat("longitude", weatherLongitude);
  settingsPreferences.putString("city", locationName);
  char accent[8];
  snprintf(accent, sizeof(accent), "#%02X%02X%02X",
           ((accentColor >> 11) & 0x1F) * 255 / 31,
           ((accentColor >> 5) & 0x3F) * 255 / 63,
           (accentColor & 0x1F) * 255 / 31);
  settingsPreferences.putString("accent", accent);
  settingsPreferences.end();
}

String calendarDateString(int year, int month, int day);

void processCalendarPushNotifications() {
  if (ntfyTestRequested) {
    ntfyTestRequested = false;
    bool sent = sendNtfyMessage("Teste de notificacao do Relogio ESP32-S3.", "Teste do relogio");
    if (bleNtfyTest) bleNtfyTest->setValue(sent ? "ENVIADO" : "FALHOU - confira Wi-Fi e topico");
    Serial.println(sent ? "Notificacao de teste enviada." : "Falha ao enviar notificacao de teste.");
  }

  if (!pushNotificationsEnabled || WiFi.status() != WL_CONNECTED || pushNotificationTimes.isEmpty()) return;
  struct tm now;
  if (!getCurrentLocalTime(now)) return;
  String today = calendarDateString(now.tm_year + 1900, now.tm_mon + 1, now.tm_mday);
  if (countEventsOnDate(today) == 0 && countHolidaysOnDate(today) == 0) return;
  if (lastCalendarPushAttemptMs != 0 && millis() - lastCalendarPushAttemptMs < calendarPushRetryDelayMs) return;

  int currentMinute = now.tm_hour * 60 + now.tm_min;
  int start = 0;
  String dueTime;
  String dueMarker;
  while (start < pushNotificationTimes.length()) {
    int end = pushNotificationTimes.indexOf(',', start);
    if (end < 0) end = pushNotificationTimes.length();
    String scheduled = pushNotificationTimes.substring(start, end);
    int scheduledMinute = scheduled.substring(0, 2).toInt() * 60 + scheduled.substring(3, 5).toInt();
    String marker = today + "|" + scheduled;
    if (currentMinute >= scheduledMinute && marker != lastCalendarPushMarker) {
      dueTime = scheduled;
      dueMarker = marker;
      break;
    }
    start = end + 1;
  }
  if (dueTime.isEmpty()) return;

  lastCalendarPushAttemptMs = millis();
  String message = "Hoje: ";
  bool first = true;
  for (uint8_t i = 0; i < publicHolidayCount; i++) {
    if (publicHolidays[i].date != today) continue;
    if (!first) message += "; ";
    message += "FERIADO: ";
    message += publicHolidays[i].name;
    first = false;
  }
  for (uint8_t i = 0; i < calendarEventCount; i++) {
    if (calendarEvents[i].date != today) continue;
    if (!first) message += "; ";
    message += calendarEvents[i].title;
    first = false;
  }
  message += " (aviso das ";
  message += dueTime;
  message += ")";
  bool sent = sendNtfyMessage(message, "Agenda de hoje");
  if (sent) {
    lastCalendarPushMarker = dueMarker;
    calendarPushRetryDelayMs = 15000UL;
    saveDeviceSettings();
    Serial.println("Notificacao dos eventos de hoje enviada.");
  } else {
    calendarPushRetryDelayMs = 300000UL;
    Serial.println("Falha no push do calendario; nova tentativa em cinco minutos.");
  }
}

void processConfiguredAlarm() {
  if (alarmActive) return;
  struct tm now;
  if (!getCurrentLocalTime(now)) return;
  String today = calendarDateString(now.tm_year + 1900, now.tm_mon + 1, now.tm_mday);
  int currentMinute = now.tm_hour * 60 + now.tm_min;
  if (quickAlarmSet && today == quickAlarmDate && currentMinute >= quickAlarmHour * 60 + quickAlarmMinute) {
    quickAlarmSet = false;
    quickAlarmDate = "";
    activeAlarmDescription = "DESPERTAR";
    alarmActive = true;
    alarmInvertPhase = false;
    lastAlarmBlinkMs = millis();
    saveDeviceSettings();
    drawPage();
    return;
  }
  if (alarmScheduleTimes.isEmpty()) return;
  int start = 0;
  uint8_t alarmIndex = 0;
  int latestDueIndex = -1;
  String latestDueTime;
  while (start < alarmScheduleTimes.length()) {
    int end = alarmScheduleTimes.indexOf(',', start);
    if (end < 0) end = alarmScheduleTimes.length();
    String scheduled = alarmScheduleTimes.substring(start, end);
    int scheduledMinute = scheduled.substring(0, 2).toInt() * 60 + scheduled.substring(3, 5).toInt();
    if (currentMinute >= scheduledMinute) {
      latestDueTime = scheduled;
      latestDueIndex = alarmIndex;
    }
    start = end + 1;
    alarmIndex++;
  }
  if (latestDueTime.isEmpty()) return;
  String marker = today + "|" + latestDueTime;
  if (marker == lastAlarmMarker) return;
  lastAlarmMarker = marker;
  activeAlarmDescription = latestDueIndex >= 0 && latestDueIndex < 5 ? alarmDescriptions[latestDueIndex] : "";
  if (activeAlarmDescription.isEmpty()) activeAlarmDescription = "Alarme";
  alarmActive = true;
  alarmInvertPhase = false;
  lastAlarmBlinkMs = millis();
  saveDeviceSettings();
  drawPage();
  Serial.printf("Alarme visual iniciado para %s. Toque na tela para dispensar.\n", latestDueTime.c_str());
}

bool removeConfiguredAlarm(uint8_t removeIndex) {
  String retainedTimes[5];
  String retainedDescriptions[5];
  uint8_t count = 0;
  uint8_t currentIndex = 0;
  String removedTime;
  int start = 0;
  while (start < alarmScheduleTimes.length() && currentIndex < 5) {
    int end = alarmScheduleTimes.indexOf(',', start);
    if (end < 0) end = alarmScheduleTimes.length();
    String scheduled = alarmScheduleTimes.substring(start, end);
    if (currentIndex == removeIndex) removedTime = scheduled;
    else {
      retainedTimes[count] = scheduled;
      retainedDescriptions[count] = alarmDescriptions[currentIndex];
      count++;
    }
    currentIndex++;
    start = end + 1;
  }
  if (removedTime.isEmpty()) return false;

  alarmScheduleTimes = "";
  for (uint8_t i = 0; i < count; i++) {
    if (i) alarmScheduleTimes += ",";
    alarmScheduleTimes += retainedTimes[i];
    alarmDescriptions[i] = retainedDescriptions[i];
  }
  for (uint8_t i = count; i < 5; i++) alarmDescriptions[i] = "";
  if (lastAlarmMarker.endsWith(String("|") + removedTime)) lastAlarmMarker = "";
  if (bleAlarmSchedule) bleAlarmSchedule->setValue(alarmScheduleTimes);
  for (uint8_t i = 0; i < 5; i++) if (bleAlarmLabels[i]) bleAlarmLabels[i]->setValue(alarmDescriptions[i]);
  saveDeviceSettings();
  Serial.printf("Alarme %s removido diretamente no relogio.\n", removedTime.c_str());
  return true;
}

bool resolveLocationForWeather() {
  if (WiFi.status() != WL_CONNECTED) return false;
  if (customLocationName) {
    locationNeedsLookup = false;
    saveDeviceSettings();
    if (bleCity) bleCity->setValue(locationName);
    return true;
  }
  if (!locationFromPhone) {
    locationName = "Regiao metropolitana";
    locationNeedsLookup = false;
    saveDeviceSettings();
    if (bleCity) bleCity->setValue(locationName);
    return true;
  }

  WiFiClientSecure client;
  client.setInsecure();
  HTTPClient http;
  String url = "https://api.bigdatacloud.net/data/reverse-geocode-client?latitude=";
  url += String(weatherLatitude, 5);
  url += "&longitude=";
  url += String(weatherLongitude, 5);
  url += "&localityLanguage=pt";
  http.setTimeout(2000);
  http.setConnectTimeout(2000);
  if (!http.begin(client, url)) return false;

  bool resolved = false;
  if (http.GET() == HTTP_CODE_OK) {
    DynamicJsonDocument document(2048);
    DeserializationError error = deserializeJson(document, http.getString());
    if (!error) {
      String resolvedName = document["city"] | "";
      if (resolvedName.isEmpty()) resolvedName = document["locality"] | "";
      if (resolvedName.isEmpty()) resolvedName = document["principalSubdivision"] | "";
      if (!resolvedName.isEmpty()) {
        locationName = normalizeLocationName(resolvedName);
        locationNeedsLookup = false;
        saveDeviceSettings();
        if (bleCity) bleCity->setValue(locationName);
        resolved = true;
      }
    }
  }
  http.end();
  return resolved;
}

void startBLEConfiguration() {
  bleSettingsQueue = xQueueCreate(80, sizeof(BLESettingMessage));
  BLEDevice::init(BLE_DEVICE_NAME);
  BLEDevice::setMTU(185);

  BLEServer* server = BLEDevice::createServer();
  server->setCallbacks(new ClockBLEServerCallbacks());
  BLEService* service = server->createService(BLEUUID(String(BLE_SERVICE_UUID)), 128);
  static SettingsCharacteristicCallbacks callbacks;

  bleClockFont = service->createCharacteristic(BLEUUID(String(BLE_CLOCK_FONT_UUID)), BLECharacteristic::PROPERTY_READ | BLECharacteristic::PROPERTY_WRITE);
  bleDateFont = service->createCharacteristic(BLEUUID(String(BLE_DATE_FONT_UUID)), BLECharacteristic::PROPERTY_READ | BLECharacteristic::PROPERTY_WRITE);
  bleAccent = service->createCharacteristic(BLEUUID(String(BLE_ACCENT_UUID)), BLECharacteristic::PROPERTY_READ | BLECharacteristic::PROPERTY_WRITE);
  bleCity = service->createCharacteristic(BLEUUID(String(BLE_CITY_UUID)), BLECharacteristic::PROPERTY_READ | BLECharacteristic::PROPERTY_WRITE);
  bleLatitude = service->createCharacteristic(BLEUUID(String(BLE_LATITUDE_UUID)), BLECharacteristic::PROPERTY_READ | BLECharacteristic::PROPERTY_WRITE);
  bleLongitude = service->createCharacteristic(BLEUUID(String(BLE_LONGITUDE_UUID)), BLECharacteristic::PROPERTY_READ | BLECharacteristic::PROPERTY_WRITE);
  bleTemperatureFont = service->createCharacteristic(BLEUUID(String(BLE_TEMPERATURE_FONT_UUID)), BLECharacteristic::PROPERTY_READ | BLECharacteristic::PROPERTY_WRITE);
  bleCityFont = service->createCharacteristic(BLEUUID(String(BLE_CITY_FONT_UUID)), BLECharacteristic::PROPERTY_READ | BLECharacteristic::PROPERTY_WRITE);
  bleSyncFont = service->createCharacteristic(BLEUUID(String(BLE_SYNC_FONT_UUID)), BLECharacteristic::PROPERTY_READ | BLECharacteristic::PROPERTY_WRITE);
  bleNetworkFont = service->createCharacteristic(BLEUUID(String(BLE_NETWORK_FONT_UUID)), BLECharacteristic::PROPERTY_READ | BLECharacteristic::PROPERTY_WRITE);
  bleWeatherDetailFont = service->createCharacteristic(BLEUUID(String(BLE_WEATHER_DETAIL_FONT_UUID)), BLECharacteristic::PROPERTY_READ | BLECharacteristic::PROPERTY_WRITE);
  bleAccentMode = service->createCharacteristic(BLEUUID(String(BLE_ACCENT_MODE_UUID)), BLECharacteristic::PROPERTY_READ | BLECharacteristic::PROPERTY_WRITE);
  bleDateColor = service->createCharacteristic(BLEUUID(String(BLE_DATE_COLOR_UUID)), BLECharacteristic::PROPERTY_READ | BLECharacteristic::PROPERTY_WRITE);
  bleTemperatureColor = service->createCharacteristic(BLEUUID(String(BLE_TEMPERATURE_COLOR_UUID)), BLECharacteristic::PROPERTY_READ | BLECharacteristic::PROPERTY_WRITE);
  bleCityColor = service->createCharacteristic(BLEUUID(String(BLE_CITY_COLOR_UUID)), BLECharacteristic::PROPERTY_READ | BLECharacteristic::PROPERTY_WRITE);
  bleSyncColor = service->createCharacteristic(BLEUUID(String(BLE_SYNC_COLOR_UUID)), BLECharacteristic::PROPERTY_READ | BLECharacteristic::PROPERTY_WRITE);
  bleNetworkColor = service->createCharacteristic(BLEUUID(String(BLE_NETWORK_COLOR_UUID)), BLECharacteristic::PROPERTY_READ | BLECharacteristic::PROPERTY_WRITE);
  bleWeatherColor = service->createCharacteristic(BLEUUID(String(BLE_WEATHER_COLOR_UUID)), BLECharacteristic::PROPERTY_READ | BLECharacteristic::PROPERTY_WRITE);
  bleInfoColor = service->createCharacteristic(BLEUUID(String(BLE_INFO_COLOR_UUID)), BLECharacteristic::PROPERTY_READ | BLECharacteristic::PROPERTY_WRITE);
  bleLocationMode = service->createCharacteristic(BLEUUID(String(BLE_LOCATION_MODE_UUID)), BLECharacteristic::PROPERTY_READ | BLECharacteristic::PROPERTY_WRITE);
  bleFontFamily = service->createCharacteristic(BLEUUID(String(BLE_FONT_FAMILY_UUID)), BLECharacteristic::PROPERTY_READ | BLECharacteristic::PROPERTY_WRITE);
  bleFontBold = service->createCharacteristic(BLEUUID(String(BLE_FONT_BOLD_UUID)), BLECharacteristic::PROPERTY_READ | BLECharacteristic::PROPERTY_WRITE);
  bleClockColor = service->createCharacteristic(BLEUUID(String(BLE_CLOCK_COLOR_UUID)), BLECharacteristic::PROPERTY_READ | BLECharacteristic::PROPERTY_WRITE);
  BLECharacteristic* bleWifiNetwork = service->createCharacteristic(BLEUUID(String(BLE_WIFI_NETWORK_UUID)), BLECharacteristic::PROPERTY_WRITE);
  bleWifiList = service->createCharacteristic(BLEUUID(String(BLE_WIFI_LIST_UUID)), BLECharacteristic::PROPERTY_READ);
  bleWifiList->setValue(getSavedWifiNames());
  BLECharacteristic* bleCalendarEvent = service->createCharacteristic(BLEUUID(String(BLE_CALENDAR_EVENT_UUID)), BLECharacteristic::PROPERTY_WRITE);
  bleCalendarList = service->createCharacteristic(BLEUUID(String(BLE_CALENDAR_LIST_UUID)), BLECharacteristic::PROPERTY_READ);
  bleCalendarNotify = service->createCharacteristic(BLEUUID(String(BLE_CALENDAR_NOTIFY_UUID)), BLECharacteristic::PROPERTY_READ | BLECharacteristic::PROPERTY_WRITE);
  bleNtfyTopic = service->createCharacteristic(BLEUUID(String(BLE_NTFY_TOPIC_UUID)), BLECharacteristic::PROPERTY_READ | BLECharacteristic::PROPERTY_WRITE);
  bleNtfyEnabled = service->createCharacteristic(BLEUUID(String(BLE_NTFY_ENABLED_UUID)), BLECharacteristic::PROPERTY_READ | BLECharacteristic::PROPERTY_WRITE);
  bleNtfyTest = service->createCharacteristic(BLEUUID(String(BLE_NTFY_TEST_UUID)), BLECharacteristic::PROPERTY_READ | BLECharacteristic::PROPERTY_WRITE);
  blePushSchedule = service->createCharacteristic(BLEUUID(String(BLE_PUSH_SCHEDULE_UUID)), BLECharacteristic::PROPERTY_READ | BLECharacteristic::PROPERTY_WRITE);
  bleAlarmSchedule = service->createCharacteristic(BLEUUID(String(BLE_ALARM_SCHEDULE_UUID)), BLECharacteristic::PROPERTY_READ | BLECharacteristic::PROPERTY_WRITE);
  for (uint8_t i = 0; i < 5; i++) {
    bleAlarmLabels[i] = service->createCharacteristic(BLEUUID(String(BLE_ALARM_LABEL_UUIDS[i])), BLECharacteristic::PROPERTY_READ | BLECharacteristic::PROPERTY_WRITE);
    bleAlarmLabels[i]->setValue(alarmDescriptions[i]);
    bleAlarmLabels[i]->setCallbacks(&callbacks);
  }
  bleCalendarMonthFont = service->createCharacteristic(BLEUUID(String(BLE_CAL_MONTH_FONT_UUID)), BLECharacteristic::PROPERTY_READ | BLECharacteristic::PROPERTY_WRITE);
  bleCalendarWeekFont = service->createCharacteristic(BLEUUID(String(BLE_CAL_WEEK_FONT_UUID)), BLECharacteristic::PROPERTY_READ | BLECharacteristic::PROPERTY_WRITE);
  bleCalendarDayFont = service->createCharacteristic(BLEUUID(String(BLE_CAL_DAY_FONT_UUID)), BLECharacteristic::PROPERTY_READ | BLECharacteristic::PROPERTY_WRITE);
  bleCalendarMonthColor = service->createCharacteristic(BLEUUID(String(BLE_CAL_MONTH_COLOR_UUID)), BLECharacteristic::PROPERTY_READ | BLECharacteristic::PROPERTY_WRITE);
  bleCalendarWeekColor = service->createCharacteristic(BLEUUID(String(BLE_CAL_WEEK_COLOR_UUID)), BLECharacteristic::PROPERTY_READ | BLECharacteristic::PROPERTY_WRITE);
  bleCalendarDayColor = service->createCharacteristic(BLEUUID(String(BLE_CAL_DAY_COLOR_UUID)), BLECharacteristic::PROPERTY_READ | BLECharacteristic::PROPERTY_WRITE);
  bleCalendarEventColor = service->createCharacteristic(BLEUUID(String(BLE_CAL_EVENT_COLOR_UUID)), BLECharacteristic::PROPERTY_READ | BLECharacteristic::PROPERTY_WRITE);
  bleCloseSize = service->createCharacteristic(BLEUUID(String(BLE_CLOSE_SIZE_UUID)), BLECharacteristic::PROPERTY_READ | BLECharacteristic::PROPERTY_WRITE);
  bleCloseColor = service->createCharacteristic(BLEUUID(String(BLE_CLOSE_COLOR_UUID)), BLECharacteristic::PROPERTY_READ | BLECharacteristic::PROPERTY_WRITE);
  bleQuickAlarm = service->createCharacteristic(BLEUUID(String(BLE_QUICK_ALARM_UUID)), BLECharacteristic::PROPERTY_READ | BLECharacteristic::PROPERTY_WRITE);
  bleTimerPreset = service->createCharacteristic(BLEUUID(String(BLE_TIMER_PRESET_UUID)), BLECharacteristic::PROPERTY_READ | BLECharacteristic::PROPERTY_WRITE);
  bleTimerAction = service->createCharacteristic(BLEUUID(String(BLE_TIMER_ACTION_UUID)), BLECharacteristic::PROPERTY_READ | BLECharacteristic::PROPERTY_WRITE);
  bleStopwatchAction = service->createCharacteristic(BLEUUID(String(BLE_STOPWATCH_ACTION_UUID)), BLECharacteristic::PROPERTY_READ | BLECharacteristic::PROPERTY_WRITE);
  bleHolidayCountry = service->createCharacteristic(BLEUUID(String(BLE_HOLIDAY_COUNTRY_UUID)), BLECharacteristic::PROPERTY_READ | BLECharacteristic::PROPERTY_WRITE);
  bleHolidayRegion = service->createCharacteristic(BLEUUID(String(BLE_HOLIDAY_REGION_UUID)), BLECharacteristic::PROPERTY_READ | BLECharacteristic::PROPERTY_WRITE);
  bleHolidayCity = service->createCharacteristic(BLEUUID(String(BLE_HOLIDAY_CITY_UUID)), BLECharacteristic::PROPERTY_READ | BLECharacteristic::PROPERTY_WRITE);
  bleAlarmIconColor = service->createCharacteristic(BLEUUID(String(BLE_ALARM_ICON_COLOR_UUID)), BLECharacteristic::PROPERTY_READ | BLECharacteristic::PROPERTY_WRITE);
  bleToolNumberColor = service->createCharacteristic(BLEUUID(String(BLE_TOOL_NUMBER_COLOR_UUID)), BLECharacteristic::PROPERTY_READ | BLECharacteristic::PROPERTY_WRITE);
  bleToolNumberSize = service->createCharacteristic(BLEUUID(String(BLE_TOOL_NUMBER_SIZE_UUID)), BLECharacteristic::PROPERTY_READ | BLECharacteristic::PROPERTY_WRITE);
  bleToolIconSize = service->createCharacteristic(BLEUUID(String(BLE_TOOL_ICON_SIZE_UUID)), BLECharacteristic::PROPERTY_READ | BLECharacteristic::PROPERTY_WRITE);
  bleWeatherRefresh = service->createCharacteristic(BLEUUID(String(BLE_WEATHER_REFRESH_UUID)), BLECharacteristic::PROPERTY_READ | BLECharacteristic::PROPERTY_WRITE);
  bleCalendarList->setValue(getCalendarEventList());
  bleCalendarNotify->setValue(calendarReminderEnabled ? "1" : "0");
  bleNtfyTopic->setValue(ntfyTopic);
  bleNtfyEnabled->setValue(pushNotificationsEnabled ? "1" : "0");
  bleNtfyTest->setValue("PRONTO");
  blePushSchedule->setValue(pushNotificationTimes);
  bleAlarmSchedule->setValue(alarmScheduleTimes);
  bleCalendarMonthFont->setValue(String(calendarMonthFontSize));
  bleCalendarWeekFont->setValue(String(calendarWeekdayFontSize));
  bleCalendarDayFont->setValue(String(calendarDayFontSize));
  bleCalendarMonthColor->setValue(accentColorToString(calendarMonthColor));
  bleCalendarWeekColor->setValue(accentColorToString(calendarWeekdayColor));
  bleCalendarDayColor->setValue(accentColorToString(calendarDayColor));
  bleCalendarEventColor->setValue(accentColorToString(calendarEventColor));
  bleClockFont->setCallbacks(&callbacks);
  bleDateFont->setCallbacks(&callbacks);
  bleAccent->setCallbacks(&callbacks);
  bleCity->setCallbacks(&callbacks);
  bleLatitude->setCallbacks(&callbacks);
  bleLongitude->setCallbacks(&callbacks);
  bleTemperatureFont->setCallbacks(&callbacks);
  bleCityFont->setCallbacks(&callbacks);
  bleSyncFont->setCallbacks(&callbacks);
  bleNetworkFont->setCallbacks(&callbacks);
  bleWeatherDetailFont->setCallbacks(&callbacks);
  bleAccentMode->setCallbacks(&callbacks);
  bleDateColor->setCallbacks(&callbacks);
  bleTemperatureColor->setCallbacks(&callbacks);
  bleCityColor->setCallbacks(&callbacks);
  bleSyncColor->setCallbacks(&callbacks);
  bleNetworkColor->setCallbacks(&callbacks);
  bleWeatherColor->setCallbacks(&callbacks);
  bleInfoColor->setCallbacks(&callbacks);
  bleLocationMode->setCallbacks(&callbacks);
  bleFontFamily->setCallbacks(&callbacks);
  bleFontBold->setCallbacks(&callbacks);
  bleClockColor->setCallbacks(&callbacks);
  bleWifiNetwork->setCallbacks(&callbacks);
  bleCalendarEvent->setCallbacks(&callbacks);
  bleCalendarNotify->setCallbacks(&callbacks);
  bleNtfyTopic->setCallbacks(&callbacks);
  bleNtfyEnabled->setCallbacks(&callbacks);
  bleNtfyTest->setCallbacks(&callbacks);
  blePushSchedule->setCallbacks(&callbacks);
  bleAlarmSchedule->setCallbacks(&callbacks);
  bleCalendarMonthFont->setCallbacks(&callbacks);
  bleCalendarWeekFont->setCallbacks(&callbacks);
  bleCalendarDayFont->setCallbacks(&callbacks);
  bleCalendarMonthColor->setCallbacks(&callbacks);
  bleCalendarWeekColor->setCallbacks(&callbacks);
  bleCalendarDayColor->setCallbacks(&callbacks);
  bleCalendarEventColor->setCallbacks(&callbacks);
  bleCloseSize->setCallbacks(&callbacks);
  bleCloseColor->setCallbacks(&callbacks);
  bleQuickAlarm->setCallbacks(&callbacks);
  bleTimerPreset->setCallbacks(&callbacks);
  bleTimerAction->setCallbacks(&callbacks);
  bleStopwatchAction->setCallbacks(&callbacks);
  bleHolidayCountry->setCallbacks(&callbacks);
  bleHolidayRegion->setCallbacks(&callbacks);
  bleHolidayCity->setCallbacks(&callbacks);
  bleAlarmIconColor->setCallbacks(&callbacks);
  bleToolNumberColor->setCallbacks(&callbacks);
  bleToolNumberSize->setCallbacks(&callbacks);
  bleToolIconSize->setCallbacks(&callbacks);
  bleWeatherRefresh->setCallbacks(&callbacks);
  bleClockFont->setValue(String(clockFontSize));
  bleDateFont->setValue(String(dateFontSize));
  char accentValue[8];
  snprintf(accentValue, sizeof(accentValue), "#%02X%02X%02X",
           ((accentColor >> 11) & 0x1F) * 255 / 31,
           ((accentColor >> 5) & 0x3F) * 255 / 63,
           (accentColor & 0x1F) * 255 / 31);
  bleAccent->setValue(accentValue);
  bleCity->setValue(locationName);
  bleLatitude->setValue(String(weatherLatitude, 4));
  bleLongitude->setValue(String(weatherLongitude, 4));
  bleTemperatureFont->setValue(String(temperatureFontSize));
  bleCityFont->setValue(String(cityFontSize));
  bleSyncFont->setValue(String(syncFontSize));
  bleNetworkFont->setValue(String(networkFontSize));
  bleWeatherDetailFont->setValue(String(weatherDetailFontSize));
  bleAccentMode->setValue(String(accentMode));
  bleDateColor->setValue(accentColorToString(dateColor));
  bleTemperatureColor->setValue(accentColorToString(temperatureColor));
  bleCityColor->setValue(accentColorToString(cityColor));
  bleSyncColor->setValue(accentColorToString(syncColor));
  bleNetworkColor->setValue(accentColorToString(networkColor));
  bleWeatherColor->setValue(accentColorToString(weatherColor));
  bleInfoColor->setValue(accentColorToString(infoColor));
  bleLocationMode->setValue(locationFromPhone ? "1" : customLocationName ? "2" : "0");
  bleFontFamily->setValue(String(fontFamily));
  bleFontBold->setValue(fontBold ? "1" : "0");
  bleClockColor->setValue(accentColorToString(clockColor));
  bleCloseSize->setValue(String(closeIconSize));
  bleCloseColor->setValue(accentColorToString(closeIconColor));
  bleQuickAlarm->setValue(quickAlarmSet ? quickAlarmDate + " " + (quickAlarmHour < 10 ? "0" : "") + String(quickAlarmHour) + ":" + (quickAlarmMinute < 10 ? "0" : "") + String(quickAlarmMinute) : "-");
  bleTimerPreset->setValue(String(timerSetSeconds));
  bleTimerAction->setValue("PRONTO");
  bleStopwatchAction->setValue("PRONTO");
  bleHolidayCountry->setValue(holidayCountry);
  bleHolidayRegion->setValue(holidayRegion);
  bleHolidayCity->setValue(holidayCity);
  bleAlarmIconColor->setValue(accentColorToString(alarmIconColor));
  bleToolNumberColor->setValue(accentColorToString(toolNumberColor));
  bleToolNumberSize->setValue(String(toolNumberSize));
  bleToolIconSize->setValue(String(toolIconSize));
  bleWeatherRefresh->setValue("PRONTO");
  service->start();

  BLEAdvertising* advertising = BLEDevice::getAdvertising();
  advertising->addServiceUUID(BLE_SERVICE_UUID);
  advertising->setScanResponse(true);
  advertising->setMinPreferred(0x06);
  advertising->setMaxPreferred(0x12);
  BLEDevice::startAdvertising();
}

void applyBLESettings() {
  if (!bleSettingsQueue) return;
  BLESettingMessage message;
  bool changed = false;
  bool locationChanged = false;
  bool fontChanged = false;
  while (xQueueReceive(bleSettingsQueue, &message, 0) == pdTRUE) {
    String value = message.value;
    switch (message.setting) {
      case BLE_SETTING_CLOCK_FONT:
        clockFontSize = constrain(value.toInt(), 80, 160);
        changed = true;
        break;
      case BLE_SETTING_DATE_FONT:
        dateFontSize = constrain(value.toInt(), 16, 42);
        changed = true;
        break;
      case BLE_SETTING_TEMPERATURE_FONT:
        temperatureFontSize = constrain(value.toInt(), 12, 40);
        changed = true;
        break;
      case BLE_SETTING_CITY_FONT:
        cityFontSize = constrain(value.toInt(), 12, 40);
        changed = true;
        break;
      case BLE_SETTING_SYNC_FONT:
        syncFontSize = constrain(value.toInt(), 12, 40);
        changed = true;
        break;
      case BLE_SETTING_NETWORK_FONT:
        networkFontSize = constrain(value.toInt(), 12, 20);
        changed = true;
        break;
      case BLE_SETTING_WEATHER_DETAIL_FONT:
        weatherDetailFontSize = constrain(value.toInt(), 12, 28);
        changed = true;
        break;
      case BLE_SETTING_ACCENT_MODE:
        accentMode = constrain(value.toInt(), 0, 1);
        changed = true;
        break;
      case BLE_SETTING_DATE_COLOR:
        dateColor = parseAccentColor(value);
        changed = true;
        break;
      case BLE_SETTING_TEMPERATURE_COLOR:
        temperatureColor = parseAccentColor(value);
        changed = true;
        break;
      case BLE_SETTING_CITY_COLOR:
        cityColor = parseAccentColor(value);
        changed = true;
        break;
      case BLE_SETTING_SYNC_COLOR:
        syncColor = parseAccentColor(value);
        changed = true;
        break;
      case BLE_SETTING_NETWORK_COLOR:
        networkColor = parseAccentColor(value);
        changed = true;
        break;
      case BLE_SETTING_WEATHER_COLOR:
        weatherColor = parseAccentColor(value);
        changed = true;
        break;
      case BLE_SETTING_INFO_COLOR:
        infoColor = parseAccentColor(value);
        changed = true;
        break;
      case BLE_SETTING_LOCATION_MODE:
        locationFromPhone = value.toInt() == 1;
        customLocationName = value.toInt() == 2;
        if (!locationFromPhone && !customLocationName) locationName = "Regiao metropolitana";
        locationNeedsLookup = locationFromPhone;
        changed = true;
        break;
      case BLE_SETTING_FONT_FAMILY:
        fontFamily = constrain(value.toInt(), 0, 1);
        fontChanged = true;
        changed = true;
        break;
      case BLE_SETTING_FONT_BOLD:
        fontBold = value.toInt() != 0;
        changed = true;
        break;
      case BLE_SETTING_CLOCK_COLOR:
        clockColor = parseAccentColor(value);
        changed = true;
        break;
      case BLE_SETTING_WIFI_NETWORK: {
        int separator = value.indexOf('\n');
        if (separator > 0) {
          String ssid = value.substring(0, separator);
          String password = value.substring(separator + 1);
          if (storeWifiNetwork(ssid, password)) {
            wifiAttemptIndex = 0;
            wifiAttemptActive = false;
            wifiNextCycleMs = 0;
            Serial.println("Rede Wi-Fi salva nas configuracoes.");
          } else {
            Serial.println("Rede Wi-Fi invalida ou limite de redes atingido.");
          }
        }
        break;
      }
      case BLE_SETTING_CALENDAR_EVENT:
        if (!storeCalendarEvent(value)) Serial.println("Falha ao salvar evento de calendario.");
        else changed = true;
        break;
      case BLE_SETTING_CALENDAR_NOTIFY:
        calendarReminderEnabled = value.toInt() != 0;
        changed = true;
        break;
      case BLE_SETTING_NTFY_TOPIC:
        if (isValidNtfyTopic(value)) {
          ntfyTopic = value;
          if (bleNtfyTopic) bleNtfyTopic->setValue(ntfyTopic);
          changed = true;
        }
        break;
      case BLE_SETTING_NTFY_ENABLED:
        pushNotificationsEnabled = value.toInt() != 0;
        changed = true;
        break;
      case BLE_SETTING_NTFY_TEST:
        ntfyTestRequested = true;
        if (bleNtfyTest) bleNtfyTest->setValue("ENVIANDO");
        break;
      case BLE_SETTING_PUSH_SCHEDULE:
        if (isValidPushSchedule(value)) {
          pushNotificationTimes = value;
          if (blePushSchedule) blePushSchedule->setValue(pushNotificationTimes);
          changed = true;
        }
        break;
      case BLE_SETTING_ALARM_SCHEDULE:
        if (value.isEmpty() || isValidAlarmSchedule(value)) {
          alarmScheduleTimes = value;
          if (bleAlarmSchedule) bleAlarmSchedule->setValue(alarmScheduleTimes);
          if (alarmScheduleTimes.isEmpty()) lastAlarmMarker = "";
          changed = true;
        }
        break;
      case BLE_SETTING_ALARM_LABEL_1:
      case BLE_SETTING_ALARM_LABEL_2:
      case BLE_SETTING_ALARM_LABEL_3:
      case BLE_SETTING_ALARM_LABEL_4:
      case BLE_SETTING_ALARM_LABEL_5: {
        uint8_t index = message.setting - BLE_SETTING_ALARM_LABEL_1;
        if (index < 5 && value.length() <= 64) {
          alarmDescriptions[index] = value == "-" ? "" : value;
          if (bleAlarmLabels[index]) bleAlarmLabels[index]->setValue(alarmDescriptions[index]);
          changed = true;
        }
        break;
      }
      case BLE_SETTING_CAL_MONTH_FONT:
        calendarMonthFontSize = constrain(value.toInt(), 14, 32);
        changed = true;
        break;
      case BLE_SETTING_CAL_WEEK_FONT:
        calendarWeekdayFontSize = constrain(value.toInt(), 10, 20);
        changed = true;
        break;
      case BLE_SETTING_CAL_DAY_FONT:
        calendarDayFontSize = constrain(value.toInt(), 12, 28);
        changed = true;
        break;
      case BLE_SETTING_CAL_MONTH_COLOR:
        calendarMonthColor = parseAccentColor(value);
        changed = true;
        break;
      case BLE_SETTING_CAL_WEEK_COLOR:
        calendarWeekdayColor = parseAccentColor(value);
        changed = true;
        break;
      case BLE_SETTING_CAL_DAY_COLOR:
        calendarDayColor = parseAccentColor(value);
        changed = true;
        break;
      case BLE_SETTING_CAL_EVENT_COLOR:
        calendarEventColor = parseAccentColor(value);
        changed = true;
        break;
      case BLE_SETTING_CLOSE_SIZE:
        closeIconSize = constrain(value.toInt(), 14, 36);
        changed = true;
        break;
      case BLE_SETTING_CLOSE_COLOR:
        closeIconColor = parseAccentColor(value);
        changed = true;
        break;
      case BLE_SETTING_QUICK_ALARM:
        if (value == "-") {
          quickAlarmSet = false;
          quickAlarmDate = "";
          changed = true;
        } else if (value.length() >= 16 && value.charAt(10) == 'T') {
          quickAlarmDate = value.substring(0, 10);
          quickAlarmHour = constrain(value.substring(11, 13).toInt(), 0, 23);
          quickAlarmMinute = constrain(value.substring(14, 16).toInt(), 0, 59);
          quickAlarmSet = true;
          changed = true;
        }
        if (bleQuickAlarm) bleQuickAlarm->setValue(quickAlarmSet ? quickAlarmDate + " " + value.substring(11, 16) : "-");
        break;
      case BLE_SETTING_TIMER_PRESET:
        timerSetSeconds = constrain(value.toInt(), 1, 359999);
        timerRemainingMs = (unsigned long)timerSetSeconds * 1000UL;
        changed = true;
        break;
      case BLE_SETTING_TIMER_ACTION:
        if (value == "START") { timerRunning = true; timerStartedMs = millis(); }
        else if (value == "PAUSE" && timerRunning) {
          timerRemainingMs = timerRemainingMs > millis() - timerStartedMs ? timerRemainingMs - (millis() - timerStartedMs) : 0;
          timerRunning = false;
        } else if (value == "RESET") { timerRunning = false; timerRemainingMs = (unsigned long)timerSetSeconds * 1000UL; }
        if (bleTimerAction) bleTimerAction->setValue("PRONTO");
        drawPage();
        break;
      case BLE_SETTING_STOPWATCH_ACTION:
        if (value == "START") { stopwatchRunning = true; stopwatchStartedMs = millis(); }
        else if (value == "PAUSE" && stopwatchRunning) { stopwatchElapsedMs += millis() - stopwatchStartedMs; stopwatchRunning = false; }
        else if (value == "RESET") { stopwatchRunning = false; stopwatchElapsedMs = 0; }
        if (bleStopwatchAction) bleStopwatchAction->setValue("PRONTO");
        drawPage();
        break;
      case BLE_SETTING_HOLIDAY_COUNTRY:
        if (value.length() == 2) { holidayCountry = value; holidayCountry.toUpperCase(); lastHolidayFetchMs = 0; lastHolidayAttemptMs = 0; changed = true; }
        break;
      case BLE_SETTING_HOLIDAY_REGION:
        if (value == "-") value = "";
        if (value.isEmpty() || value.length() <= 8) { holidayRegion = value; holidayRegion.toUpperCase(); lastHolidayFetchMs = 0; lastHolidayAttemptMs = 0; changed = true; }
        break;
      case BLE_SETTING_HOLIDAY_CITY:
        if (value.length() <= 40) { holidayCity = value; changed = true; }
        break;
      case BLE_SETTING_ALARM_ICON_COLOR:
        alarmIconColor = parseAccentColor(value);
        changed = true;
        break;
      case BLE_SETTING_TOOL_NUMBER_COLOR:
        toolNumberColor = parseAccentColor(value);
        changed = true;
        break;
      case BLE_SETTING_TOOL_NUMBER_SIZE:
        toolNumberSize = constrain(value.toInt(), 24, 48);
        changed = true;
        break;
      case BLE_SETTING_TOOL_ICON_SIZE:
        toolIconSize = constrain(value.toInt(), 8, 22);
        changed = true;
        break;
      case BLE_SETTING_WEATHER_REFRESH:
        manualWeatherUpdateRequested = true;
        if (bleWeatherRefresh) bleWeatherRefresh->setValue("PRONTO");
        break;
      case BLE_SETTING_ACCENT:
        accentColor = parseAccentColor(value);
        dimAccentColor = getDimAccentColor(accentColor);
        changed = true;
        break;
      case BLE_SETTING_CITY:
        if (value.length() > 0 && value.length() <= 19) {
          locationName = normalizeLocationName(value);
          customLocationName = true;
          locationFromPhone = false;
          locationNeedsLookup = false;
          changed = true;
          locationChanged = true;
        }
        break;
      case BLE_SETTING_LATITUDE: {
        float latitude = value.toFloat();
        if (latitude >= -90.0f && latitude <= 90.0f) {
          weatherLatitude = latitude;
          locationNeedsLookup = true;
          changed = true;
          locationChanged = true;
        }
        break;
      }
      case BLE_SETTING_LONGITUDE: {
        float longitude = value.toFloat();
        if (longitude >= -180.0f && longitude <= 180.0f) {
          weatherLongitude = longitude;
          locationNeedsLookup = true;
          changed = true;
          locationChanged = true;
        }
        break;
      }
    }
  }

  if (changed) {
    if (fontChanged) {
      fontRenderer.unloadFont();
      FT_Error error = fontFamily == 0
        ? fontRenderer.loadFont(ArialRegularTTF, ArialRegularTTFSize)
        : fontRenderer.loadFont(NotoSans_Bold, sizeof(NotoSans_Bold));
      fontRendererReady = error == 0;
      Serial.printf("Fonte selecionada carregada (id %u): 0x%02X\n", fontFamily, error);
    }
    saveDeviceSettings();
    if (locationChanged) {
      lastWeatherUpdate = 0;
      updateWeather();
    }
    drawPage();
  }
}

void updateWeather() {
  weather = WeatherData();
  lastWeatherUpdate = millis();
  if (WiFi.status() != WL_CONNECTED) {
    usbWeatherRequestPending = true;
    usbWeatherRequestMs = millis();
    Serial.printf("WXREQ:%.4f,%.4f,%s,%s\n", weatherLatitude, weatherLongitude, holidayCountry.c_str(), holidayRegion.c_str());
    return;
  }
  usbWeatherRequestPending = false;

  if (locationNeedsLookup) resolveLocationForWeather();

  WiFiClientSecure client;
  client.setInsecure();
  client.setTimeout(2000);
  HTTPClient http;
  String url = "https://api.open-meteo.com/v1/forecast?latitude=";
  url += String(weatherLatitude, 4);
  url += "&longitude=";
  url += String(weatherLongitude, 4);
  url += "&current=temperature_2m,weather_code,cloud_cover,precipitation,rain,is_day&hourly=temperature_2m,precipitation_probability&daily=temperature_2m_max,temperature_2m_min,precipitation_probability_max,weather_code&forecast_days=3&timezone=auto";

  http.setTimeout(2000);
  http.setConnectTimeout(2000);
  if (!http.begin(client, url)) {
    usbWeatherRequestPending = true;
    usbWeatherRequestMs = millis();
    Serial.printf("WXREQ:%.4f,%.4f,%s,%s\n", weatherLatitude, weatherLongitude, holidayCountry.c_str(), holidayRegion.c_str());
    return;
  }
  int status = http.GET();
  if (status == HTTP_CODE_OK) {
    DynamicJsonDocument document(8192);
    DeserializationError error = deserializeJson(document, http.getString());
    if (!error) {
      weather.current = document["current"]["temperature_2m"] | NAN;
      weather.code = document["current"]["weather_code"] | -1;
      weather.cloudCover = document["current"]["cloud_cover"] | NAN;
      weather.precipitation = document["current"]["precipitation"] | NAN;
      weather.rain = document["current"]["rain"] | NAN;
      weather.isDay = document["current"]["is_day"] | 1;
      // WMO weather_code can include precipitation from the preceding 15 minutes.
      // If it is only a trace and there is no measurable rain now, render the
      // current daytime sky condition instead of a lingering rain/drop icon.
      if (weather.isDay && weather.code >= 51 && weather.code <= 67 &&
          !isnan(weather.cloudCover) && !isnan(weather.precipitation) &&
          weather.precipitation < 0.1f && (isnan(weather.rain) || weather.rain < 0.1f)) {
        weather.code = weather.cloudCover < 25.0f ? 0 : weather.cloudCover < 70.0f ? 2 : 3;
      }
      weather.maximum = document["daily"]["temperature_2m_max"][0] | NAN;
      weather.minimum = document["daily"]["temperature_2m_min"][0] | NAN;
      weather.rainProbability = document["daily"]["precipitation_probability_max"][0] | -1;
      JsonArrayConst forecastDates = document["daily"]["time"].as<JsonArrayConst>();
      JsonArrayConst forecastMins = document["daily"]["temperature_2m_min"].as<JsonArrayConst>();
      JsonArrayConst forecastMaxs = document["daily"]["temperature_2m_max"].as<JsonArrayConst>();
      JsonArrayConst forecastCodes = document["daily"]["weather_code"].as<JsonArrayConst>();
      for (uint8_t day = 0; day < 2; day++) {
        weather.nextDate[day] = forecastDates[day + 1] | "";
        weather.nextMinimum[day] = forecastMins[day + 1] | NAN;
        weather.nextMaximum[day] = forecastMaxs[day + 1] | NAN;
        weather.nextCode[day] = forecastCodes[day + 1] | -1;
      }

      float hourlyMinimum = NAN;
      float hourlyMaximum = NAN;
      int hourlyRainProbability = -1;
      JsonArrayConst hourlyTemperatures = document["hourly"]["temperature_2m"].as<JsonArrayConst>();
      JsonArrayConst hourlyRain = document["hourly"]["precipitation_probability"].as<JsonArrayConst>();
      for (JsonVariantConst item : hourlyTemperatures) {
        float value = item.as<float>();
        if (isnan(value)) continue;
        hourlyMinimum = isnan(hourlyMinimum) ? value : min(hourlyMinimum, value);
        hourlyMaximum = isnan(hourlyMaximum) ? value : max(hourlyMaximum, value);
      }
      for (JsonVariantConst item : hourlyRain) {
        if (item.isNull()) continue;
        hourlyRainProbability = max(hourlyRainProbability, item.as<int>());
      }
      if (isnan(weather.minimum)) weather.minimum = hourlyMinimum;
      if (isnan(weather.maximum)) weather.maximum = hourlyMaximum;
      if (weather.rainProbability < 0) weather.rainProbability = hourlyRainProbability;
      weather.valid = !isnan(weather.current);
    }
  }
  http.end();
  if (!weather.valid) {
    usbWeatherRequestPending = true;
    usbWeatherRequestMs = millis();
    Serial.printf("WXREQ:%.4f,%.4f,%s,%s\n", weatherLatitude, weatherLongitude, holidayCountry.c_str(), holidayRegion.c_str());
  }
  lastWeatherUpdate = millis();
}

void processUsbWeatherBridge() {
  while (Serial.available()) {
    char incoming = (char)Serial.read();
    if (incoming == '\r') continue;
    if (incoming != '\n') {
      if (usbWeatherInput.length() < 16000) usbWeatherInput += incoming;
      else usbWeatherInput = "";
      continue;
    }
    if (!usbWeatherInput.startsWith("WXRES:")) { usbWeatherInput = ""; continue; }
    String payload = usbWeatherInput.substring(6);
    usbWeatherInput = "";
    DynamicJsonDocument document(24576);
    if (deserializeJson(document, payload)) continue;
    JsonObjectConst weatherDocument = document["weather"].as<JsonObjectConst>();
    WeatherData received;
    received.current = weatherDocument["current"]["temperature_2m"] | NAN;
    received.code = weatherDocument["current"]["weather_code"] | -1;
    received.cloudCover = weatherDocument["current"]["cloud_cover"] | NAN;
    received.precipitation = weatherDocument["current"]["precipitation"] | NAN;
    received.rain = weatherDocument["current"]["rain"] | NAN;
    received.isDay = weatherDocument["current"]["is_day"] | 1;
    received.minimum = weatherDocument["daily"]["temperature_2m_min"][0] | NAN;
    received.maximum = weatherDocument["daily"]["temperature_2m_max"][0] | NAN;
    received.rainProbability = weatherDocument["daily"]["precipitation_probability_max"][0] | -1;
    JsonArrayConst dates = weatherDocument["daily"]["time"].as<JsonArrayConst>();
    JsonArrayConst mins = weatherDocument["daily"]["temperature_2m_min"].as<JsonArrayConst>();
    JsonArrayConst maxs = weatherDocument["daily"]["temperature_2m_max"].as<JsonArrayConst>();
    JsonArrayConst codes = weatherDocument["daily"]["weather_code"].as<JsonArrayConst>();
    for (uint8_t day = 0; day < 2; day++) {
      received.nextDate[day] = dates[day + 1] | "";
      received.nextMinimum[day] = mins[day + 1] | NAN;
      received.nextMaximum[day] = maxs[day + 1] | NAN;
      received.nextCode[day] = codes[day + 1] | -1;
    }
    received.valid = !isnan(received.current) && received.code >= 0;
    if (received.valid) weather = received;
    int64_t hostEpoch = document["epoch"] | 0LL;
    if (hostEpoch > 1760000000LL) {
      struct timeval hostTime = {};
      hostTime.tv_sec = (time_t)hostEpoch;
      settimeofday(&hostTime, nullptr);
      tzset();
      clockHasCachedTime = false;
      updateFirmwareUploadDate();
    }
    if (document["holidaysOk"] | false) {
      publicHolidayCount = 0;
      String sourceRegion = document["holidayRegion"] | "";
      JsonArrayConst holidays = document["holidays"].as<JsonArrayConst>();
      for (JsonObjectConst item : holidays) {
        String date = item["date"] | "";
        String name = item["localName"] | "";
        bool applies = item["global"] | false;
        JsonArrayConst counties = item["counties"].as<JsonArrayConst>();
        for (JsonVariantConst subdivision : counties) if (subdivision.as<String>() == sourceRegion) applies = true;
        if (!applies || date.length() != 10 || name.isEmpty() || publicHolidayCount >= 48) continue;
        publicHolidays[publicHolidayCount].date = date;
        publicHolidays[publicHolidayCount].name = name;
        publicHolidayCount++;
      }
      holidayLoadedYear = document["holidayYear"] | 0;
      lastHolidayFetchMs = millis();
      lastHolidayAttemptMs = millis();
      if (activePage == 4 || activePage == 5) drawPage();
    }
    lastWeatherUpdate = millis();
    usbWeatherRequestPending = false;
    if (activePage == 0 || activePage == 2) drawPage();
  }
  if (usbWeatherRequestPending && millis() - usbWeatherRequestMs >= 20000UL) {
    usbWeatherRequestPending = false;
    weather = WeatherData();
    lastWeatherUpdate = millis();
    if (activePage == 0 || activePage == 2) drawPage();
  }
}

void updatePublicHolidays() {
  if (WiFi.status() != WL_CONNECTED) return;
  struct tm now;
  if (!getCurrentLocalTime(now)) return;
  int year = now.tm_year + 1900;
  if (holidayLoadedYear == year && lastHolidayFetchMs && millis() - lastHolidayFetchMs < 12UL * 60UL * 60UL * 1000UL) return;
  if (lastHolidayAttemptMs && millis() - lastHolidayAttemptMs < 10UL * 60UL * 1000UL) return;
  lastHolidayAttemptMs = millis();
  WiFiClientSecure client;
  client.setInsecure();
  HTTPClient http;
  String url = "https://date.nager.at/api/v3/PublicHolidays/" + String(year) + "/" + holidayCountry;
  http.setTimeout(5000);
  http.setConnectTimeout(4000);
  if (!http.begin(client, url)) return;
  if (http.GET() == HTTP_CODE_OK) {
    DynamicJsonDocument document(16384);
    DeserializationError error = deserializeJson(document, http.getString());
    if (!error && document.is<JsonArray>()) {
      publicHolidayCount = 0;
      for (JsonObjectConst item : document.as<JsonArrayConst>()) {
        String date = item["date"] | "";
        String name = item["localName"] | "";
        bool applies = item["global"] | false;
        JsonArrayConst counties = item["counties"].as<JsonArrayConst>();
        for (JsonVariantConst subdivision : counties) if (subdivision.as<String>() == holidayRegion) applies = true;
        if (!applies || date.length() != 10 || name.isEmpty() || publicHolidayCount >= 48) continue;
        publicHolidays[publicHolidayCount].date = date;
        publicHolidays[publicHolidayCount].name = name;
        publicHolidayCount++;
      }
      holidayLoadedYear = year;
      lastHolidayFetchMs = millis();
      if (activePage == 4 || activePage == 5) drawPage();
      Serial.printf("Feriados carregados: %u (%s, %s; cidade: %s)\n", publicHolidayCount, holidayCountry.c_str(), holidayRegion.c_str(), holidayCity.c_str());
    }
  }
  http.end();
}

uint16_t normalizeFontPixelSize(uint16_t pixelSize) {
  if (pixelSize <= 3) return 10;
  if (pixelSize <= 5) return 20;
  if (pixelSize <= 11) return 30;
  return pixelSize;
}

void prepareText(uint16_t pixelSize, uint16_t color) {
  fontRenderer.setFontSize(normalizeFontPixelSize(pixelSize));
  fontRenderer.setFontColor(color);
  fontRenderer.setBackgroundColor(COLOR_BG);
}

void prepareClockText(uint16_t pixelSize, uint16_t color) {
  fontRenderer.setFontSize(pixelSize);
  fontRenderer.setFontColor(color);
  fontRenderer.setBackgroundColor(COLOR_BG);
}

void drawTextCentered(const String& text, int x, int y, uint16_t pixelSize, uint16_t color) {
  if (!fontRendererReady) return;
  prepareText(pixelSize, color);
  fontRenderer.setAlignment(Align::MiddleCenter);
  fontRenderer.drawString(text.c_str(), x, y, color, COLOR_BG, Layout::Horizontal);
  if (fontBold) fontRenderer.drawString(text.c_str(), x + 1, y, color, COLOR_BG, Layout::Horizontal);
}

void drawFrameBase(uint16_t color) {
  int x = CLOCK_FRAME_MODE == FRAME_AROUND_TIME ? 18 : 12;
  int y = CLOCK_FRAME_MODE == FRAME_AROUND_TIME ? 62 : 12;
  int width = CLOCK_FRAME_MODE == FRAME_AROUND_TIME ? 444 : display->width() - 24;
  int height = CLOCK_FRAME_MODE == FRAME_AROUND_TIME ? 138 : display->height() - 24;
  const int thickness = 6;
  const int radius = 20;
  for (int inset = 0; inset < thickness; inset++) {
    display->drawRoundRect(x + inset, y + inset, width - inset * 2, height - inset * 2, radius - inset, color);
  }
}

void getFrameGeometry(int& left, int& top, int& right, int& bottom, float& radius) {
  const int frameX = CLOCK_FRAME_MODE == FRAME_AROUND_TIME ? 18 : 12;
  const int frameY = CLOCK_FRAME_MODE == FRAME_AROUND_TIME ? 62 : 12;
  const int frameWidth = CLOCK_FRAME_MODE == FRAME_AROUND_TIME ? 444 : display->width() - 24;
  const int frameHeight = CLOCK_FRAME_MODE == FRAME_AROUND_TIME ? 138 : display->height() - 24;
  const int thickness = 6;
  left = frameX + thickness / 2;
  top = frameY + thickness / 2;
  right = frameX + frameWidth - thickness / 2;
  bottom = frameY + frameHeight - thickness / 2;
  radius = 20.0f - thickness / 2.0f;
}

void getFramePoint(float distance, float topLength, float sideLength, float cornerLength, int left, int top, int right, int bottom, float radius, int& pointX, int& pointY) {
  float arc = cornerLength;
  float angle;
  if (distance < topLength) {
    pointX = left + radius + int(distance);
    pointY = top;
  } else if ((distance -= topLength) < arc) {
    angle = -static_cast<float>(M_PI) / 2.0f + distance / radius;
    pointX = int(right - radius + radius * cosf(angle));
    pointY = int(top + radius + radius * sinf(angle));
  } else if ((distance -= arc) < sideLength) {
    pointX = right;
    pointY = top + int(radius + distance);
  } else if ((distance -= sideLength) < arc) {
    angle = distance / radius;
    pointX = int(right - radius + radius * cosf(angle));
    pointY = int(bottom - radius + radius * sinf(angle));
  } else if ((distance -= arc) < topLength) {
    pointX = right - int(radius + distance);
    pointY = bottom;
  } else if ((distance -= topLength) < arc) {
    angle = static_cast<float>(M_PI) / 2.0f + distance / radius;
    pointX = int(left + radius + radius * cosf(angle));
    pointY = int(bottom - radius + radius * sinf(angle));
  } else if ((distance -= arc) < sideLength) {
    pointX = left;
    pointY = bottom - int(radius + distance);
  } else {
    distance -= sideLength;
    angle = static_cast<float>(M_PI) + distance / radius;
    pointX = int(left + radius + radius * cosf(angle));
    pointY = int(top + radius + radius * sinf(angle));
  }
}

void drawFrameTrailRange(uint16_t color, float fromProgress, float toProgress) {
  int left;
  int top;
  int right;
  int bottom;
  float radius;
  getFrameGeometry(left, top, right, bottom, radius);

  const float topLength = right - left - 2.0f * radius;
  const float sideLength = bottom - top - 2.0f * radius;
  const float cornerLength = static_cast<float>(M_PI) * radius / 2.0f;
  const float perimeter = 2.0f * (topLength + sideLength) + 4.0f * cornerLength;
  float startDistance = constrain(fromProgress, 0.0f, 1.0f) * perimeter;
  float endDistance = constrain(toProgress, 0.0f, 1.0f) * perimeter;
  int steps = max(1, int(ceilf((endDistance - startDistance) / 2.0f)));
  int previousX;
  int previousY;
  getFramePoint(startDistance, topLength, sideLength, cornerLength, left, top, right, bottom, radius, previousX, previousY);
  display->fillCircle(previousX, previousY, 3, color);

  for (int step = 1; step <= steps; step++) {
    float distance = startDistance + (endDistance - startDistance) * step / steps;
    int pointX;
    int pointY;
    getFramePoint(distance, topLength, sideLength, cornerLength, left, top, right, bottom, radius, pointX, pointY);
    display->drawLine(previousX, previousY, pointX, pointY, color);
    display->fillCircle(pointX, pointY, 3, color);
    previousX = pointX;
    previousY = pointY;
  }
}

float getMinuteProgress(const tm& now) {
  timeval clockTime;
  gettimeofday(&clockTime, nullptr);
  float secondWithinMinute = now.tm_sec + clockTime.tv_usec / 1000000.0f;
  if (clockTime.tv_sec < 1700000000 && clockHasCachedTime) {
    unsigned long elapsedMs = millis() - cachedClockAtMs;
    secondWithinMinute = (now.tm_sec + elapsedMs / 1000.0f);
  } else if (clockTime.tv_sec < 1700000000) {
    secondWithinMinute = (millis() % 60000) / 1000.0f;
  }
  return fmodf(secondWithinMinute, 60.0f) / 60.0f;
}

void drawClockText(const String& text, int centerX, int centerY, uint16_t pixelSize) {
  if (!fontRendererReady) return;
  prepareClockText(pixelSize, clockColor);
  fontRenderer.setAlignment(Align::MiddleCenter);
  fontRenderer.drawString(text.c_str(), centerX, centerY, clockColor, COLOR_BG, Layout::Horizontal);
  if (fontBold) fontRenderer.drawString(text.c_str(), centerX + 1, centerY, clockColor, COLOR_BG, Layout::Horizontal);
}

void drawTextAt(const String& text, int x, int y, uint16_t pixelSize, uint16_t color) {
  if (!fontRendererReady) return;
  prepareText(pixelSize, color);
  fontRenderer.setAlignment(Align::TopLeft);
  fontRenderer.drawString(text.c_str(), x, y, color, COLOR_BG, Layout::Horizontal);
  if (fontBold) fontRenderer.drawString(text.c_str(), x + 1, y, color, COLOR_BG, Layout::Horizontal);
}

uint16_t blendIconColor(uint16_t background, uint16_t foreground, uint8_t alpha) {
  uint32_t inverse = 255 - alpha;
  uint16_t red = ((background >> 11) & 0x1F) * inverse + ((foreground >> 11) & 0x1F) * alpha;
  uint16_t green = ((background >> 5) & 0x3F) * inverse + ((foreground >> 5) & 0x3F) * alpha;
  uint16_t blue = (background & 0x1F) * inverse + (foreground & 0x1F) * alpha;
  return (((red / 255) & 0x1F) << 11) | (((green / 255) & 0x3F) << 5) | ((blue / 255) & 0x1F);
}

void drawAlphaIcon(const uint8_t* alpha, int size, int x, int y, uint16_t color) {
  for (int row = 0; row < size; row++) {
    for (int column = 0; column < size; column++) {
      uint8_t opacity = pgm_read_byte(alpha + row * size + column);
      if (opacity > 3) {
        display->drawPixel(x + column, y + row, blendIconColor(COLOR_BG, color, opacity));
      }
    }
  }
}

void drawWifiIcon(int x, int y) {
  int rssi = WiFi.status() == WL_CONNECTED ? WiFi.RSSI() : -100;
  uint8_t ramp = WiFi.status() != WL_CONNECTED ? 5 : rssi > -55 ? 4 : rssi > -67 ? 3 : rssi > -75 ? 2 : rssi > -85 ? 1 : 0;
  // All footer icons receive a center point; align the 32x32 Wi-Fi bitmap to it.
  drawAlphaIcon(wifi_ramp_alpha + static_cast<uint16_t>(ramp) * 32 * 32, 32, x - 16, y - 16, networkColor);
}

void drawInfoIcon(int centerX, int centerY) {
  drawAlphaIcon(info_icon_alpha, 32, centerX - 16, centerY - 16, infoColor);
}

void drawCalendarIcon(int centerX, int centerY, uint16_t color) {
  display->drawRoundRect(centerX - 13, centerY - 11, 26, 23, 4, color);
  display->drawLine(centerX - 12, centerY - 4, centerX + 12, centerY - 4, color);
  display->drawLine(centerX - 7, centerY - 14, centerX - 7, centerY - 8, color);
  display->drawLine(centerX + 7, centerY - 14, centerX + 7, centerY - 8, color);
  display->fillCircle(centerX - 5, centerY + 2, 1, color);
  display->fillCircle(centerX + 2, centerY + 2, 1, color);
  display->fillCircle(centerX - 5, centerY + 8, 1, color);
  display->fillCircle(centerX + 2, centerY + 8, 1, color);
}

void drawNotificationIcon(int centerX, int centerY, uint16_t color) {
  drawAlphaIcon(notification_icon_alpha, 32, centerX - 16, centerY - 16, color);
}

void drawAlarmIcon(int centerX, int centerY, uint16_t color) {
  display->drawCircle(centerX, centerY, 13, color);
  display->drawCircle(centerX, centerY, 12, color);
  for (int tick = 0; tick < 12; tick++) {
    float angle = (tick * 30 - 90) * 0.0174532925f;
    int inner = tick % 3 == 0 ? 8 : 10;
    int x1 = centerX + lroundf(cosf(angle) * inner);
    int y1 = centerY + lroundf(sinf(angle) * inner);
    int x2 = centerX + lroundf(cosf(angle) * 11);
    int y2 = centerY + lroundf(sinf(angle) * 11);
    display->drawLine(x1, y1, x2, y2, color);
  }
  display->drawLine(centerX, centerY, centerX - 1, centerY - 7, color);
  display->drawLine(centerX, centerY, centerX + 6, centerY + 3, color);
  display->fillCircle(centerX, centerY, 2, color);
}

String calendarDateString(int year, int month, int day) {
  char date[11];
  snprintf(date, sizeof(date), "%04d-%02d-%02d", year, month, day);
  return String(date);
}

void beginCalendarAtToday() {
  struct tm now;
  if (!getCurrentLocalTime(now)) {
    now = cachedClockTime;
  }
  calendarViewYear = now.tm_year + 1900;
  calendarViewMonth = now.tm_mon;
  selectedCalendarDay = now.tm_mday > 0 ? now.tm_mday : 1;
}

void drawTodayEventReminder(const tm& now) {
  if (!calendarReminderEnabled) {
    display->drawLine(24, 238, display->width() - 24, 238, COLOR_PANEL);
    return;
  }
  String today = calendarDateString(now.tm_year + 1900, now.tm_mon + 1, now.tm_mday);
  uint8_t count = countEventsOnDate(today);
  if (!count) {
    display->drawLine(24, 238, display->width() - 24, 238, COLOR_PANEL);
    return;
  }
  String reminder = "HOJE: " + firstEventOnDate(today);
  if (count > 1) reminder += " +" + String(count - 1);
  if (reminder.length() > 32) reminder = reminder.substring(0, 29) + "...";
  drawTextCentered(reminder, display->width() / 2, 238, 12, COLOR_YELLOW);
}

void drawAccentedLine(const char* asciiText, int x, int y, uint8_t size, int tildeIndex, int graveIndex, int acuteIndex, int cedillaIndex, uint16_t color) {
  (void)tildeIndex;
  (void)graveIndex;
  (void)acuteIndex;
  (void)cedillaIndex;
  drawTextAt(asciiText, x, y, size, color);
}

void drawQRCodeModules(const uint8_t* modules, uint8_t moduleCount) {
  const int scale = 3;
  const int quietZone = 4;
  const int qrPixels = (moduleCount + quietZone * 2) * scale;
  const int qrX = display->width() - qrPixels - 12;
  const int qrY = 62;
  display->fillRect(qrX, qrY, qrPixels, qrPixels, COLOR_WHITE);
  for (int row = 0; row < moduleCount; row++) {
    for (int column = 0; column < moduleCount; column++) {
      uint32_t offset = row * moduleCount + column;
      if (modules[offset >> 3] & (1 << (7 - (offset & 0x07)))) {
        int moduleX = qrX + (column + quietZone) * scale;
        int moduleY = qrY + (row + quietZone) * scale;
        display->fillRect(moduleX, moduleY, scale, scale, COLOR_BG);
      }
    }
  }
  drawTextCentered("APONTE A CAMERA", qrX + qrPixels / 2, qrY + qrPixels + 10, 1, COLOR_MUTED);
}

void drawConfigQRCode() {
  static QRCode code;
  if (qrcode_getBufferSize(QR_VERSION) > sizeof(qrModules) ||
      qrcode_initText(&code, qrModules, QR_VERSION, ECC_LOW, CONFIG_PAGE_URL) != 0) {
    drawTextCentered("QR indisponivel", 382, 160, 1, COLOR_MUTED);
    return;
  }
  drawQRCodeModules(code.modules, code.size);
}

void drawDetailHeader(const char* title) {
  (void)title;
  uint16_t headerColor = closeIconColor;
  int half = constrain(closeIconSize / 2, 8, 22);
  display->drawLine(26 - half, 26, 26 + half, 26, headerColor);
  display->drawLine(26 - half, 26, 26 - half / 4, 26 - half * 3 / 4, headerColor);
  display->drawLine(26 - half, 26, 26 - half / 4, 26 + half * 3 / 4, headerColor);
}

void drawRefreshIcon(int x, int y, uint16_t color) {
  display->drawCircle(x, y, 11, color);
  display->fillRect(x + 5, y - 13, 12, 8, COLOR_BG);
  display->fillTriangle(x + 4, y - 12, x + 14, y - 12, x + 12, y - 3, color);
  display->fillRect(x - 17, y + 5, 12, 8, COLOR_BG);
  display->fillTriangle(x - 4, y + 12, x - 14, y + 12, x - 12, y + 3, color);
}

void drawHomeScreen() {
  display->fillScreen(COLOR_BG);
  struct tm now;
  if (getCurrentLocalTime(now)) {
    lastClockMinute = now.tm_min;
    lastFramePaintMs = millis();
    bool darkenThisCycle = (now.tm_min % 2) == 0;
    uint16_t frameBaseColor = darkenThisCycle ? accentColor : dimAccentColor;
    uint16_t frameTrailColor = darkenThisCycle ? dimAccentColor : accentColor;
    float frameProgress = getMinuteProgress(now);
    drawFrameBase(frameBaseColor);
    drawFrameTrailRange(frameTrailColor, 0.0f, frameProgress);
    lastFrameProgress = frameProgress;
    char timeText[6];
    snprintf(timeText, sizeof(timeText), "%02d:%02d", now.tm_hour, now.tm_min);
    drawClockText(timeText, display->width() / 2, 106, clockFontSize);

    char dateText[24];
    snprintf(dateText, sizeof(dateText), "%s - %02d/%02d/%04d", weekdays[now.tm_wday], now.tm_mday, now.tm_mon + 1, now.tm_year + 1900);
    drawTextCentered(dateText, display->width() / 2, 198, dateFontSize, dateColor);
    drawTodayEventReminder(now);
  } else {
    lastFramePaintMs = millis();
    drawFrameBase(accentColor);
    lastFrameProgress = getMinuteProgress(now);
    drawFrameTrailRange(dimAccentColor, 0.0f, lastFrameProgress);
    drawTextCentered("--:--", display->width() / 2, 106, clockFontSize, clockColor);
    drawTextCentered("--/--/----", display->width() / 2, 198, dateFontSize, dateColor);
  }

  // Seven evenly spaced centers, tangent-safe to the left/right frame edges.
  const int footerY = display->height() - 60;
  if (weather.valid) drawWeatherIcon(weather.code, 36, footerY);
  if (weather.valid) {
    drawTextCentered(String(weather.current, 0) + " C", 104, footerY, min(temperatureFontSize, (uint16_t)18), temperatureColor);
  } else {
    drawTextCentered("-- C", 104, footerY, min(temperatureFontSize, (uint16_t)18), temperatureColor);
  }
  drawCalendarIcon(172, footerY, infoColor);
  drawNotificationIcon(240, footerY, infoColor);
  drawAlarmIcon(308, footerY, alarmIconColor);
  drawWifiIcon(376, footerY);
  drawInfoIcon(444, footerY);
}

void drawWeatherIcon(int code, int x, int y) {
  const uint16_t* bitmap = weather_cloudy;
  const uint8_t* mask = weather_cloudy_mask;
  if (code == 0) {
    bitmap = weather_sunny;
    mask = weather_sunny_mask;
  } else if (code == 1 || code == 2) {
    bitmap = weather_partly_cloudy;
    mask = weather_partly_cloudy_mask;
  } else if (code == 3 || code == 45 || code == 48) {
    bitmap = weather_cloudy;
    mask = weather_cloudy_mask;
  } else if (code >= 51 && code <= 57) {
    bitmap = weather_drizzle;
    mask = weather_drizzle_mask;
  } else if ((code >= 61 && code <= 67) || (code >= 80 && code <= 82)) {
    bitmap = weather_heavy_rain;
    mask = weather_heavy_rain_mask;
  } else if (code >= 71 && code <= 77 || code >= 85 && code <= 86) {
    bitmap = weather_heavy_snow;
    mask = weather_heavy_snow_mask;
  } else if (code >= 95) {
    bitmap = weather_strong_thunderstorms;
    mask = weather_strong_thunderstorms_mask;
  } else if (code == 79) {
    bitmap = weather_windy;
    mask = weather_windy_mask;
  }
  display->draw16bitRGBBitmapWithMask(x - WEATHER_ICON_SIZE / 2, y - WEATHER_ICON_SIZE / 2, bitmap, mask, WEATHER_ICON_SIZE, WEATHER_ICON_SIZE);
}

const char* weatherDescription(int code) {
  if (code == 0) return "Ceu limpo";
  if (code <= 3) return "Parcialmente nublado";
  if (code == 45 || code == 48) return "Neblina";
  if (code <= 57) return "Garoa";
  if (code <= 67) return "Chuva";
  if (code <= 77) return "Neve";
  if (code <= 82) return "Pancadas de chuva";
  if (code <= 86) return "Neve";
  if (code >= 95) return "Tempestade";
  return "Condicao atual";
}

void drawWeatherMetricIcon(uint8_t metric, int x, int y, uint16_t color) {
  if (metric < 2) {
    // Thermometer plus a direction arrow: down for minimum, up for maximum.
    display->drawRoundRect(x + 3, y - 11, 9, 21, 4, color);
    display->drawLine(x + 7, y - 6, x + 7, y + 8, color);
    display->fillCircle(x + 7, y + 10, 5, color);
    const int arrowX = x + 23;
    if (metric == 0) {
      display->drawLine(arrowX, y - 8, arrowX, y + 8, color);
      display->drawLine(arrowX - 5, y + 3, arrowX, y + 8, color);
      display->drawLine(arrowX + 5, y + 3, arrowX, y + 8, color);
    } else {
      display->drawLine(arrowX, y + 8, arrowX, y - 8, color);
      display->drawLine(arrowX - 5, y - 3, arrowX, y - 8, color);
      display->drawLine(arrowX + 5, y - 3, arrowX, y - 8, color);
    }
    return;
  }

  // Cloud with three raindrops.
  display->drawCircle(x + 8, y - 1, 7, color);
  display->drawCircle(x + 17, y - 5, 9, color);
  display->drawCircle(x + 26, y - 1, 7, color);
  display->drawLine(x + 2, y + 4, x + 32, y + 4, color);
  display->drawLine(x + 8, y + 8, x + 5, y + 13, color);
  display->drawLine(x + 18, y + 8, x + 15, y + 13, color);
  display->drawLine(x + 28, y + 8, x + 25, y + 13, color);
}

void drawWeatherPage() {
  drawDetailHeader("PREVISAO DE HOJE");
  drawRefreshIcon(display->width() - 34, 26, infoColor);
  const bool liveDataAvailable = weather.valid;
  if (!liveDataAvailable) {
    drawTextCentered("-", display->width() / 2, 158, 24, COLOR_MUTED);
    return;
  }
  // Keep the same screen structure offline; only live numeric readings become dashes.
  drawWeatherIcon(weather.code, 78, 92);
  const uint16_t currentSize = min((uint16_t)(temperatureFontSize + 8), (uint16_t)34);
  const uint16_t detailSize = constrain((int)weatherDetailFontSize + 2, 16, 22);
  drawTextAt(liveDataAvailable ? String(weather.current, 1) + " C" : "- C", 116, 58, currentSize, temperatureColor);
  String condition = liveDataAvailable ? weatherDescription(weather.code) : "-";
  if (condition.length() > 15) condition = condition.substring(0, 12) + "...";
  drawTextAt(condition, 116, 99, min(detailSize, (uint16_t)18), weatherColor);

  String city = locationName;
  if (city.length() > 15) city = city.substring(0, 12) + "...";
  drawTextAt(city, 116, 127, min(min(cityFontSize, detailSize), (uint16_t)18), cityColor);

  const int cardX = 278;
  const int cardWidth = display->width() - cardX - 12;
  const int cardHeight = 42;
  const int cardGap = 7;
  const uint16_t valueSize = min(detailSize, (uint16_t)14);
  const char* labels[] = {"MIN", "MAX", "CHUVA"};
  const uint16_t metrics[] = {0, 1, 2};
  String values[] = {
    !liveDataAvailable || isnan(weather.minimum) ? "-" : String(weather.minimum, 0) + " C",
    !liveDataAvailable || isnan(weather.maximum) ? "-" : String(weather.maximum, 0) + " C",
    !liveDataAvailable || weather.rainProbability < 0 ? "-" : String(weather.rainProbability) + "%"
  };
  for (int i = 0; i < 3; i++) {
    const int cardY = 48 + i * (cardHeight + cardGap);
    display->fillRoundRect(cardX, cardY, cardWidth, cardHeight, 7, COLOR_PANEL);
    drawWeatherMetricIcon(metrics[i], cardX + 8, cardY + 20, weatherColor);
    drawTextAt(labels[i], cardX + 50, cardY + 3, 11, weatherColor);
    drawTextAt(values[i], cardX + 50, cardY + 20, valueSize, weatherColor);
  }
  for (uint8_t day = 0; day < 2; day++) {
    int y = 204 + day * 54;
    display->fillRoundRect(10, y, display->width() - 20, 48, 8, COLOR_PANEL);
    String dateLabel = weather.nextDate[day].length() >= 10 ? weather.nextDate[day].substring(5) : "--/--";
    drawTextAt(dateLabel, 24, y + 14, 14, weatherColor);
    drawWeatherIcon(weather.nextCode[day], 124, y + 24);
    String range = !liveDataAvailable || isnan(weather.nextMinimum[day]) || isnan(weather.nextMaximum[day])
      ? "- / - C" : String(weather.nextMinimum[day], 0) + " / " + String(weather.nextMaximum[day], 0) + " C";
    drawTextAt(range, 164, y + 14, min(detailSize, (uint16_t)18), weatherColor);
  }
}

void drawWifiPage() {
  drawDetailHeader("WI-FI");
  const bool connected = WiFi.status() == WL_CONNECTED;
  const uint16_t labelColor = networkColor;
  const uint16_t valueColor = networkColor;
  const uint16_t panelColor = COLOR_PANEL;
  display->drawRoundRect(18, 58, display->width() - 36, 62, 12, panelColor);
  drawTextAt("REDE CONECTADA", 32, 68, 1, labelColor);
  String ssid = connected ? WiFi.SSID() : "Desconectado";
  drawTextAt(ssid, 32, 87, min(networkFontSize, (uint16_t)22), valueColor);

  const int cardWidth = (display->width() - 48) / 2;
  display->drawRoundRect(18, 130, cardWidth, 60, 10, panelColor);
  display->drawRoundRect(30 + cardWidth, 130, cardWidth, 60, 10, panelColor);
  drawTextAt("ENDERECO IP", 30, 139, 1, labelColor);
  drawTextAt(connected ? WiFi.localIP().toString() : "--", 30, 158, min(networkFontSize, (uint16_t)19), valueColor);
  drawTextAt("SINAL", 42 + cardWidth, 139, 1, labelColor);
  drawTextAt(connected ? String(WiFi.RSSI()) + " dBm" : "--", 42 + cardWidth, 158, min(networkFontSize, (uint16_t)19), valueColor);

  display->drawRoundRect(18, 200, cardWidth, 60, 10, panelColor);
  display->drawRoundRect(30 + cardWidth, 200, cardWidth, 60, 10, panelColor);
  drawTextAt("GATEWAY", 30, 209, 1, labelColor);
  drawTextAt(connected ? WiFi.gatewayIP().toString() : "--", 30, 228, min(networkFontSize, (uint16_t)19), valueColor);
  drawTextAt("ESTADO", 42 + cardWidth, 209, 1, labelColor);
  drawTextAt(connected ? "CONECTADO" : "RECONECTANDO", 42 + cardWidth, 228, min(networkFontSize, (uint16_t)17), valueColor);

  display->drawRoundRect(18, 270, display->width() - 36, 36, 10, panelColor);
  drawTextCentered("REDES WI-FI SALVAS", display->width() / 2, 288, 16, infoColor);
}

void drawSavedWifiPage() {
  drawDetailHeader("REDES SALVAS");
  const String connectedSsid = WiFi.status() == WL_CONNECTED ? WiFi.SSID() : "";
  if (!savedWifiNetworkCount) {
    drawTextCentered("NENHUMA REDE SALVA", display->width() / 2, 150, 18, networkColor);
    drawTextCentered("Adicione redes pelo configurador", display->width() / 2, 182, 14, infoColor);
    return;
  }
  int rowY = 54;
  for (uint8_t index = 0; index < savedWifiNetworkCount; index++) {
    const String& ssid = savedWifiNetworks[index].ssid;
    const bool connected = ssid == connectedSsid;
    display->drawRoundRect(20, rowY, display->width() - 40, 38, 9, connected ? accentColor : COLOR_PANEL);
    drawTextAt(String(index + 1) + ".", 31, rowY + 10, 13, connected ? accentColor : infoColor);
    drawTextAt(ssid, 60, rowY + 10, min(networkFontSize, (uint16_t)16), networkColor);
    if (connected) drawTextAt("OK", display->width() - 78, rowY + 10, 12, accentColor);
    const int deleteX = display->width() - 39;
    const int deleteY = rowY + 19;
    display->drawCircle(deleteX, deleteY, 10, infoColor);
    display->drawLine(deleteX - 4, deleteY - 4, deleteX + 4, deleteY + 4, infoColor);
    display->drawLine(deleteX + 4, deleteY - 4, deleteX - 4, deleteY + 4, infoColor);
    rowY += 45;
  }
}

void drawInfoPage() {
  drawDetailHeader("SOBRE O RELOGIO");
  drawTextAt("VERSAO", 22, 72, 1, infoColor);
  drawTextAt(FIRMWARE_VERSION, 22, 91, 2, infoColor);
  drawTextAt("CRIADOR", 22, 124, 1, infoColor);
  drawAccentedLine("JOAO FELIX", 22, 143, 2, 2, -1, -1, -1, infoColor);
  drawTextAt(String("UPLOAD: ") + firmwareUploadDate + " " + firmwareUploadTime, 22, 177, 1, infoColor);
  drawTextAt(bleClientConnected ? "BLUETOOTH CONECTADO" : "BLUETOOTH DISPONIVEL", 22, 204, 1, infoColor);
  drawConfigQRCode();
}

void drawCalendarTextCentered(const String& text, int x, int y, uint8_t pixelSize, uint16_t color) {
  if (!fontRendererReady) return;
  prepareClockText(pixelSize, color);
  fontRenderer.setAlignment(Align::MiddleCenter);
  fontRenderer.drawString(text.c_str(), x, y, color, COLOR_BG, Layout::Horizontal);
  if (fontBold) fontRenderer.drawString(text.c_str(), x + 1, y, color, COLOR_BG, Layout::Horizontal);
}

void drawCalendarPage() {
  drawDetailHeader("CALENDARIO");
  static const char* monthNames[] = {"JANEIRO", "FEVEREIRO", "MARCO", "ABRIL", "MAIO", "JUNHO", "JULHO", "AGOSTO", "SETEMBRO", "OUTUBRO", "NOVEMBRO", "DEZEMBRO"};
  static const char* weekdayNames[] = {"D", "S", "T", "Q", "Q", "S", "S"};
  drawCalendarTextCentered(String(monthNames[calendarViewMonth]) + " " + String(calendarViewYear), 244, 65, calendarMonthFontSize, calendarMonthColor);
  const int previousX = display->width() - 112;
  const int nextX = display->width() - 48;
  display->drawLine(previousX + 6, 65, previousX - 2, 65, weatherColor);
  display->drawLine(previousX - 2, 65, previousX + 3, 60, weatherColor);
  display->drawLine(previousX - 2, 65, previousX + 3, 70, weatherColor);
  display->drawLine(nextX - 6, 65, nextX + 2, 65, weatherColor);
  display->drawLine(nextX + 2, 65, nextX - 3, 60, weatherColor);
  display->drawLine(nextX + 2, 65, nextX - 3, 70, weatherColor);

  const int gridLeft = 12;
  const int cellWidth = (display->width() - 24) / 7;
  const int gridTop = 100;
  const int cellHeight = 30;
  for (int column = 0; column < 7; column++) {
    int centerX = gridLeft + column * cellWidth + cellWidth / 2;
    drawCalendarTextCentered(weekdayNames[column], centerX, 89, calendarWeekdayFontSize, calendarWeekdayColor);
  }

  struct tm firstDay = {};
  firstDay.tm_year = calendarViewYear - 1900;
  firstDay.tm_mon = calendarViewMonth;
  firstDay.tm_mday = 1;
  firstDay.tm_hour = 12;
  mktime(&firstDay);
  const int firstWeekday = firstDay.tm_wday;
  const int dayCount = daysInCalendarMonth(calendarViewYear, calendarViewMonth + 1);
  struct tm now;
  bool haveToday = getCurrentLocalTime(now);
  String today = haveToday ? calendarDateString(now.tm_year + 1900, now.tm_mon + 1, now.tm_mday) : "";

  for (int day = 1; day <= dayCount; day++) {
    int position = firstWeekday + day - 1;
    int row = position / 7;
    int column = position % 7;
    int cellX = gridLeft + column * cellWidth + 2;
    int cellY = gridTop + row * cellHeight;
    int centerX = gridLeft + column * cellWidth + cellWidth / 2;
    String date = calendarDateString(calendarViewYear, calendarViewMonth + 1, day);
    bool selected = day == selectedCalendarDay;
    bool isToday = date == today;
    uint16_t numberColor = isToday ? calendarEventColor : calendarDayColor;
    if (selected) display->drawRoundRect(cellX, cellY, cellWidth - 4, 27, 5, accentColor);
    drawCalendarTextCentered(String(day), centerX, cellY + 14, calendarDayFontSize, numberColor);
    if (countEventsOnDate(date)) display->fillCircle(centerX + 19, cellY + 8, 2, calendarEventColor);
    if (countHolidaysOnDate(date)) display->fillCircle(centerX - 19, cellY + 8, 2, COLOR_YELLOW);
  }

  String selectedDate = calendarDateString(calendarViewYear, calendarViewMonth + 1, selectedCalendarDay);
  String eventTitle = firstEventOnDate(selectedDate);
  String holidayTitle = firstHolidayOnDate(selectedDate);
  String detail = holidayTitle.isEmpty() ? (eventTitle.isEmpty() ? "SEM EVENTOS NESTE DIA" : eventTitle) : "FERIADO: " + holidayTitle;
  uint8_t eventCount = countEventsOnDate(selectedDate);
  if (eventCount > 1) detail += " +" + String(eventCount - 1);
  if (detail.length() > 38) detail = detail.substring(0, 35) + "...";
  display->drawLine(18, 286, display->width() - 18, 286, COLOR_PANEL);
  drawCalendarTextCentered(String(selectedCalendarDay) + "/" + String(calendarViewMonth + 1) + ": " + detail, display->width() / 2, 303, 12, holidayTitle.isEmpty() ? (eventTitle.isEmpty() ? COLOR_MUTED : calendarEventColor) : COLOR_YELLOW);
}

void drawNotificationsPage() {
  drawDetailHeader("AVISOS DE HOJE");
  struct tm now;
  if (!getCurrentLocalTime(now)) {
    drawTextCentered("AGUARDANDO HORA", display->width() / 2, 112, 14, COLOR_MUTED);
    return;
  }
  String today = calendarDateString(now.tm_year + 1900, now.tm_mon + 1, now.tm_mday);
  calendarNotificationScreenDate = today;
  drawTextCentered(String(now.tm_mday) + "/" + String(now.tm_mon + 1) + "/" + String(now.tm_year + 1900), display->width() / 2, 74, 13, COLOR_MUTED);
  uint8_t eventCount = countEventsOnDate(today);
  uint8_t holidayCount = countHolidaysOnDate(today);
  if (!eventCount && !holidayCount) {
    drawTextCentered("NENHUM AVISO PARA HOJE", display->width() / 2, 140, 14, COLOR_MUTED);
  } else {
    uint8_t row = 0;
    for (uint8_t i = 0; i < publicHolidayCount; i++) {
      if (publicHolidays[i].date != today || row >= 7) continue;
      int y = 102 + row * 23;
      drawTextAt("FERIADO", 20, y, 12, COLOR_YELLOW);
      String title = publicHolidays[i].name;
      if (title.length() > 26) title = title.substring(0, 23) + "...";
      drawTextAt(title, 88, y, 1, COLOR_WHITE);
      row++;
    }
    for (uint8_t i = 0; i < calendarEventCount; i++) {
      if (calendarEvents[i].date != today) continue;
      if (row >= 7) break;
      int y = 102 + row * 23;
      drawNotificationIcon(27, y + 7, weatherColor);
      String title = calendarEvents[i].title;
      if (title.length() > 38) title = title.substring(0, 35) + "...";
      drawTextAt(title, 48, y, 1, COLOR_WHITE);
      row++;
    }
    if (eventCount > 7) drawTextAt("+" + String(eventCount - 7) + " outros avisos", 48, 102 + 7 * 23, 1, COLOR_MUTED);
  }
  String times = pushNotificationTimes.isEmpty() ? "DESATIVADOS" : pushNotificationTimes;
  drawTextCentered("HORARIOS: " + times, display->width() / 2, 294, 12, pushNotificationsEnabled ? weatherColor : COLOR_MUTED);
}

void drawAlarmDescriptionOverlay() {
  if (!alarmActive) return;
  const int boxX = 24;
  const int boxY = display->height() - 82;
  const int boxWidth = display->width() - 48;
  const int boxHeight = 58;
  display->fillRoundRect(boxX, boxY, boxWidth, boxHeight, 12, COLOR_BG);
  display->drawRoundRect(boxX, boxY, boxWidth, boxHeight, 12, infoColor);
  String firstLine = activeAlarmDescription;
  String secondLine;
  const uint16_t textSize = 18;
  if (firstLine.length() > 34) {
    int splitAt = firstLine.lastIndexOf(' ', 34);
    if (splitAt < 16) splitAt = 34;
    secondLine = firstLine.substring(splitAt + (firstLine.charAt(splitAt) == ' ' ? 1 : 0));
    firstLine = firstLine.substring(0, splitAt);
    if (secondLine.length() > 36) secondLine = secondLine.substring(0, 33) + "...";
  }
  if (secondLine.isEmpty()) drawTextCentered(firstLine, display->width() / 2, boxY + boxHeight / 2, textSize, clockColor);
  else {
    drawTextCentered(firstLine, display->width() / 2, boxY + 17, textSize, clockColor);
    drawTextCentered(secondLine, display->width() / 2, boxY + 39, textSize, clockColor);
  }
}

enum AlarmGlyph : uint8_t { GLYPH_BACK, GLYPH_MINUS, GLYPH_PLUS, GLYPH_PLAY, GLYPH_PAUSE, GLYPH_RESET, GLYPH_STOP, GLYPH_DELETE, GLYPH_ALARM, GLYPH_STOPWATCH, GLYPH_TIMER };

void drawAlarmGlyph(AlarmGlyph glyph, int x, int y, uint16_t color, int size = 14) {
  const int half = size / 2;
  switch (glyph) {
    case GLYPH_BACK:
      display->drawLine(x - half / 3, y, x + half, y, color);
      display->drawLine(x - half / 3, y - 2, x + half - 2, y - 2, color);
      display->drawLine(x - half / 3, y + 2, x + half - 2, y + 2, color);
      display->fillTriangle(x - half, y, x, y - half, x, y + half, color);
      break;
    case GLYPH_MINUS:
      display->drawLine(x - half, y, x + half, y, color);
      display->drawLine(x - half, y + 1, x + half, y + 1, color);
      break;
    case GLYPH_PLUS:
      display->drawLine(x - half, y, x + half, y, color);
      display->drawLine(x, y - half, x, y + half, color);
      break;
    case GLYPH_PLAY:
      display->fillTriangle(x - half + 1, y - half, x - half + 1, y + half, x + half, y, color);
      break;
    case GLYPH_PAUSE:
      display->fillRoundRect(x - half, y - half, max(3, size / 3), size, 2, color);
      display->fillRoundRect(x + 2, y - half, max(3, size / 3), size, 2, color);
      break;
    case GLYPH_RESET:
      display->drawCircle(x, y, half - 1, color);
      display->drawLine(x, y, x, y - half + 3, color);
      display->drawLine(x, y, x + half - 3, y + 2, color);
      display->fillTriangle(x - half, y - half + 2, x - half + 5, y - half + 2, x - half + 1, y - half + 7, color);
      break;
    case GLYPH_STOP:
      display->fillRoundRect(x - half + 1, y - half + 1, size - 2, size - 2, 2, color);
      break;
    case GLYPH_DELETE:
      display->drawRoundRect(x - half + 2, y - half + 1, size - 4, size - 2, 2, color);
      display->drawLine(x - half, y - half - 2, x + half, y - half - 2, color);
      display->drawLine(x - 3, y - half - 4, x + 3, y - half - 4, color);
      display->drawLine(x - 2, y - half + 4, x - 2, y + half - 2, color);
      display->drawLine(x + 2, y - half + 4, x + 2, y + half - 2, color);
      break;
    case GLYPH_ALARM:
      display->drawCircle(x, y, half - 2, color);
      display->drawLine(x, y, x, y - half / 2, color);
      display->drawLine(x, y, x + half / 2, y + 2, color);
      display->drawLine(x - half + 2, y - half + 4, x - half / 2, y - half, color);
      display->drawLine(x + half - 2, y - half + 4, x + half / 2, y - half, color);
      display->drawLine(x - half / 2, y + half - 1, x - half / 2 - 2, y + half + 2, color);
      display->drawLine(x + half / 2, y + half - 1, x + half / 2 + 2, y + half + 2, color);
      break;
    case GLYPH_STOPWATCH:
      display->drawCircle(x, y + 2, half - 2, color);
      display->drawLine(x, y - half + 3, x, y - half - 2, color);
      display->drawLine(x - 4, y - half - 2, x + 4, y - half - 2, color);
      display->drawLine(x, y + 2, x + half / 2, y - half / 3, color);
      break;
    case GLYPH_TIMER:
      display->drawLine(x - half / 2, y - half, x + half / 2, y - half, color);
      display->drawLine(x - half / 2, y + half, x + half / 2, y + half, color);
      display->drawLine(x - half / 2, y - half, x + half / 2, y + half, color);
      display->drawLine(x + half / 2, y - half, x - half / 2, y + half, color);
      display->drawLine(x - half / 2, y, x + half / 2, y, color);
      break;
  }
}

void drawAlarmButton(int x, int y, AlarmGlyph glyph, uint16_t color = 0) {
  if (!color) color = alarmIconColor;
  display->drawCircle(x, y, toolIconSize + 2, color);
  drawAlarmGlyph(glyph, x, y, color, toolIconSize);
}

void drawUnitAdjuster(int centerX, int y, const char* unit) {
  drawTextCentered(unit, centerX, y - 25, 12, toolNumberColor);
  drawAlarmButton(centerX - 28, y, GLYPH_MINUS);
  drawAlarmButton(centerX + 28, y, GLYPH_PLUS);
}

void drawToolActions(int y) {
  drawAlarmButton(150, y, GLYPH_PAUSE);
  drawAlarmButton(240, y, GLYPH_PLAY);
  drawAlarmButton(330, y, GLYPH_RESET);
}

void drawAlarmToolsPage() {
  drawDetailHeader("");
  const int centerX = display->width() / 2;
  if (activePage == 6) {
    const AlarmGlyph icons[] = {GLYPH_ALARM, GLYPH_STOPWATCH, GLYPH_TIMER};
    const char* labels[] = {"ALARME", "CRONÔMETRO", "TEMPORIZADOR"};
    for (int i = 0; i < 3; i++) {
      int y = 78 + i * 70;
      display->drawRoundRect(24, y, display->width() - 48, 54, 12, COLOR_PANEL);
      drawAlarmGlyph(icons[i], 66, y + 27, alarmIconColor, 20);
      drawTextAt(labels[i], 104, y + 17, 18, infoColor);
      display->drawLine(display->width() - 44, y + 27, display->width() - 34, y + 27, infoColor);
      display->drawLine(display->width() - 40, y + 23, display->width() - 34, y + 27, infoColor);
      display->drawLine(display->width() - 40, y + 31, display->width() - 34, y + 27, infoColor);
    }
  } else if (activePage == 7) {
    uint8_t shown = 0;
    int start = 0;
    while (start < alarmScheduleTimes.length() && shown < 5) {
      int end = alarmScheduleTimes.indexOf(',', start);
      if (end < 0) end = alarmScheduleTimes.length();
      String row = alarmScheduleTimes.substring(start, end);
      int rowY = 42 + shown * 27;
      drawTextAt(row, 28, rowY, min(toolNumberSize, (uint8_t)28), toolNumberColor);
      drawAlarmButton(display->width() - 28, rowY + 8, GLYPH_DELETE);
      shown++;
      start = end + 1;
    }
    char timeText[6]; snprintf(timeText, sizeof(timeText), "%02d:%02d", quickAlarmHour, quickAlarmMinute);
    drawTextCentered(timeText, centerX, 228, min(toolNumberSize, (uint8_t)36), toolNumberColor);
    drawAlarmButton(112, 228, GLYPH_MINUS); drawAlarmButton(168, 228, GLYPH_PLUS);
    drawAlarmButton(312, 228, GLYPH_MINUS); drawAlarmButton(368, 228, GLYPH_PLUS);
    drawAlarmButton(centerX, 282, quickAlarmSet ? GLYPH_STOP : GLYPH_PLAY);
  } else if (activePage == 8) {
    unsigned long elapsed = stopwatchElapsedMs + (stopwatchRunning ? millis() - stopwatchStartedMs : 0);
    uint32_t totalSeconds = elapsed / 1000UL;
    char value[16]; snprintf(value, sizeof(value), "%02lu:%02lu:%02lu", totalSeconds / 3600UL, (totalSeconds / 60UL) % 60UL, totalSeconds % 60UL);
    drawTextCentered(value, centerX, 112, toolNumberSize, toolNumberColor);
    drawUnitAdjuster(100, 190, "H"); drawUnitAdjuster(240, 190, "M"); drawUnitAdjuster(380, 190, "S");
    drawToolActions(270);
  } else if (activePage == 9) {
    unsigned long remaining = timerRunning ? (timerRemainingMs > millis() - timerStartedMs ? timerRemainingMs - (millis() - timerStartedMs) : 0) : timerRemainingMs;
    uint32_t totalSeconds = remaining / 1000UL;
    char value[16]; snprintf(value, sizeof(value), "%02lu:%02lu:%02lu", totalSeconds / 3600UL, (totalSeconds / 60UL) % 60UL, totalSeconds % 60UL);
    drawTextCentered(value, centerX, 104, toolNumberSize, toolNumberColor);
    drawUnitAdjuster(100, 188, "H"); drawUnitAdjuster(240, 188, "M"); drawUnitAdjuster(380, 188, "S");
    drawToolActions(270);
  }
}

void drawPage() {
  display->fillScreen(COLOR_BG);
  if (activePage == 0) drawHomeScreen();
  if (activePage == 1) drawWifiPage();
  if (activePage == 10) drawSavedWifiPage();
  if (activePage == 2) drawWeatherPage();
  if (activePage == 3) drawInfoPage();
  if (activePage == 4) drawCalendarPage();
  if (activePage == 5) drawNotificationsPage();
  if (activePage >= 6 && activePage <= 9) drawAlarmToolsPage();
  drawAlarmDescriptionOverlay();
  display->flush();
}

bool readTouch(int& x, int& y) {
  const uint8_t command[8] = {0xB5, 0xAB, 0xA5, 0x5A, 0, 0, 0, 8};
  uint8_t response[8];
  Wire.beginTransmission(TOUCH_ADDRESS);
  Wire.write(command, sizeof(command));
  if (Wire.endTransmission() != 0 || Wire.requestFrom(TOUCH_ADDRESS, (uint8_t)sizeof(response)) != sizeof(response)) return false;
  for (uint8_t index = 0; index < sizeof(response); index++) response[index] = Wire.read();
  if (response[1] == 0 || response[1] > 4) return false;
  int rawX = ((response[2] & 0x0F) << 8) | response[3];
  int rawY = ((response[4] & 0x0F) << 8) | response[5];
  // O display está em rotation(1): raw X/Y são trocados e o eixo X bruto
  // precisa ser invertido para coincidir com as coordenadas da tela.
  x = constrain(rawY, 0, display->width() - 1);
  y = constrain(DISPLAY_WIDTH - 1 - rawX, 0, display->height() - 1);
  return x >= 0 && x < display->width() && y >= 0 && y < display->height();
}

void handleTouch() {
  int x;
  int y;
  bool pressed = readTouch(x, y);

  if (pressed) {
    if (!touchIsDown) {
      touchStartX = x;
      touchStartY = y;
    }
    touchLastX = x;
    touchLastY = y;
    touchReleaseReads = 0;
    touchIsDown = true;
    return;
  }

  if (!touchIsDown) return;
  if (++touchReleaseReads < 6) return;
  touchIsDown = false;

  if (alarmActive) {
    alarmActive = false;
    alarmInvertPhase = false;
    displayPanel->invertDisplay(false);
    drawPage();
    return;
  }

  int horizontalDistance = touchLastX - touchStartX;
  int verticalDistance = abs(touchLastY - touchStartY);
  int previousPage = activePage;
  if (abs(horizontalDistance) < 35 && verticalDistance < 35) {
    if (activePage == 0) {
      if (touchStartY >= display->height() - 78) {
        if (touchStartX < 70) activePage = 2;
        else if (touchStartX >= 70 && touchStartX < 138) activePage = 2;
        else if (touchStartX >= 138 && touchStartX < 206) {
          beginCalendarAtToday();
          activePage = 4;
        } else if (touchStartX >= 206 && touchStartX < 274) {
          activePage = 5;
        } else if (touchStartX >= 274 && touchStartX < 342) {
          activePage = 6;
        } else if (touchStartX >= 342 && touchStartX < 410) activePage = 1;
        else if (touchStartX >= 410) activePage = 3;
      } else if (touchStartY >= 176 && touchStartY <= 222 && touchStartX >= 70 && touchStartX < display->width() - 70) {
        beginCalendarAtToday();
        activePage = 4;
      }
    } else if (activePage == 6) {
      if (touchStartX < 64 && touchStartY < 58) activePage = 0;
      else if (touchStartY >= 72 && touchStartY < 138) activePage = 7;
      else if (touchStartY >= 142 && touchStartY < 208) activePage = 8;
      else if (touchStartY >= 212 && touchStartY < 278) activePage = 9;
    } else if (activePage == 1) {
      if (touchStartX < 64 && touchStartY < 58) activePage = 0;
      else if (touchStartY >= 264) activePage = 10;
    } else if (activePage == 10) {
      if (touchStartX < 64 && touchStartY < 58) activePage = 1;
      else if (touchStartX >= display->width() - 64 && touchStartY >= 54) {
        int rowOffset = touchStartY - 54;
        int index = rowOffset / 45;
        if (rowOffset % 45 < 38 && index >= 0 && index < savedWifiNetworkCount) {
          String removedSsid = savedWifiNetworks[index].ssid;
          if (removeSavedWifiNetwork(index)) Serial.printf("Rede Wi-Fi removida: %s\n", removedSsid.c_str());
        }
      }
    } else if (activePage == 2) {
      if (touchStartX >= display->width() - 66 && touchStartY <= 58) manualWeatherUpdateRequested = true;
      else if (touchStartX < 64 && touchStartY < 58) activePage = 0;
    } else if (activePage == 7) {
      if (touchStartX < 64 && touchStartY < 58) activePage = 6;
      else if (touchStartX >= display->width() - 56 && touchStartY >= 38 && touchStartY < 178) {
        uint8_t alarmIndex = (touchStartY - 38) / 27;
        if (removeConfiguredAlarm(alarmIndex)) Serial.println("Lista de alarmes sincronizada e salva.");
      } else if (touchStartY >= 208 && touchStartY < 250) {
        if (touchStartX >= 90 && touchStartX < 140) quickAlarmHour = (quickAlarmHour + 23) % 24;
        else if (touchStartX >= 140 && touchStartX < 190) quickAlarmHour = (quickAlarmHour + 1) % 24;
        else if (touchStartX >= 290 && touchStartX < 340) quickAlarmMinute = (quickAlarmMinute + 55) % 60;
        else if (touchStartX >= 340 && touchStartX < 390) quickAlarmMinute = (quickAlarmMinute + 5) % 60;
        if (quickAlarmSet) {
          struct tm now;
          if (getCurrentLocalTime(now)) {
            quickAlarmDate = calendarDateString(now.tm_year + 1900, now.tm_mon + 1, now.tm_mday);
            if (quickAlarmHour * 60 + quickAlarmMinute <= now.tm_hour * 60 + now.tm_min) {
              time_t tomorrow = mktime(&now) + 86400;
              struct tm nextDay; localtime_r(&tomorrow, &nextDay);
              quickAlarmDate = calendarDateString(nextDay.tm_year + 1900, nextDay.tm_mon + 1, nextDay.tm_mday);
            }
            saveDeviceSettings();
          }
        }
      } else if (touchStartY >= 258 && touchStartX >= display->width() / 2 - 52 && touchStartX <= display->width() / 2 + 52) {
        quickAlarmSet = !quickAlarmSet;
        struct tm now;
        if (quickAlarmSet && getCurrentLocalTime(now)) {
          quickAlarmDate = calendarDateString(now.tm_year + 1900, now.tm_mon + 1, now.tm_mday);
          if (quickAlarmHour * 60 + quickAlarmMinute <= now.tm_hour * 60 + now.tm_min) {
            time_t tomorrow = mktime(&now) + 86400;
            struct tm nextDay; localtime_r(&tomorrow, &nextDay);
            quickAlarmDate = calendarDateString(nextDay.tm_year + 1900, nextDay.tm_mon + 1, nextDay.tm_mday);
          }
        } else if (quickAlarmSet) quickAlarmSet = false;
        if (!quickAlarmSet) quickAlarmDate = "";
        saveDeviceSettings();
      }
    } else if (activePage == 8) {
      if (touchStartX < 64 && touchStartY < 58) activePage = 6;
      else if (touchStartY >= 158 && touchStartY <= 224 && ((touchStartX >= 52 && touchStartX <= 148) || (touchStartX >= 192 && touchStartX <= 288) || (touchStartX >= 332 && touchStartX <= 428))) {
        const uint32_t steps[] = {3600000UL, 60000UL, 1000UL};
        const int centers[] = {100, 240, 380};
        int unit = touchStartX < 170 ? 0 : touchStartX < 310 ? 1 : 2;
        unsigned long elapsed = stopwatchElapsedMs + (stopwatchRunning ? millis() - stopwatchStartedMs : 0);
        unsigned long delta = steps[unit];
        bool add = touchStartX >= centers[unit];
        elapsed = add ? min(elapsed + delta, 359999000UL) : (elapsed > delta ? elapsed - delta : 0UL);
        stopwatchElapsedMs = elapsed;
        if (stopwatchRunning) stopwatchStartedMs = millis();
      } else if (touchStartY >= 238 && touchStartY <= 302 && touchStartX >= 100 && touchStartX < 200) {
        if (stopwatchRunning) { stopwatchElapsedMs += millis() - stopwatchStartedMs; stopwatchRunning = false; }
      } else if (touchStartY >= 238 && touchStartY <= 302 && touchStartX >= 200 && touchStartX < 280) {
        if (!stopwatchRunning) { stopwatchStartedMs = millis(); stopwatchRunning = true; }
      } else if (touchStartY >= 238 && touchStartY <= 302 && touchStartX >= 280 && touchStartX < 380) {
        stopwatchRunning = false; stopwatchElapsedMs = 0;
      }
    } else if (activePage == 9) {
      if (touchStartX < 64 && touchStartY < 58) activePage = 6;
      else if (touchStartY >= 158 && touchStartY <= 224 && ((touchStartX >= 52 && touchStartX <= 148) || (touchStartX >= 192 && touchStartX <= 288) || (touchStartX >= 332 && touchStartX <= 428))) {
        const int32_t steps[] = {3600, 60, 1};
        const int centers[] = {100, 240, 380};
        int unit = touchStartX < 170 ? 0 : touchStartX < 310 ? 1 : 2;
        bool add = touchStartX >= centers[unit];
        unsigned long remaining = timerRunning ? (timerRemainingMs > millis() - timerStartedMs ? timerRemainingMs - (millis() - timerStartedMs) : 0UL) : timerRemainingMs;
        int64_t adjusted = (int64_t)(remaining / 1000UL) + (add ? steps[unit] : -steps[unit]);
        adjusted = constrain(adjusted, 0, 359999);
        timerRemainingMs = (unsigned long)adjusted * 1000UL;
        timerSetSeconds = max((uint32_t)1, (uint32_t)adjusted);
        if (timerRunning) timerStartedMs = millis();
        saveDeviceSettings();
      } else if (touchStartY >= 238 && touchStartY <= 302 && touchStartX >= 100 && touchStartX < 200) {
        if (timerRunning) { timerRemainingMs = timerRemainingMs > millis() - timerStartedMs ? timerRemainingMs - (millis() - timerStartedMs) : 0; timerRunning = false; }
      } else if (touchStartY >= 238 && touchStartY <= 302 && touchStartX >= 200 && touchStartX < 280) {
        if (!timerRunning && timerRemainingMs > 0) { timerStartedMs = millis(); timerRunning = true; }
      } else if (touchStartY >= 238 && touchStartY <= 302 && touchStartX >= 280 && touchStartX < 380) {
        timerRunning = false; timerRemainingMs = (unsigned long)timerSetSeconds * 1000UL;
      }
    } else if (activePage == 4) {
      if (touchStartX < 52 && touchStartY < 54) {
        activePage = 0;
      } else if (touchStartY >= 55 && touchStartY <= 94 && touchStartX >= display->width() - 125 && touchStartX < display->width() - 62) {
        calendarViewMonth--;
        if (calendarViewMonth < 0) { calendarViewMonth = 11; calendarViewYear--; }
        selectedCalendarDay = min(selectedCalendarDay, daysInCalendarMonth(calendarViewYear, calendarViewMonth + 1));
      } else if (touchStartY >= 55 && touchStartY <= 94 && touchStartX >= display->width() - 62) {
        calendarViewMonth++;
        if (calendarViewMonth > 11) { calendarViewMonth = 0; calendarViewYear++; }
        selectedCalendarDay = min(selectedCalendarDay, daysInCalendarMonth(calendarViewYear, calendarViewMonth + 1));
      } else if (touchStartY >= 100 && touchStartY < 280 && touchStartX >= 12 && touchStartX < display->width() - 12) {
        const int gridLeft = 12;
        const int cellWidth = (display->width() - 24) / 7;
        const int cellHeight = 30;
        struct tm firstDay = {};
        firstDay.tm_year = calendarViewYear - 1900;
        firstDay.tm_mon = calendarViewMonth;
        firstDay.tm_mday = 1;
        firstDay.tm_hour = 12;
        mktime(&firstDay);
        int column = (touchStartX - gridLeft) / cellWidth;
        int row = (touchStartY - 100) / cellHeight;
        int day = row * 7 + column - firstDay.tm_wday + 1;
        if (day >= 1 && day <= daysInCalendarMonth(calendarViewYear, calendarViewMonth + 1)) selectedCalendarDay = day;
      }
    } else if (touchStartX < 64 && touchStartY < 58) {
      activePage = 0;
    }
  } else if (activePage != 0 && horizontalDistance > 85 && verticalDistance < 70) {
    activePage = activePage == 10 ? 1 : 0;
  }

  if (activePage != previousPage || activePage == 4 || activePage == 5 || activePage == 10 || (activePage >= 6 && activePage <= 9)) drawPage();
}

void setup() {
  Serial.begin(115200);
  setenv("TZ", "BRT3", 1);
  tzset();
  pinMode(BACKLIGHT_PIN, OUTPUT);
  digitalWrite(BACKLIGHT_PIN, HIGH);
  if (!display->begin(40000000)) {
    Serial.println("Falha ao iniciar o display AXS15231B.");
    while (true) delay(1000);
  }
  display->setRotation(1);
  Wire.begin(TOUCH_SDA_PIN, TOUCH_SCL_PIN);
  Wire.setClock(400000);
  display->fillScreen(COLOR_BG);
  loadDeviceSettings();
  loadSavedWifiNetworks();
  loadCalendarEvents();
  startBLEConfiguration();
  lastWeatherUpdate = millis() - WEATHER_INTERVAL_MS;
  connectToKnownNetworks();
  fontRenderer.setUseRenderTask(false);
  fontRenderer.setDrawer(*display);
  FT_Error fontError = fontFamily == 0
    ? fontRenderer.loadFont(ArialRegularTTF, ArialRegularTTFSize)
    : fontRenderer.loadFont(NotoSans_Bold, sizeof(NotoSans_Bold));
  if (fontError != 0) {
    Serial.printf("Falha ao carregar a fonte Arial via OpenFontRender: 0x%02X\n", fontError);
  } else {
    fontRendererReady = true;
    Serial.println("Fonte Arial anti-aliased carregada via OpenFontRender.");
  }
  drawPage();
}

void loop() {
  static unsigned long lastToolRedrawMs = 0;
  handleTouch();
  processUsbWeatherBridge();
  applyBLESettings();
  processConfiguredAlarm();
  if (timerRunning && timerRemainingMs <= millis() - timerStartedMs) {
    timerRunning = false;
    timerRemainingMs = 0;
    alarmActive = true;
    activeAlarmDescription = "TEMPORIZADOR";
    lastAlarmBlinkMs = millis();
    alarmInvertPhase = false;
    drawPage();
  }
  processCalendarPushNotifications();
  serviceWifiConnection();
  if (WiFi.status() == WL_CONNECTED) { updateFirmwareUploadDate(); updatePublicHolidays(); }
  if ((activePage == 8 || activePage == 9) && millis() - lastToolRedrawMs >= 200) {
    lastToolRedrawMs = millis();
    drawPage();
  }

  if (activePage == 3 && bleClientConnected != lastBLEInfoState && millis() - lastBLEInfoRefreshMs >= 300) {
    lastBLEInfoState = bleClientConnected;
    lastBLEInfoRefreshMs = millis();
    drawPage();
  }

  if (manualWeatherUpdateRequested || (!usbWeatherRequestPending && millis() - lastWeatherUpdate >= WEATHER_INTERVAL_MS)) {
    manualWeatherUpdateRequested = false;
    updateWeather();
    if (activePage == 0 || activePage == 2) drawPage();
  }
  if (activePage == 0) {
    struct tm now;
    if (getCurrentLocalTime(now)) {
      if (now.tm_min != lastClockMinute) {
        drawPage();
      } else if (millis() - lastFramePaintMs >= 100) {
        bool darkenThisCycle = (now.tm_min % 2) == 0;
        uint16_t frameTrailColor = darkenThisCycle ? dimAccentColor : accentColor;
        float frameProgress = getMinuteProgress(now);
        drawFrameTrailRange(frameTrailColor, lastFrameProgress, frameProgress);
        lastFrameProgress = frameProgress;
        display->flush();
        lastFramePaintMs = millis();
      }
    } else if (millis() - lastFramePaintMs >= 100) {
      float frameProgress = getMinuteProgress(now);
      if (frameProgress < lastFrameProgress) {
        drawPage();
      } else {
        drawFrameTrailRange(accentColor, lastFrameProgress, frameProgress);
        lastFrameProgress = frameProgress;
      }
      display->flush();
      lastFramePaintMs = millis();
    }
  }
  if (activePage == 5) {
    struct tm now;
    if (getCurrentLocalTime(now)) {
      String today = calendarDateString(now.tm_year + 1900, now.tm_mon + 1, now.tm_mday);
      if (today != calendarNotificationScreenDate) drawPage();
    }
  }
  if (alarmActive && millis() - lastAlarmBlinkMs >= 500) {
    alarmInvertPhase = !alarmInvertPhase;
    displayPanel->invertDisplay(alarmInvertPhase);
    lastAlarmBlinkMs = millis();
  }
  delay(20);
}
