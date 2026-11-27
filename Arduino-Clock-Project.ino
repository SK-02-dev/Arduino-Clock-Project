#define PINK_LIGHT 0xFE7D
#define PINK_HOT   0xF81F
#define PINK_DARK  0x8010

#define USE_EDUROAM 1
#define WIFI_USER "-------"
#define WIFI_SSID "your-network"
#define WIFI_PASS "-------"

#include "WiFi.h"
#include "time.h"
#include <TFT_eSPI.h>

TFT_eSPI tft = TFT_eSPI();

#if USE_EDUROAM
#include "esp_eap_client.h"
const char* ssid = "eduroam";
const char* user = WIFI_USER;
#else
const char* ssid = WIFI_SSID;
#endif

const char* pass = WIFI_PASS;

const char* ntpServer = "pool.ntp.org";
const long  gmtOffset_sec = 0;
const int   daylightOffset_sec = 3600;



int currentPage = 0;  // 0 = analogue, 1 = digital

void drawAnaloguePage(struct tm timeinfo);
void drawDigitalPage(struct tm timeinfo);

// dump some details of the WiFi connection (if any) to the serial line



void print_wifi_info ()
{
  if (WiFi.status() == WL_CONNECTED)
  {
    Serial.print("Connected to WiFi network: ");
    Serial.println(WiFi.SSID());
    Serial.print("IP address: ");
    Serial.println(WiFi.localIP());
    Serial.print("Gateway address: ");
    Serial.println(WiFi.gatewayIP());
    Serial.print("Subnet mask: ");
    Serial.println(WiFi.subnetMask());
    Serial.print("MAC address: ");
    Serial.println(WiFi.macAddress());
  }
  else
  {
    Serial.println("WiFi not connected");
    Serial.print("MAC address: ");
    Serial.println(WiFi.macAddress());
  }
}

void wifi_connect ( float timeout = 15 )
{
  unsigned long deadline;

  WiFi.disconnect(true);
  WiFi.mode(WIFI_STA);

#if USE_EDUROAM
  Serial.printf("Connecting to eduroam as user %s\n", user);
  esp_eap_client_set_identity((uint8_t *)user, strlen(user));
  esp_eap_client_set_username((uint8_t *)user, strlen(user));
  esp_eap_client_set_password((uint8_t *)pass, strlen(pass));
  esp_wifi_sta_enterprise_enable();
  WiFi.begin(ssid);
#else
  Serial.printf("Connecting to %s\n", ssid);
  WiFi.begin(ssid, pass);
#endif
  
  deadline = millis() + (unsigned long)(timeout * 1000);

  while ((WiFi.status() != WL_CONNECTED) && (millis() < deadline))
  {
    delay(500);
    Serial.print(".");
  }

  Serial.println("");

  print_wifi_info();

}

void setup()
{
  Serial.begin(115200);
  wifi_connect ();

  configTime(gmtOffset_sec, daylightOffset_sec, ntpServer);
  printLocalTime();

  tft.init();
  tft.setRotation(1);
  tft.fillScreen(TFT_BLACK);
  tft.setTextColor(TFT_WHITE);
  tft.setTextSize(4);
  
  drawClockFace();
  
  pinMode(0, INPUT_PULLUP);

}
//
void loop()
{
  static bool lastButtonState = HIGH;
  static bool pageChanged = true;

  bool buttonState = digitalRead(0);

  // Switch pages when the button is pressed
  if (lastButtonState == HIGH && buttonState == LOW)
  {
    currentPage = 1 - currentPage;
    pageChanged = true;
    delay(200);  // simple button debounce
  }

  lastButtonState = buttonState;

  struct tm timeinfo;

  if (!getLocalTime(&timeinfo))
  {
    delay(100);
    return;
  }

  // Clear the display only when switching pages
  if (pageChanged)
  {
    tft.fillScreen(TFT_BLACK);
    pageChanged = false;
  }

  if (currentPage == 0)
  {
    printLocalTime();  // your existing analogue clock function
  }
  else
  {
    drawDigitalPage(timeinfo);
  }

  delay(200);
}

void printLocalTime(){
  struct tm timeinfo;
  if(!getLocalTime(&timeinfo)){
    Serial.println("Failed to obtain time");
    return;
  }
  Serial.println(&timeinfo, "%A, %B %d %Y %H:%M:%S");

  //tft.fillScreen(TFT_BLACK);
  //tft.setCursor(20, 50);
  //tft.println(&timeinfo, "%H:%M:%S");

  drawClockHands(timeinfo);

  Serial.print("Day of week: ");
  Serial.println(&timeinfo, "%A");
  Serial.print("Month: ");
  Serial.println(&timeinfo, "%B");
  Serial.print("Day of Month: ");
  Serial.println(&timeinfo, "%d");
  Serial.print("Year: ");
  Serial.println(&timeinfo, "%Y");
  Serial.print("Hour: ");
  Serial.println(&timeinfo, "%H");
  //Serial.print("Hour (12 hour format): ");
  //Serial.println(&timeinfo, "%I");
  Serial.print("Minute: ");
  Serial.println(&timeinfo, "%M");
  Serial.print("Second: ");
  Serial.println(&timeinfo, "%S");

  //Serial.println("Time variables");
  char timeHour[3];
  strftime(timeHour,3, "%H", &timeinfo);
  //Serial.println(timeHour);
  char timeWeekDay[10];
  strftime(timeWeekDay,10, "%A", &timeinfo);
  //Serial.println(timeWeekDay);
  Serial.println();

  tft.fillRect(0, 105, 240, 30, TFT_BLACK);

  tft.setTextColor(PINK_LIGHT, TFT_BLACK);
  tft.setTextSize(1);

  char dateText[40];
  strftime(dateText, sizeof(dateText), "%A, %d %b %Y", &timeinfo);

  tft.drawCentreString(dateText, 120, 115, 2);
}

void drawClockFace()
{
  int cx = 120;
  int cy = 52;
  int radius = 51;

  // Outer and inner rings
  tft.fillCircle(cx, cy, radius - 1, TFT_BLACK);
  tft.drawCircle(cx, cy, radius, PINK_HOT);
  tft.drawCircle(cx, cy, radius - 3, PINK_DARK);

  // Draw the 12 hour markers
  for (int i = 0; i < 12; i++)
  {
    float angle = i * 30.0 * PI / 180.0;

    int outerR = radius - 5;
    int innerR = (i % 3 == 0) ? radius - 13 : radius - 9;

    int x1 = cx + sin(angle) * innerR;
    int y1 = cy - cos(angle) * innerR;

    int x2 = cx + sin(angle) * outerR;
    int y2 = cy - cos(angle) * outerR;

    uint16_t colour =
      (i % 3 == 0) ? PINK_LIGHT : PINK_HOT;

    tft.drawLine(x1, y1, x2, y2, colour);
  }

  tft.setTextSize(1);
  tft.setTextColor(TFT_PINK, TFT_BLACK);

  int numberRadius = radius - 17;

  for (int i = 1; i <= 12; i++) 
  {
    float angle = i * 30.0 * PI / 180.0;

    int numberX = cx + sin(angle) * numberRadius;
    int numberY = cy - cos(angle) * numberRadius;

    char numberText[3];
    sprintf(numberText, "%d", i);

    tft.drawCentreString(numberText, numberX, numberY - 4, 2);
  }
  // Centre dot
  tft.fillCircle(cx, cy, 3, PINK_HOT);
}

void drawClockHands(struct tm timeinfo)
{
  int cx = 120;
  int cy = 57;

  // Work out each hand's angle
  float secondAngle =
    timeinfo.tm_sec * 6.0 * PI / 180.0;

  float minuteAngle =
    (timeinfo.tm_min + timeinfo.tm_sec / 60.0)
    * 6.0 * PI / 180.0;

  float hourAngle =
    ((timeinfo.tm_hour % 12) + timeinfo.tm_min / 60.0)
    * 30.0 * PI / 180.0;

  // Hand lengths
  int hourLength = 20;
  int minuteLength = 30;
  int secondLength = 35;

  // Erase the previous hands by restoring the face
  // underneath them, then redraw the hands.
  drawClockFace();

  // Hour hand
  tft.drawLine(
    cx, cy,
    cx + sin(hourAngle) * hourLength,
    cy - cos(hourAngle) * hourLength,
    PINK_LIGHT
  );

  // Minute hand
  tft.drawLine(
    cx, cy,
    cx + sin(minuteAngle) * minuteLength,
    cy - cos(minuteAngle) * minuteLength,
    PINK_HOT
  );

  // Second hand
  tft.drawLine(
    cx, cy,
    cx + sin(secondAngle) * secondLength,
    cy - cos(secondAngle) * secondLength,
    TFT_MAGENTA
  );

  // Centre dot on top of the hands
  tft.fillCircle(cx, cy, 3, PINK_LIGHT);
}

void drawDigitalPage(struct tm timeinfo)
{
  // Digital time
  tft.fillRect(0, 25, 240, 40, TFT_BLACK);

  tft.setTextColor(PINK_HOT, TFT_BLACK);

  char timeText[12];
  strftime(timeText, sizeof(timeText), "%H:%M:%S", &timeinfo);

  tft.drawCentreString(timeText, 120, 34, 4);

  // Day of the week
  tft.fillRect(0, 65, 240, 18, TFT_BLACK);

  tft.setTextColor(PINK_LIGHT, TFT_BLACK);

  char dayText[15];
  strftime(dayText, sizeof(dayText), "%A", &timeinfo);

  tft.drawCentreString(dayText, 120, 67, 2);

  // Full date
  tft.fillRect(0, 84, 240, 18, TFT_BLACK);

  char dateText[25];
  strftime(dateText, sizeof(dateText), "%d %B %Y", &timeinfo);

  tft.drawCentreString(dateText, 120, 86, 2);

  // Footer
  tft.fillRect(0, 110, 240, 20, TFT_BLACK);

  tft.setTextColor(PINK_DARK, TFT_BLACK);
}

