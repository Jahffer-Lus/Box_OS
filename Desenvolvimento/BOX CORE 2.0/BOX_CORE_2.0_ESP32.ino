/*
  BOX CORE 2.0 — ESP32
  Display: ST7735 1.8" (160x128 landscape)
  BES 1.0 Arduino Uno via UART2
  Cube size calibration: 80
*/

#include <SPI.h>
#include <WiFi.h>
#include <Adafruit_GFX.h>
#include <Adafruit_ST7735.h>

#define TFT_CS   15
#define TFT_DC    4
#define TFT_RST   2
#define TFT_MOSI  5
#define TFT_SCLK 18

#define BES_RX 16   // ESP32 receives from Uno TX (through divider)
#define BES_TX 17   // ESP32 sends to Uno RX

Adafruit_ST7735 tft(TFT_CS, TFT_DC, TFT_RST);

HardwareSerial BES(2);

const char* apps[] = {
  "BOX FILES", "NOTIFICACOES", "BOX THEMES",
  "GAME CENTER", "SYSTEM INFO", "BOX STORE", "CONTROL CENTER"
};
const uint8_t APP_COUNT = sizeof(apps) / sizeof(apps[0]);

int selected = 0;
bool inApp = false;
bool besOnline = false;
int joyX = 512, joyY = 512, joySW = 1;
unsigned long lastRequest = 0;
unsigned long lastMove = 0;
unsigned long lastButtonChange = 0;
bool buttonStable = HIGH;
bool buttonPreviousStable = HIGH;
bool buttonReadingPrevious = HIGH;
const unsigned long moveDelay = 190;
const unsigned long debounceMs = 35;

uint16_t cyan = ST7735_CYAN;
uint16_t dark = 0x0841;
uint16_t tileColor = 0x18C3;

void setup() {
  Serial.begin(115200);
  BES.begin(9600, SERIAL_8N1, BES_RX, BES_TX);

  SPI.begin(TFT_SCLK, -1, TFT_MOSI, TFT_CS);
  tft.initR(INITR_BLACKTAB);
  tft.setRotation(1); // landscape
  tft.fillScreen(ST7735_BLACK);

  drawBoot();
  drawMenu();
}

void loop() {
  readBES();

  unsigned long now = millis();
  if (now - lastRequest >= 120) {
    lastRequest = now;
    BES.println("JOYSTICK");
  }

  updateButton();
  if (!inApp) handleMenuJoystick();
  else handleAppJoystick();
}

// ---------- BES serial ----------
void readBES() {
  while (BES.available()) {
    String line = BES.readStringUntil('\n');
    line.trim();
    if (line.indexOf("ONLINE") >= 0 || line.indexOf("PONG") >= 0) {
      besOnline = true;
    }
    int ix = line.indexOf("X:");
    int iy = line.indexOf("Y:");
    int isw = line.indexOf("SW:");
    if (ix >= 0 && iy >= 0 && isw >= 0) {
      joyX = line.substring(ix + 2, iy).toInt();
      joyY = line.substring(iy + 2, isw).toInt();
      joySW = line.substring(isw + 3).toInt();
      besOnline = true;
    }
  }
}

// ---------- Boot animation ----------
void drawBoot() {
  tft.fillScreen(ST7735_BLACK);
  tft.setTextColor(cyan);
  tft.setTextSize(1);
  tft.setCursor(45, 5);
  tft.print("BOX CORE 2.0");

  // Cube size calibration: 80 (half-width = 40 pixels)
  const float cubeSize = 80.0;
  float half = cubeSize / 2.0;
  const int cx = 80, cy = 65;
  float angle = 0;

  for (int frame = 0; frame < 42; frame++) {
    tft.fillRect(20, 20, 120, 100, ST7735_BLACK);
    drawRotatingCube(cx, cy, half, angle);
    angle += 0.12;
    delay(35);
  }
  tft.fillScreen(ST7735_BLACK);
  tft.setTextColor(ST7735_WHITE);
  tft.setCursor(42, 57);
  tft.print("Starting BOX...");
  delay(500);
}

void drawRotatingCube(int cx, int cy, float half, float angle) {
  float vertices[8][3] = {
    {-1,-1,-1},{1,-1,-1},{1,1,-1},{-1,1,-1},
    {-1,-1,1},{1,-1,1},{1,1,1},{-1,1,1}
  };
  int projectedX[8], projectedY[8];
  float ca = cos(angle), sa = sin(angle);
  float cb = cos(angle * 0.72), sb = sin(angle * 0.72);

  for (int i=0; i<8; i++) {
    float x = vertices[i][0] * half;
    float y = vertices[i][1] * half;
    float z = vertices[i][2] * half;
    float rx = x * ca - z * sa;
    float rz = x * sa + z * ca;
    float ry = y * cb - rz * sb;
    rz = y * sb + rz * cb;
    float perspective = 150.0 / (150.0 + rz);
    projectedX[i] = cx + (int)(rx * perspective);
    projectedY[i] = cy + (int)(ry * perspective);
  }

  const uint8_t edges[12][2] = {
    {0,1},{1,2},{2,3},{3,0},{4,5},{5,6},{6,7},{7,4},
    {0,4},{1,5},{2,6},{3,7}
  };
  for (int e=0; e<12; e++) {
    tft.drawLine(projectedX[edges[e][0]], projectedY[edges[e][0]],
                  projectedX[edges[e][1]], projectedY[edges[e][1]], cyan);
  }
}

// ---------- Main menu ----------
void drawMenu() {
  tft.fillScreen(ST7735_BLACK);
  tft.fillRect(0, 0, 160, 18, dark);
  tft.setTextColor(cyan);
  tft.setTextSize(1);
  tft.setCursor(4, 5);
  tft.print("BOX OS 2.0");
  tft.setTextColor(ST7735_WHITE);
  tft.setCursor(116, 5);
  tft.print(besOnline ? "BES OK" : "BES ..");

  for (int i=0; i<APP_COUNT; i++) drawTile(i);
}

void drawTile(int index) {
  int col = index % 4;
  int row = index / 4;
  int x = 3 + col * 39;
  int y = 24 + row * 50;
  int w = 36, h = 44;
  uint16_t outline = (index == selected) ? cyan : 0x4208;
  tft.fillRoundRect(x, y, w, h, 5, tileColor);
  tft.drawRoundRect(x, y, w, h, 5, outline);

  drawAppIcon(index, x + 18, y + 12, (index == selected) ? cyan : ST7735_WHITE);
  tft.setTextSize(1);
  tft.setTextColor(ST7735_WHITE);
  // short labels fit in each tile
  const char* labels[] = {"FILES","NOTICE","THEMES","GAMES","INFO","STORE","CONTROL"};
  int tw = strlen(labels[index]) * 6;
  tft.setCursor(x + (w - tw)/2, y + 28);
  tft.print(labels[index]);
}

void drawAppIcon(int index, int cx, int cy, uint16_t color) {
  switch(index) {
    case 0: // folder
      tft.drawRoundRect(cx-8,cy-5,16,12,2,color);
      tft.drawLine(cx-7,cy-7,cx-1,cy-7,color);
      break;
    case 1: // bell/notification
      tft.drawCircle(cx,cy-1,5,color);
      tft.drawLine(cx-5,cy+4,cx+5,cy+4,color);
      tft.drawPixel(cx,cy+6,color);
      break;
    case 2: // theme palette
      tft.drawCircle(cx,cy,7,color);
      tft.fillCircle(cx-3,cy-2,2,color);
      tft.fillCircle(cx+3,cy-2,2,color);
      tft.fillCircle(cx-3,cy+3,2,color);
      break;
    case 3: // game controller
      tft.drawRoundRect(cx-8,cy-4,16,9,3,color);
      tft.drawLine(cx-5,cy,cx+1,cy,color);
      tft.drawLine(cx-2,cy-3,cx-2,cy+3,color);
      tft.drawPixel(cx+4,cy-1,color);
      tft.drawPixel(cx+6,cy+2,color);
      break;
    case 4: // info
      tft.drawCircle(cx,cy,7,color);
      tft.setTextColor(color);
      tft.setCursor(cx-2,cy-4);
      tft.print("i");
      break;
    case 5: // store
      tft.drawRect(cx-6,cy-4,12,10,color);
      tft.drawLine(cx-4,cy-6,cx+4,cy-6,color);
      tft.drawLine(cx-4,cy-6,cx-4,cy-3,color);
      tft.drawLine(cx+4,cy-6,cx+4,cy-3,color);
      break;
    case 6: // gear simplified
      tft.drawCircle(cx,cy,5,color);
      tft.drawCircle(cx,cy,2,color);
      for(int a=0;a<8;a++){
        float ang=a*0.785398;
        tft.drawLine(cx+cos(ang)*5,cy+sin(ang)*5,
                     cx+cos(ang)*8,cy+sin(ang)*8,color);
      }
      break;
  }
}

// ---------- Joystick navigation ----------
void handleMenuJoystick() {
  unsigned long now = millis();
  if (now - lastMove < moveDelay) return;

  // Use only the stronger axis; center dead-zone prevents drift.
  int dx = joyX - 512;
  int dy = joyY - 512;
  if (abs(dx) < 220 && abs(dy) < 220) return;

  int old = selected;
  if (abs(dx) > abs(dy)) {
    if (dx < -220) selected = (selected / 4) * 4 + max(0, (selected % 4) - 1);
    else selected = (selected / 4) * 4 + min(3, (selected % 4) + 1);
  } else {
    if (dy < -220) selected = max(0, selected - 4);
    else selected = min((int)APP_COUNT - 1, selected + 4);
  }
  selected = constrain(selected, 0, (int)APP_COUNT - 1);
  if (old != selected) {
    lastMove = now;
    drawMenu();
  } else {
    lastMove = now; // avoid repeatedly processing a held direction
  }
}

void updateButton() {
  bool reading = (joySW == LOW);
  unsigned long now = millis();
  if (reading != buttonReadingPrevious) {
    buttonReadingPrevious = reading;
    lastButtonChange = now;
  }
  if (now - lastButtonChange >= debounceMs && reading != buttonStable) {
    buttonStable = reading;
    if (buttonStable && !inApp) {
      inApp = true;
      drawAppScreen(selected);
    }
  }
}

void handleAppJoystick() {
  // Return to menu with a button press handled below.
  static bool releaseSeen = false;
  if (joySW == HIGH) releaseSeen = true;
  if (joySW == LOW && releaseSeen) {
    // Button edge is already debounced by updateButton; use a short cooldown.
    if (millis() - lastButtonChange < 80) {
      inApp = false;
      drawMenu();
      releaseSeen = false;
    }
  }
}

// ---------- Application placeholder screens ----------
void drawAppScreen(int app) {
  tft.fillScreen(ST7735_BLACK);
  tft.fillRect(0,0,160,18,dark);
  tft.setTextColor(cyan);
  tft.setTextSize(1);
  tft.setCursor(4,5);
  tft.print(apps[app]);
  tft.drawFastHLine(4,22,152,cyan);
  tft.setTextColor(ST7735_WHITE);
  tft.setCursor(12,48);
  tft.print("Modulo selecionado:");
  tft.setCursor(12,62);
  tft.print(apps[app]);
  tft.setTextColor(ST7735_YELLOW);
  tft.setCursor(12,104);
  tft.print("BES: ");
  tft.print(besOnline ? "CONECTADO" : "AGUARDANDO");
  tft.setTextColor(ST7735_WHITE);
  tft.setCursor(12,118);
  tft.print("Pressione SW p/ voltar");
}
