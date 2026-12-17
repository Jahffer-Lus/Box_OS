/*
 BOX OS 2.0 — TECLADO 4x4 + Wi-Fi + QWERTY
 ESP32 WROOM32 + ST7735 1.8" (160x128 landscape)
 Menu grafico com icones coloridos, cubo de inicializacao, BOX FILES, THEMES e BROWSER
 Wi-Fi setup: CONTROL CENTER > WI-FI
*/

#include <SPI.h>
#include <WiFi.h>
#include <Adafruit_GFX.h>
#include <Adafruit_ST7735.h>
#include <Keypad.h>
#include <FS.h>
#include <LittleFS.h>
#include <Preferences.h>
#include <HTTPClient.h>
#include <WiFiClientSecure.h>
#include <ArduinoJson.h> // Instale a biblioteca ArduinoJson pelo Gerenciador de Bibliotecas

// ==========================================
// BOX YOUTUBE - COLOQUE SUA API KEY AQUI
// ==========================================
const char* YOUTUBE_API_KEY = "COLOQUE_SUA_API_KEY_AQUI";
// ==========================================


// PINAGEM ATUAL — ESP32 + TFT ST7735 + TECLADO 4x4
#define TFT_CS   26
#define TFT_DC   14
#define TFT_RST  27
#define TFT_MOSI 12
#define TFT_SCLK 13

Adafruit_ST7735 tft(TFT_CS, TFT_DC, TFT_RST);

// Teclado 4x4 conforme a ligacao confirmada:
// Linhas: R1=21, R2=19, R3=18, R4=5
// Colunas: C1=25, C2=33, C3=32, C4=22
// S1=voltar, S2=direita, S5=cima, S6=confirmar,
// S7=baixo, S10=esquerda.
const byte LINHAS_TECLADO=4, COLUNAS_TECLADO=4;
char mapaTeclas[LINHAS_TECLADO][COLUNAS_TECLADO]={
  {'1','2','3','4'},
  {'5','6','7','8'},
  {'9','A','B','C'},
  {'D','E','F','G'}
};
byte pinosLinhas[LINHAS_TECLADO]={21,19,18,5};
byte pinosColunas[COLUNAS_TECLADO]={25,33,32,22};
Keypad teclado=Keypad(makeKeymap(mapaTeclas),pinosLinhas,pinosColunas,LINHAS_TECLADO,COLUNAS_TECLADO);

const char* apps[] = {"BOX FILES","NOTIFICACOES","BOX THEMES","GAME CENTER","SYSTEM INFO","BOX STORE","CONTROL CENTER","BOX BROWSER"};
const char* labels[] = {"FILES","NOTICE","THEMES","GAMES","INFO","STORE","CONTROL","WEB"};
const uint8_t APP_COUNT = 8;

enum Screen { MENU, APP, WIFI_MENU, ACCOUNT_MENU, ACCOUNT_EMAIL, ACCOUNT_PASSWORD, WIFI_SCAN, WIFI_SAVED, KEYBOARD, WIFI_STATUS,
              FILES_MENU, FILE_LIST, FILE_VIEW, FILE_ACTIONS, FILE_CONFIRM_DELETE, FILE_KEYBOARD, THEMES, STORE,
              STORE_CATALOG, STORE_GAME_ACTIONS, STORE_GAME_INFO, STORE_INSTALLED, STORE_UPDATES,
              GAME_CENTER, BROWSER_HOME, BROWSER_KEYBOARD, BROWSER_PAGE, YOUTUBE_RESULTS, YOUTUBE_DETAILS };
Screen screen = MENU;
int selected=0, appSelected=0;

// BOX STORE: catalogo local e estado dos jogos salvo na NVS.
const uint8_t GAME_COUNT=4;
const char* gameNames[GAME_COUNT]={"SNAKE","PONG","RUN","SPACE INVADERS"};
const char* gameDescriptions[GAME_COUNT]={
  "Jogo da cobrinha. Desvie das paredes e colete pontos.",
  "Duelo de raquetes: rebata a bola e marque pontos.",
  "Corrida infinita: desvie dos obstaculos.",
  "Arcade espacial: defenda-se dos invasores."
};
const uint8_t gameLatestVersion[GAME_COUNT]={2,2,1,1};
int storeGameIndex=0, storeActionSelected=0;
uint8_t storeReturnMode=0; // 0 catalogo, 1 instalados, 2 atualizacoes, 3 game center
int storeListIds[GAME_COUNT], storeListCount=0;

// Paleta global: cada tema altera fundo, paineis, cartoes, selecao e textos.
uint16_t cyan=ST7735_CYAN, dark=0x0841, tileColor=0x18C3;
uint16_t uiBg=ST7735_BLACK, uiText=ST7735_WHITE;
uint16_t uiPanel=0x2104, uiSelectFill=0x39E7, uiBorder=0x4208;
String networks[18];
int networkCount=0, networkSelected=0;
String chosenSSID="", password="";
String accountEmail="";
String accountPassword="";
String accountSessionToken="";
Preferences accountPrefs;
bool accountPasswordUpper=false;
bool showPassword=false, wifiConnecting=false;
bool autoReconnectEnabled=true;
unsigned long lastAutoReconnectAttempt=0;
const unsigned long autoReconnectInterval=20000;
String savedWifiSSIDs[5];
int savedWifiCount=0, savedWifiSelected=0;
int keyboardIndex=0, keyboardPage=0;

// BOX FILES: usa LittleFS quando disponivel e NVS como alternativa na flash interna.
const uint8_t MAX_FILES = 12;
String fileNames[MAX_FILES];
size_t fileSizes[MAX_FILES];
int fileCount=0, currentFileIndex=0, fileActionSelected=0;
bool fsReady=false;
bool nvsFilesReady=false; // armazenamento alternativo na NVS da flash
String fileName="", lastFileMessage="";
uint8_t fileKeyboardMode=0; // 0 criar, 1 renomear

// BOX THEMES: o tema escolhido e salvo na memoria permanente.
Preferences boxPrefs;
uint8_t themeIndex=0;

// BOX BROWSER: mini navegador textual (sem renderizacao de imagens/CSS/JS).
String browserAddress="https://example.com";
String browserPageText="Digite um endereco e selecione IR.";
int browserScroll=0;
int browserHomeSelected=0;
// BOX YOUTUBE SEARCH: guarda ate cinco resultados da pesquisa atual.
String youtubeQuery="";
String youtubeTitles[5], youtubeChannels[5], youtubeIds[5];
int youtubeCount=0, youtubeSelected=0;

// QWERTY keyboard arranged as screen-sized selectable grid.
// Pages: letters / numbers-symbols. Bottom row includes utility actions.
const char* keyRowsLetters[] = {"QWERTYUIOP","ASDFGHJKL","ZXCVBNM"};
const char* keyRowsNumbers[] = {"1234567890","!@#$%^&*()","-_.:/+{"};
const int rowLengths[] = {10,9,7};

void drawBoot();
void drawRotatingCube(int cx,int cy,float half,float angle,uint16_t color);
void drawMenu();
void drawTile(int index);
void drawAppIcon(int index,int cx,int cy,uint16_t color);
void handleNavigation(int dir);
void handleKeypad();
void handleSerialKeyboard();
void processSerialCommand(String command);
void appendSerialText(String value);
void handleBack();
void drawAppScreen(int app);
void drawWifiMenu();
void drawAccountMenu();
void drawAccountEmailKeyboard();
void drawAccountPasswordKeyboard();
void scanWifi();
void drawSavedWifiList();
void loadSavedWifiList();
void saveWifiCredentials(const String& ssid, const String& pass);
void drawNetworkList();
void drawKeyboard();
void drawWifiStatus(const String& msg);
void handleSelect();
void handleKeyboardSelect();
void loginBoxAccount();
void connectWiFi();
void startSavedWiFiOnBoot();
void serviceAutoReconnect();
void drawStatusBar(const char* title);
void applyTheme(uint8_t index);
void drawFilesMenu();
void refreshFileList();
void drawFileList();
void drawFileView();
void drawFileActions();
void drawFileDeleteConfirm();
void renameCurrentFile();
void deleteCurrentFile();
void drawFileKeyboard();
void redrawCurrentKeyboard();
void navigateKeyboard(int dir);
void createNewFile();
void drawThemesScreen();
void drawStoreScreen();
void drawStoreGameList(uint8_t mode);
void drawStoreGameActions();
void drawStoreGameInfo();
void drawGameCenter();
bool gameIsInstalled(int id);
uint8_t gameInstalledVersion(int id);
void setGameInstalled(int id,bool installed,uint8_t version);
void drawBrowserHome();
void drawBrowserKeyboard();
void loadBrowserPage(bool searchMode);
void drawBrowserPage();
void searchYouTube();
void drawYouTubeResults();
void drawYouTubeDetails();
String htmlToText(String html);
String urlEncode(String text);

void setup(){
  Serial.begin(115200);
  SPI.begin(TFT_SCLK,-1,TFT_MOSI,TFT_CS);
  tft.initR(INITR_BLACKTAB);
  tft.setRotation(1);
  tft.fillScreen(uiBg);
  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true);
  WiFi.disconnect(true);

  // NVS e a memoria flash nao-volatil usada tambem para guardar o tema.
  // O BOX FILES pode usar essa mesma memoria como alternativa ao LittleFS.
  nvsFilesReady=boxPrefs.begin("boxcore", false);
  accountPrefs.begin("boxacct", false);
  accountSessionToken=accountPrefs.getString("token", "");
  themeIndex=nvsFilesReady?boxPrefs.getUChar("theme", 0):0;
  if(themeIndex>3) themeIndex=0;
  applyTheme(themeIndex);

  // Primeiro tenta montar LittleFS. Se a particao nao existir, o BOX FILES
  // continua funcionando com NVS para guardar a lista de arquivos simples.
  fsReady=LittleFS.begin(true);
  if(fsReady) Serial.println("BOX FILES: LittleFS OK");
  else if(nvsFilesReady) Serial.println("BOX FILES: LittleFS indisponivel; usando NVS");
  else Serial.println("BOX FILES: LittleFS e NVS indisponiveis");

  drawBoot();
  drawMenu();
  startSavedWiFiOnBoot();
}

void loop(){
  serviceAutoReconnect();
  handleKeypad();
  handleSerialKeyboard();
}

void handleKeypad(){
  char tecla=teclado.getKey();
  if(!tecla)return;

  // Mapeamento dos botoes fisicos da matriz 4x4:
  // S1='1' VOLTAR | S2='2' DIREITA | S5='5' CIMA
  // S6='6' CONFIRMAR | S7='7' BAIXO | S10='A' ESQUERDA
  switch(tecla){
    case '1': handleBack(); break;             // S1 - VOLTAR
    case '2': handleNavigation(1); break;      // S2 - DIREITA
    case '5': handleNavigation(-2); break;     // S5 - CIMA
    case '6': handleSelect(); break;           // S6 - CONFIRMAR
    case '7': handleNavigation(2); break;      // S7 - BAIXO
    case 'A': handleNavigation(-1); break;     // S10 - ESQUERDA
    default: break; // Demais botoes reservados para futuras funcoes.
  }
}

// BOX SERIAL KEYBOARD: comandos recebidos pelo USB/Serial.
// Protocolo: BOXKEY:UP|DOWN|LEFT|RIGHT|ENTER|BACK e BOXTEXT:<texto>
String boxSerialBuffer="";

void handleSerialKeyboard(){
  while(Serial.available()>0){
    char c=(char)Serial.read();
    if(c=='\\r') continue;
    if(c=='\\n'){
      if(boxSerialBuffer.length()>0) processSerialCommand(boxSerialBuffer);
      boxSerialBuffer="";
    }else if(boxSerialBuffer.length()<220){
      boxSerialBuffer+=c;
    }else{
      boxSerialBuffer="";
    }
  }
}

void processSerialCommand(String command){
  if(command.startsWith("BOXKEY:")){
    String key=command.substring(7);
    key.trim();
    if(key=="UP") handleNavigation(-2);
    else if(key=="DOWN") handleNavigation(2);
    else if(key=="LEFT") handleNavigation(-1);
    else if(key=="RIGHT") handleNavigation(1);
    else if(key=="ENTER") handleSelect();
    else if(key=="BACK") handleBack();
    else if(key=="BACKSPACE"){
      if(screen==ACCOUNT_EMAIL && accountEmail.length()){accountEmail.remove(accountEmail.length()-1);drawAccountEmailKeyboard();}
      else if(screen==ACCOUNT_PASSWORD && accountPassword.length()){accountPassword.remove(accountPassword.length()-1);drawAccountPasswordKeyboard();}
      else if(screen==BROWSER_KEYBOARD && browserAddress.length()){browserAddress.remove(browserAddress.length()-1);drawBrowserKeyboard();}
      else if(screen==FILE_KEYBOARD && fileName.length()){fileName.remove(fileName.length()-1);drawFileKeyboard();}
      else if(screen==KEYBOARD && password.length()){password.remove(password.length()-1);drawKeyboard();}
    }
    return;
  }
  if(command.startsWith("BOXTEXT:")){
    appendSerialText(command.substring(8));
  }
}

void appendSerialText(String value){
  bool changed=false;
  for(unsigned int i=0;i<value.length();i++){
    char c=value[i];
    if(c<32 || c>126) continue;
    switch(screen){
      case ACCOUNT_EMAIL:
        if(accountEmail.length()<63){accountEmail+=c;changed=true;}
        break;
      case ACCOUNT_PASSWORD:
        if(accountPassword.length()<128){accountPassword+=c;changed=true;}
        break;
      case BROWSER_KEYBOARD:
        if(browserAddress.length()<80){browserAddress+=c;changed=true;}
        break;
      case FILE_KEYBOARD:
        if(fileName.length()<12 && (isalnum((unsigned char)c)||c=='_'||c=='-'||c==' ')){
          fileName+=c;changed=true;
        }
        break;
      case KEYBOARD:
        if(password.length()<63){password+=c;changed=true;}
        break;
      default:
        break;
    }
  }
  if(!changed) return;
  switch(screen){
    case ACCOUNT_EMAIL: drawAccountEmailKeyboard(); break;
    case ACCOUNT_PASSWORD: drawAccountPasswordKeyboard(); break;
    case BROWSER_KEYBOARD: drawBrowserKeyboard(); break;
    case FILE_KEYBOARD: drawFileKeyboard(); break;
    case KEYBOARD: drawKeyboard(); break;
    default: break;
  }
}

void drawBoot(){
  // Limpa a tela uma unica vez. Durante a animacao, apenas as arestas do cubo
  // anterior sao apagadas; o restante da interface nao pisca nem e redesenhado.
  tft.fillScreen(uiBg);
  tft.fillRect(0,0,160,18,dark);
  tft.setTextColor(cyan);tft.setTextSize(1);tft.setCursor(45,5);tft.print("BOX CORE 2.0");

  const float cubeSize=58.0, half=cubeSize/2.0;
  int cx=80,cy=65;
  float angle=0.0, previousAngle=0.0;
  for(int f=0;f<42;f++){
    if(f>0) drawRotatingCube(cx,cy,half,previousAngle,uiBg);
    drawRotatingCube(cx,cy,half,angle,cyan);
    previousAngle=angle;
    angle+=0.12;
    delay(35);
  }
  // Apaga somente as ultimas linhas do cubo e atualiza a pequena area central.
  drawRotatingCube(cx,cy,half,previousAngle,uiBg);
  tft.fillRoundRect(25,52,110,25,5,uiPanel);
  tft.drawRoundRect(25,52,110,25,5,cyan);
  tft.setTextColor(uiText);tft.setTextSize(1);tft.setCursor(42,61);
  tft.print("Starting BOX...");
  delay(450);
}

void drawRotatingCube(int cx,int cy,float half,float angle,uint16_t color){
  float v[8][3]={{-1,-1,-1},{1,-1,-1},{1,1,-1},{-1,1,-1},{-1,-1,1},{1,-1,1},{1,1,1},{-1,1,1}};
  int px[8],py[8];float ca=cos(angle),sa=sin(angle),cb=cos(angle*.72),sb=sin(angle*.72);
  for(int i=0;i<8;i++){
    float x=v[i][0]*half,y=v[i][1]*half,z=v[i][2]*half;
    float rx=x*ca-z*sa,rz=x*sa+z*ca,ry=y*cb-rz*sb;
    rz=y*sb+rz*cb;float p=150.0/(150.0+rz);
    px[i]=cx+(int)(rx*p);py[i]=cy+(int)(ry*p);
  }
  const uint8_t e[12][2]={{0,1},{1,2},{2,3},{3,0},{4,5},{5,6},{6,7},{7,4},{0,4},{1,5},{2,6},{3,7}};
  for(int i=0;i<12;i++)tft.drawLine(px[e[i][0]],py[e[i][0]],px[e[i][1]],py[e[i][1]],color);
}

void drawMenu(){
  screen=MENU;
  selected=constrain(selected,0,(int)APP_COUNT-1);
  tft.fillScreen(uiBg);
  tft.fillRect(0,0,160,18,dark);
  tft.setTextSize(1);
  tft.setTextColor(cyan);
  tft.setCursor(4,5);
  tft.print("BOX OS 2.0");
  tft.setTextColor(uiText);
  tft.setCursor(116,5);
  tft.print(WiFi.status()==WL_CONNECTED?"WIFI OK":"BOX");
  for(int i=0;i<APP_COUNT;i++) drawTile(i);
  // Pequeno indicador da posicao atual.
  tft.setTextColor(cyan,uiBg);
  tft.setCursor(72,119);
  tft.print(selected+1);tft.print("/8");
}

void drawTile(int i){
  // Grade grafica 4x2 para a TFT 160x128.
  int col=i%4, row=i/4;
  int x=3+col*39, y=23+row*48, w=36, h=44;
  const uint16_t iconColors[8]={0x07FF,0xFD20,0xF81F,0x07E0,0xFFE0,0xF800,0x5DDF,0x45FF};
  uint16_t accent=iconColors[i];
  tft.fillRoundRect(x,y,w,h,5,uiPanel);
  tft.drawRoundRect(x,y,w,h,5,(i==selected)?cyan:uiBorder);
  if(i==selected){
    tft.drawRoundRect(x+2,y+2,w-4,h-4,4,cyan);
  }
  drawAppIcon(i,x+18,y+13,accent);
  tft.setTextSize(1);
  tft.setTextColor((i==selected)?cyan:uiText,uiPanel);
  int tw=strlen(labels[i])*6;
  tft.setCursor(x+(w-tw)/2,y+31);
  tft.print(labels[i]);
}

void drawAppIcon(int i,int cx,int cy,uint16_t c){
  // Icones bitmap desenhados no estilo de emojis para a TFT ST7735.
  // A fonte Adafruit_GFX nao renderiza emojis Unicode diretamente.
  switch(i){
    case 0: // 📁 BOX FILES
      tft.fillRoundRect(cx-9,cy-5,18,13,3,0xFDC0);
      tft.fillRoundRect(cx-8,cy-8,10,5,2,0xFFE0);
      tft.drawRoundRect(cx-9,cy-5,18,13,3,0xB5A0);
      break;
    case 1: // 🔔 NOTIFICACOES
      tft.fillCircle(cx,cy-1,7,0xFFE0);
      tft.fillRect(cx-6,cy,12,6,0xFFE0);
      tft.fillCircle(cx,cy+7,2,0xFD20);
      tft.drawPixel(cx,cy-9,ST7735_WHITE);
      break;
    case 2: // 🎨 BOX THEMES
      tft.fillCircle(cx,cy,8,0xF81F);
      tft.fillCircle(cx-3,cy-3,2,0xFFE0);
      tft.fillCircle(cx+3,cy-3,2,0x07FF);
      tft.fillCircle(cx-4,cy+3,2,0x07E0);
      tft.fillCircle(cx+3,cy+3,2,0xFD20);
      break;
    case 3: // 🎮 GAME CENTER
      tft.fillRoundRect(cx-10,cy-6,20,13,5,0xF81F);
      tft.drawFastHLine(cx-6,cy,6,ST7735_WHITE);
      tft.drawFastVLine(cx-3,cy-3,6,ST7735_WHITE);
      tft.fillCircle(cx+5,cy-2,2,0xFFE0);
      tft.fillCircle(cx+7,cy+2,2,0x07E0);
      break;
    case 4: // 📊 SYSTEM INFO
      tft.fillRoundRect(cx-9,cy-8,18,16,3,0x07FF);
      tft.fillRect(cx-6,cy+2,3,4,ST7735_WHITE);
      tft.fillRect(cx-1,cy-2,3,8,ST7735_WHITE);
      tft.fillRect(cx+4,cy-6,3,12,ST7735_WHITE);
      break;
    case 5: // 🛒 BOX STORE
      tft.fillRoundRect(cx-8,cy-5,16,13,3,0xFD20);
      tft.drawRoundRect(cx-5,cy-9,10,9,4,ST7735_WHITE);
      tft.fillCircle(cx-4,cy+9,2,0xC618);
      tft.fillCircle(cx+5,cy+9,2,0xC618);
      break;
    case 6: // ⚙️ CONTROL CENTER
      tft.fillCircle(cx,cy,8,0x9CF3);
      for(int k=0;k<8;k++){
        float q=k*0.785398f;
        tft.fillCircle(cx+(int)(cos(q)*8),cy+(int)(sin(q)*8),2,0x9CF3);
      }
      tft.fillCircle(cx,cy,3,uiBg);
      break;
    case 7: // 🌐 BOX BROWSER
      tft.fillCircle(cx,cy,8,0x07FF);
      tft.drawCircle(cx,cy,8,ST7735_WHITE);
      tft.drawFastHLine(cx-7,cy,14,ST7735_WHITE);
      tft.drawEllipse(cx,cy,4,8,ST7735_WHITE);
      tft.drawFastVLine(cx,cy-7,14,ST7735_WHITE);
      break;
  }
}

void drawGameEmoji(int id,int cx,int cy){
  // Miniaturas coloridas no estilo dos emojis 🐍 🏓 🏃 👾.
  switch(id){
    case 0: // 🐍 Snake
      tft.fillCircle(cx-4,cy+3,3,0x07E0);
      tft.fillCircle(cx,cy,3,0x07E0);
      tft.fillCircle(cx+4,cy-3,3,0x07E0);
      tft.fillCircle(cx+7,cy-5,2,0x07E0);
      tft.drawPixel(cx+8,cy-6,ST7735_WHITE);
      break;
    case 1: // 🏓 Pong
      tft.fillCircle(cx-2,cy-1,6,0xFD20);
      tft.drawCircle(cx-2,cy-1,6,ST7735_WHITE);
      tft.drawLine(cx+2,cy+3,cx+8,cy+9,0xC618);
      tft.fillCircle(cx+8,cy-6,2,ST7735_WHITE);
      break;
    case 2: // 🏃 Run
      tft.fillCircle(cx+1,cy-7,3,0xFFE0);
      tft.drawLine(cx,cy-3,cx-3,cy+3,0x07FF);
      tft.drawLine(cx-2,cy, cx+5,cy+2,0x07FF);
      tft.drawLine(cx-3,cy+3,cx-8,cy+8,0x07FF);
      tft.drawLine(cx-2,cy+3,cx+5,cy+8,0x07FF);
      tft.drawLine(cx-2,cy-1,cx-8,cy-3,0x07FF);
      break;
    case 3: // 👾 Space Invaders
      tft.fillRect(cx-7,cy-5,14,10,0xF81F);
      tft.fillRect(cx-10,cy-2,3,5,0xF81F);
      tft.fillRect(cx+7,cy-2,3,5,0xF81F);
      tft.fillRect(cx-5,cy+5,3,3,0xF81F);
      tft.fillRect(cx+3,cy+5,3,3,0xF81F);
      tft.fillRect(cx-4,cy-2,2,2,ST7735_WHITE);
      tft.fillRect(cx+3,cy-2,2,2,ST7735_WHITE);
      break;
  }
}
void drawStatusBar(const char* title){
  tft.fillScreen(uiBg);tft.fillRect(0,0,160,18,dark);
  tft.setTextColor(cyan);tft.setTextSize(1);tft.setCursor(4,5);tft.print(title);
}

// Lista classica: sem cartoes ou caixas arredondadas.
// A opcao selecionada recebe apenas um marcador e texto ciano.
void drawSimpleList(const char* title, const char* items[], int count,
                    int selectedIndex, int firstY=31, int rowGap=20) {
  drawStatusBar(title);
  tft.setTextSize(1);
  for (int i=0; i<count; i++) {
    int y=firstY+i*rowGap;
    if (i==selectedIndex) {
      tft.setTextColor(cyan);
      tft.setCursor(5,y);
      tft.print(">");
      tft.setCursor(16,y);
      tft.print(items[i]);
    } else {
      tft.setTextColor(uiText);
      tft.setCursor(16,y);
      tft.print(items[i]);
    }
  }
}
void drawAppScreen(int app){
  screen=APP;appSelected=app;drawStatusBar(apps[app]);
  tft.drawFastHLine(4,22,152,cyan);tft.setTextColor(uiText);
  tft.setCursor(12,48);tft.print("Modulo selecionado:");
  tft.setCursor(12,62);tft.print(apps[app]);
  tft.setTextColor(cyan);tft.setCursor(12,104);tft.print("ESP32: ATIVO");
  tft.setTextColor(uiText);tft.setCursor(12,118);tft.print("Use * ou D15 p/ voltar");
}


void applyTheme(uint8_t index){
  themeIndex=index;
  switch(index){
    case 0: // CYAN
      cyan=ST7735_CYAN; dark=0x0841; tileColor=0x18C3;
      uiBg=ST7735_BLACK; uiText=ST7735_WHITE; uiPanel=0x2104;
      uiSelectFill=0x39E7; uiBorder=0x4208;
      break;
    case 1: // AMBER
      cyan=0xFD20; dark=0x3100; tileColor=0x6200;
      uiBg=0x1082; uiText=0xFFDF; uiPanel=0x4120;
      uiSelectFill=0x8A20; uiBorder=0x8A00;
      break;
    case 2: // PINK
      cyan=0xF81F; dark=0x3009; tileColor=0x600D;
      uiBg=0x1805; uiText=0xFFE7; uiPanel=0x400A;
      uiSelectFill=0x8011; uiBorder=0x7810;
      break;
    case 3: // MATRIX
      cyan=0x07E0; dark=0x0200; tileColor=0x03A0;
      uiBg=0x0000; uiText=0xBFEF; uiPanel=0x0120;
      uiSelectFill=0x0340; uiBorder=0x03E0;
      break;
    default:
      themeIndex=0; cyan=ST7735_CYAN; dark=0x0841; tileColor=0x18C3;
      uiBg=ST7735_BLACK; uiText=ST7735_WHITE; uiPanel=0x2104;
      uiSelectFill=0x39E7; uiBorder=0x4208;
      break;
  }
}

void drawFilesMenu(){
  screen=FILES_MENU;
  selected=constrain(selected,0,2);
  drawStatusBar("BOX FILES");
  const char* opts[]={"CRIAR NOVO ARQUIVO","MEUS ARQUIVOS","VOLTAR"};
  for(int i=0;i<3;i++){
    int y=29+i*27;
    tft.fillRoundRect(5,y,150,22,4,i==selected?uiSelectFill:uiBg);
    tft.drawRoundRect(5,y,150,22,4,i==selected?cyan:uiBorder);
    tft.setTextColor(i==selected?cyan:uiText);
    tft.setCursor(11,y+7);tft.print(opts[i]);
  }
  tft.setTextColor((fsReady||nvsFilesReady)?ST7735_GREEN:ST7735_RED);
  tft.setCursor(4,116);
  if(fsReady){
    tft.print("FLASH ");tft.print((unsigned long)(LittleFS.usedBytes()/1024));
    tft.print("/");tft.print((unsigned long)(LittleFS.totalBytes()/1024));tft.print(" KB");
  }else if(nvsFilesReady){
    refreshFileList();
    tft.print("FLASH NVS ");tft.print(fileCount);tft.print("/");tft.print(MAX_FILES);
  }else tft.print("MEMORIA INDISPONIVEL");
}

void refreshFileList(){
  fileCount=0;
  if(fsReady){
    File root=LittleFS.open("/");
    if(root && root.isDirectory()){
      File entry=root.openNextFile();
      while(entry && fileCount<MAX_FILES){
        if(!entry.isDirectory()){
          fileNames[fileCount]=String(entry.name());
          fileSizes[fileCount]=entry.size();
          fileCount++;
        }
        entry.close();
        entry=root.openNextFile();
      }
      root.close();
      return;
    }
    if(root) root.close();
    fsReady=false; // se a montagem nao estiver utilizavel, tenta a reserva NVS
  }
  if(nvsFilesReady){
    for(int i=0;i<MAX_FILES;i++){
      String key="file"+String(i);
      String name=boxPrefs.getString(key.c_str(), "");
      if(name.length()>0){
        fileNames[fileCount]=name;
        fileSizes[fileCount]=0;
        fileCount++;
      }
    }
  }
}

void drawFileList(){
  screen=FILE_LIST;
  refreshFileList();
  if(fileCount>0) selected=constrain(selected,0,fileCount-1); else selected=0;
  drawStatusBar("MEUS ARQUIVOS");
  if(!fsReady && !nvsFilesReady){
    tft.setTextColor(ST7735_RED);tft.setCursor(8,48);tft.print("Memoria indisponivel");
  }else if(fileCount==0){
    tft.setTextColor(uiText);tft.setCursor(8,48);tft.print("Nenhum arquivo ainda");
    tft.setCursor(8,64);tft.print("Crie um novo arquivo");
  }else{
    int start=max(0,min(selected-2,fileCount-4));
    for(int i=start;i<min(fileCount,start+4);i++){
      int y=27+(i-start)*19;
      if(i==selected)tft.fillRoundRect(2,y-2,156,17,3,uiSelectFill);
      String name=fileNames[i];
      if(name.startsWith("/"))name=name.substring(1);
      if(name.length()>18)name=name.substring(0,18);
      tft.setTextColor(i==selected?cyan:uiText);
      tft.setCursor(6,y+3);tft.print(name);
      tft.setTextColor(uiText);tft.setCursor(126,y+3);
      tft.print((unsigned int)fileSizes[i]);
    }
  }
  tft.setTextColor(cyan);tft.setCursor(3,118);
  if(lastFileMessage.length()){
    String msg=lastFileMessage;if(msg.length()>25)msg=msg.substring(0,25);tft.print(msg);
  }else tft.print("#: abrir   <- voltar");
}

void drawFileView(){
  screen=FILE_VIEW;
  drawStatusBar("ARQUIVO");
  if(currentFileIndex<0 || currentFileIndex>=fileCount){drawFileList();return;}
  String name=fileNames[currentFileIndex];
  if(name.startsWith("/"))name=name.substring(1);
  tft.setTextColor(cyan);tft.setCursor(4,25);if(name.length()>25)name=name.substring(0,25);tft.print(name);
  tft.setTextColor(cyan);tft.setCursor(4,39);tft.print("Tamanho: ");tft.print((unsigned long)fileSizes[currentFileIndex]);tft.print(" bytes");
  tft.setTextColor(uiText);
  if(fsReady){
    File f=LittleFS.open(fileNames[currentFileIndex],"r");
    if(f){
      if(f.size()==0){tft.setCursor(4,61);tft.print("Arquivo vazio");}
      else{
        int y=58;
        while(f.available() && y<105){
          String line=f.readStringUntil('\n');line.trim();
          if(line.length()>24)line=line.substring(0,24);
          tft.setCursor(4,y);tft.print(line);y+=12;
        }
      }
      f.close();
    }else{tft.setCursor(4,61);tft.print("Nao foi possivel abrir");}
  }else if(nvsFilesReady){
    tft.setCursor(4,61);tft.print("Arquivo vazio");
    tft.setCursor(4,76);tft.print("Salvo na flash NVS");
  }else{
    tft.setCursor(4,61);tft.print("Memoria indisponivel");
  }
  tft.setTextColor(cyan);tft.setCursor(4,118);tft.print("#: OPCOES  <- VOLTAR");
}

void drawFileActions(){
  screen=FILE_ACTIONS;selected=fileActionSelected;
  drawStatusBar("OPCOES DO ARQUIVO");
  const char* opts[]={"EDITAR","RENOMEAR","APAGAR","VOLTAR"};
  for(int i=0;i<4;i++){
    int y=27+i*22;
    tft.fillRoundRect(5,y,150,18,3,i==selected?uiSelectFill:uiPanel);
    tft.drawRoundRect(5,y,150,18,3,i==selected?cyan:uiBorder);
    tft.setTextColor(i==selected?cyan:uiText);
    tft.setCursor(12,y+6);tft.print(opts[i]);
  }
  tft.setTextColor(cyan);tft.setCursor(4,118);tft.print("#: selecionar");
}

void drawFileDeleteConfirm(){
  screen=FILE_CONFIRM_DELETE;
  drawStatusBar("CONFIRMAR EXCLUSAO");
  tft.setTextColor(uiText);tft.setCursor(6,38);tft.print("Apagar este arquivo?");
  String nm=fileNames[currentFileIndex];if(nm.startsWith("/"))nm=nm.substring(1);
  if(nm.length()>24)nm=nm.substring(0,24);
  tft.setTextColor(cyan);tft.setCursor(6,57);tft.print(nm);
  const char* opts[]={"CANCELAR","APAGAR"};
  for(int i=0;i<2;i++){
    int x=5+i*78;
    tft.fillRoundRect(x,86,72,23,3,i==selected?uiSelectFill:uiPanel);
    tft.drawRoundRect(x,86,72,23,3,i==selected?cyan:uiBorder);
    tft.setTextColor(i==selected?cyan:uiText);tft.setCursor(x+7,94);tft.print(opts[i]);
  }
}

void renameCurrentFile(){
  String base=fileName;base.trim();base.toUpperCase();String clean="";
  for(size_t i=0;i<base.length();i++){char c=base[i];if((c>='A'&&c<='Z')||(c>='0'&&c<='9')||c=='_'||c=='-'||c==' ')clean+=c;}
  if(clean.length()==0){lastFileMessage="NOME INVALIDO";fileActionSelected=1;drawFileActions();return;}
  if(clean.length()>12)clean=clean.substring(0,12);
  String oldPath=fileNames[currentFileIndex],newPath="/"+clean+".TXT";
  uint8_t n=1;while(fsReady&&LittleFS.exists(newPath)&&newPath!=oldPath&&n<100)newPath="/"+clean+String(n++)+".TXT";
  bool ok=false;
  if(fsReady)ok=LittleFS.rename(oldPath,newPath);
  else if(nvsFilesReady){
    for(int i=0;i<MAX_FILES;i++){String k="file"+String(i);if(boxPrefs.getString(k.c_str(),"")==oldPath){ok=boxPrefs.putString(k.c_str(),newPath)>0;break;}}
  }
  lastFileMessage=ok?"RENOMEADO":"ERRO AO RENOMEAR";
  refreshFileList();currentFileIndex=constrain(currentFileIndex,0,max(0,fileCount-1));selected=currentFileIndex;drawFileList();
}

void deleteCurrentFile(){
  String path=fileNames[currentFileIndex];bool ok=false;
  if(fsReady)ok=LittleFS.remove(path);
  else if(nvsFilesReady){
    for(int i=0;i<MAX_FILES;i++){String k="file"+String(i);if(boxPrefs.getString(k.c_str(),"")==path){ok=boxPrefs.remove(k.c_str());break;}}
  }
  lastFileMessage=ok?"ARQUIVO APAGADO":"ERRO AO APAGAR";
  refreshFileList();selected=min(currentFileIndex,max(0,fileCount-1));drawFileList();
}


void drawKeyboardScreen(bool fileMode, bool browserMode=false, bool accountMode=false, bool accountPasswordMode=false){
  screen=fileMode?FILE_KEYBOARD:(browserMode?BROWSER_KEYBOARD:(accountPasswordMode?ACCOUNT_PASSWORD:(accountMode?ACCOUNT_EMAIL:KEYBOARD)));
  drawStatusBar(fileMode?(fileKeyboardMode==1?"RENOMEAR ARQUIVO":"NOVO ARQUIVO"):(browserMode?"ENDERECO WEB":(accountPasswordMode?"BOX ACCOUNT / SENHA":(accountMode?"BOX ACCOUNT / EMAIL":"SENHA WI-FI"))));
  tft.setTextColor(uiText);tft.setCursor(3,20);
  String shown=fileMode?fileName:(browserMode?browserAddress:(accountPasswordMode?accountPassword:(accountMode?accountEmail:password)));
  if(accountPasswordMode){shown="";for(size_t i=0;i<accountPassword.length();i++)shown+='*';}
  if(!fileMode && !browserMode && !accountMode && !accountPasswordMode && !showPassword){shown="";for(size_t i=0;i<password.length();i++)shown+='*';}
  if(shown.length()>24)shown=shown.substring(shown.length()-24);
  tft.print(shown);
  const char** rows=(keyboardPage==0)?keyRowsLetters:keyRowsNumbers;
  for(int r=0;r<3;r++){
    int len=rowLengths[r];
    for(int c=0;c<len;c++){
      int idx=0;for(int rr=0;rr<r;rr++)idx+=rowLengths[rr];idx+=c;
      int x=11+c*(140/len),w=(140/len)-1,y=38+r*20;
      bool sel=(keyboardIndex==idx);
      tft.fillRoundRect(x,y,w,17,2,sel?uiSelectFill:uiPanel);
      tft.drawRoundRect(x,y,w,17,2,sel?cyan:uiBorder);
      tft.setTextColor(sel?cyan:uiText);tft.setCursor(x+max(0,(w-6)/2),y+5);tft.print(rows[r][c]);
    }
  }
  const char* wifiActions[]={"123","ESP","APG","OK"};
  const char* fileActions[]={"123","ESP","APG","OK"};
  const char* accountActions[]={"123","Aa","APG","OK"};
  const char** actions=accountPasswordMode?accountActions:(fileMode?fileActions:wifiActions);
  for(int i=0;i<4;i++){
    int x=2+i*39,y=100;bool sel=keyboardIndex==26+i;
    tft.fillRoundRect(x,y,37,22,3,sel?uiSelectFill:uiPanel);
    tft.drawRoundRect(x,y,37,22,3,sel?cyan:uiBorder);
    tft.setTextColor(sel?cyan:uiText);tft.setCursor(x+5,y+8);tft.print(actions[i]);
  }
}

void drawKeyboard(){drawKeyboardScreen(false);}
void drawFileKeyboard(){drawKeyboardScreen(true);}
void drawBrowserKeyboard(){drawKeyboardScreen(false,true);}
void drawAccountEmailKeyboard(){drawKeyboardScreen(false,false,true);}
void drawAccountPasswordKeyboard(){drawKeyboardScreen(false,false,false,true);}
void redrawCurrentKeyboard(){if(screen==FILE_KEYBOARD)drawFileKeyboard();else if(screen==BROWSER_KEYBOARD)drawBrowserKeyboard();else if(screen==ACCOUNT_EMAIL)drawAccountEmailKeyboard();else if(screen==ACCOUNT_PASSWORD)drawAccountPasswordKeyboard();else drawKeyboard();}

void navigateKeyboard(int dir){
  if(keyboardIndex<26){
    int row=(keyboardIndex<10)?0:(keyboardIndex<19)?1:2;
    int col=(row==0)?keyboardIndex:(row==1)?keyboardIndex-10:keyboardIndex-19;
    if(dir==-1)col=max(0,col-1);
    if(dir==1)col=min(rowLengths[row]-1,col+1);
    if(dir==-2){if(row>0){row--;col=min(col,rowLengths[row]-1);}}
    if(dir==2){
      if(row<2){row++;col=min(col,rowLengths[row]-1);}
      else{int action=(col*3+3)/6;keyboardIndex=26+constrain(action,0,3);redrawCurrentKeyboard();return;}
    }
    keyboardIndex=(row==0)?col:(row==1)?10+col:19+col;
  }else{
    int action=keyboardIndex-26;
    if(dir==-1)action=max(0,action-1);
    if(dir==1)action=min(3,action+1);
    if(dir==-2){const int letterCols[]={0,2,4,6};keyboardIndex=19+letterCols[action];redrawCurrentKeyboard();return;}
    if(dir==2){const int letterCols[]={0,2,4,6};keyboardIndex=19+letterCols[action];redrawCurrentKeyboard();return;}
    keyboardIndex=26+action;
  }
  redrawCurrentKeyboard();
}

void createNewFile(){
  if(!fsReady && !nvsFilesReady){lastFileMessage="FLASH INDISPONIVEL";selected=0;drawFilesMenu();return;}
  String base=fileName;base.trim();base.toUpperCase();
  String clean="";
  for(size_t i=0;i<base.length();i++){
    char c=base[i];
    if((c>='A'&&c<='Z')||(c>='0'&&c<='9')||c=='_'||c=='-'||c==' ')clean+=c;
  }
  if(clean.length()==0){fileName="";drawFileKeyboard();return;}
  if(clean.length()>12)clean=clean.substring(0,12);

  String path="/"+clean+".TXT";
  uint8_t suffix=1;
  if(fsReady){
    while(LittleFS.exists(path) && suffix<100){path="/"+clean+String(suffix++)+".TXT";}
    File f=LittleFS.open(path,"w");
    if(!f){lastFileMessage="ERRO AO CRIAR ARQUIVO";selected=0;drawFilesMenu();return;}
    f.close();
  }else{
    // NVS guarda a lista de nomes; e uma alternativa compacta quando a
    // particao LittleFS nao foi incluida no esquema da placa.
    bool duplicate=true;
    while(duplicate && suffix<100){
      duplicate=false;
      for(int i=0;i<MAX_FILES;i++){
        String key="file"+String(i);
        if(boxPrefs.getString(key.c_str(),"")==path){
          duplicate=true;
          path="/"+clean+String(suffix++)+".TXT";
          break;
        }
      }
    }
    int slot=-1;
    for(int i=0;i<MAX_FILES;i++){
      String key="file"+String(i);
      if(boxPrefs.getString(key.c_str(),"").length()==0){slot=i;break;}
    }
    if(slot<0){lastFileMessage="LIMITE DE ARQUIVOS";selected=0;drawFilesMenu();return;}
    String key="file"+String(slot);
    if(boxPrefs.putString(key.c_str(),path)==0){
      lastFileMessage="ERRO AO SALVAR NA FLASH";selected=0;drawFilesMenu();return;
    }
  }
  lastFileMessage="CRIADO: "+path.substring(1);
  refreshFileList();selected=0;
  for(int i=0;i<fileCount;i++)if(fileNames[i]==path){selected=i;break;}
  drawFileList();
}

void drawThemesScreen(){
  // BOX THEMES: lista simples, sem botao VOLTAR.
  // S1 continua sendo o comando fisico para retornar.
  screen=THEMES;
  selected=constrain(selected,0,3);
  const char* names[]={"CYAN","AMBER","PINK","MATRIX"};
  drawSimpleList("BOX THEMES",names,4,selected,31,21);

  // Marca o tema atualmente aplicado sem criar cartao.
  tft.setTextColor(ST7735_GREEN);
  tft.setCursor(104,31+themeIndex*21);
  tft.print("<");
  tft.setTextColor(uiText);
  tft.setCursor(4,119);
  tft.print("S6: APLICAR");
}

bool gameIsInstalled(int id){
  if(id<0||id>=GAME_COUNT||!nvsFilesReady)return false;
  String key="g"+String(id)+"i";
  return boxPrefs.getBool(key.c_str(),false);
}
uint8_t gameInstalledVersion(int id){
  if(id<0||id>=GAME_COUNT||!nvsFilesReady)return 0;
  String key="g"+String(id)+"v";
  return boxPrefs.getUChar(key.c_str(),0);
}
void setGameInstalled(int id,bool installed,uint8_t version){
  if(id<0||id>=GAME_COUNT||!nvsFilesReady)return;
  String ikey="g"+String(id)+"i", vkey="g"+String(id)+"v";
  boxPrefs.putBool(ikey.c_str(),installed);
  if(installed)boxPrefs.putUChar(vkey.c_str(),version);
  else boxPrefs.remove(vkey.c_str());
}
void drawStoreScreen(){
  screen=STORE;
  selected=constrain(selected,0,2);
  const char* opts[]={"CATALOGO","INSTALADOS","ATUALIZACOES"};
  drawSimpleList("BOX STORE",opts,3,selected,34,25);
  tft.setTextColor(nvsFilesReady?ST7735_GREEN:ST7735_RED);
  tft.setCursor(4,116);
  tft.print(nvsFilesReady?"ESTADO SALVO NA FLASH":"NVS INDISPONIVEL");
}
// mode: 0 catalogo, 1 instalados, 2 atualizacoes.
void drawStoreGameList(uint8_t mode){
  storeListCount=0;
  for(int i=0;i<GAME_COUNT;i++){
    bool installed=gameIsInstalled(i);
    bool outdated=installed&&gameInstalledVersion(i)<gameLatestVersion[i];
    if(mode==0||(mode==1&&installed)||(mode==2&&outdated))storeListIds[storeListCount++]=i;
  }
  screen=(mode==0)?STORE_CATALOG:((mode==1)?STORE_INSTALLED:STORE_UPDATES);
  selected=constrain(selected,0,max(0,storeListCount-1));
  drawStatusBar(mode==0?"CATALOGO":(mode==1?"INSTALADOS":"ATUALIZACOES"));
  if(storeListCount==0){
    tft.setTextColor(uiText);tft.setCursor(8,48);
    tft.print(mode==1?"NENHUM JOGO INSTALADO":(mode==2?"TUDO ATUALIZADO":"CATALOGO VAZIO"));
  }else{
    for(int i=0;i<storeListCount;i++){
      int id=storeListIds[i], y=29+i*20;
      bool installed=gameIsInstalled(id);
      drawGameEmoji(id,11,y+4);
      tft.setTextColor(i==selected?cyan:uiText);tft.setCursor(23,y);
      tft.print(i==selected?">":" ");tft.setCursor(32,y);tft.print(gameNames[id]);
      tft.setTextColor(installed?ST7735_GREEN:0x8410);tft.setCursor(120,y);
      tft.print(installed?"OK":"NOVO");
    }
  }
  tft.setTextColor(cyan);tft.setCursor(4,117);tft.print("S6: ABRIR   S1: VOLTAR");
}
void drawStoreGameActions(){
  screen=STORE_GAME_ACTIONS;
  bool installed=gameIsInstalled(storeGameIndex);
  const char* optsInstalled[]={"ATUALIZAR","DESINSTALAR","INFORMACOES","VOLTAR"};
  const char* optsNew[]={"INSTALAR","INFORMACOES","VOLTAR"};
  int count=installed?4:3;
  selected=constrain(storeActionSelected,0,count-1);
  drawSimpleList(gameNames[storeGameIndex],installed?optsInstalled:optsNew,count,selected,31,21);
  tft.setTextColor(installed?ST7735_GREEN:ST7735_YELLOW);
  tft.setCursor(4,117);
  if(installed){tft.print("INSTALADO V");tft.print(gameInstalledVersion(storeGameIndex));}
  else tft.print("NAO INSTALADO");
}
void drawStoreGameInfo(){
  screen=STORE_GAME_INFO;drawStatusBar("INFORMACOES");
  tft.setTextColor(cyan);tft.setCursor(5,29);tft.print(gameNames[storeGameIndex]);
  tft.setTextColor(uiText);tft.setCursor(5,47);
  // Quebra simples da descricao em linhas curtas para a TFT.
  String d=gameDescriptions[storeGameIndex];
  for(int i=0;i<3&&d.length();i++){
    String line=d.substring(0,min((int)d.length(),25));
    int cut=line.lastIndexOf(' ');if(cut>8&&d.length()>25)line=line.substring(0,cut);
    tft.setCursor(5,47+i*12);tft.print(line);d.remove(0,line.length());d.trim();
  }
  tft.setTextColor(cyan);tft.setCursor(5,112);tft.print("S1: VOLTAR");
}
void drawGameCenter(){
  screen=GAME_CENTER;storeListCount=0;
  for(int i=0;i<GAME_COUNT;i++)if(gameIsInstalled(i))storeListIds[storeListCount++]=i;
  selected=constrain(selected,0,max(0,storeListCount-1));
  drawStatusBar("GAME CENTER");
  if(!storeListCount){tft.setTextColor(uiText);tft.setCursor(7,48);tft.print("NENHUM JOGO INSTALADO");}
  else for(int i=0;i<storeListCount;i++){
    int id=storeListIds[i], y=31+i*20;
    drawGameEmoji(id,11,y+4);
    tft.setTextColor(i==selected?cyan:uiText);tft.setCursor(23,y);
    tft.print(i==selected?"> ":"  ");tft.print(gameNames[id]);
  }
  tft.setTextColor(cyan);tft.setCursor(4,117);tft.print("S1: VOLTAR");
}

void drawWifiMenu(){
  screen=WIFI_MENU;
  const char* opts[]={"ACCOUNT","WI-FI","REDES SALVAS","VOLTAR"};
  selected=constrain(selected,0,3);
  drawSimpleList("CONTROL CENTER",opts,4,selected,27,21);
  tft.setTextColor(WiFi.status()==WL_CONNECTED?ST7735_GREEN:ST7735_YELLOW);
  tft.setCursor(4,116);
  tft.print(WiFi.status()==WL_CONNECTED?"CONECTADO":"DESCONECTADO");
}
void drawAccountMenu(){
  screen=ACCOUNT_MENU;
  const char* opts[]={"ENTRAR NA CONTA","CRIAR CONTA","VOLTAR"};
  selected=constrain(selected,0,2);
  drawSimpleList("BOX ACCOUNT",opts,3,selected,31,23);
  tft.setTextColor(cyan);tft.setCursor(4,112);
  tft.print("BOX CLOUD / CONTA");
}

void loadSavedWifiList(){
  savedWifiCount=0;
  if(!nvsFilesReady)return;
  for(int slot=0;slot<5;slot++){
    String key="wss"+String(slot);
    String ssid=boxPrefs.getString(key.c_str(),"");
    if(ssid.length())savedWifiSSIDs[savedWifiCount++]=ssid;
  }
}
void drawSavedWifiList(){
  loadSavedWifiList();
  screen=WIFI_SAVED;drawStatusBar("REDES SALVAS");
  if(savedWifiCount==0){
    tft.setTextColor(uiText);tft.setCursor(8,43);tft.print(nvsFilesReady?"Nenhuma rede salva":"NVS indisponivel");
    tft.setTextColor(cyan);tft.setCursor(8,116);tft.print("<- voltar");return;
  }
  savedWifiSelected=constrain(savedWifiSelected,0,savedWifiCount-1);
  for(int i=0;i<savedWifiCount;i++){
    int y=25+i*18;
    if(i==savedWifiSelected)tft.fillRoundRect(2,y-2,156,16,3,uiSelectFill);
    tft.setTextColor(i==savedWifiSelected?cyan:uiText);tft.setCursor(7,y+2);
    String name=savedWifiSSIDs[i];if(name.length()>23)name=name.substring(0,23);tft.print(name);
  }
  tft.setTextColor(cyan);tft.setCursor(3,118);tft.print("#: conectar  <- voltar");
}
void saveWifiCredentials(const String& ssid,const String& pass){
  if(!nvsFilesReady||ssid.length()==0)return;
  int target=-1;
  for(int slot=0;slot<5;slot++){
    String key="wss"+String(slot);
    if(boxPrefs.getString(key.c_str(),"")==ssid){target=slot;break;}
  }
  if(target<0){
    for(int slot=0;slot<5;slot++){
      String key="wss"+String(slot);
      if(boxPrefs.getString(key.c_str(),"")==""){target=slot;break;}
    }
  }
  if(target<0)target=0; // overwrite oldest/first slot when storage is full
  String ssidKey="wss"+String(target), passKey="wsp"+String(target);
  boxPrefs.putString(ssidKey.c_str(),ssid);
  boxPrefs.putString(passKey.c_str(),pass);
  boxPrefs.putString("lastSSID",ssid);
  boxPrefs.putString("lastPASS",pass);
}
void startSavedWiFiOnBoot(){
  if(!autoReconnectEnabled || !nvsFilesReady)return;
  String ssid=boxPrefs.getString("lastSSID","");
  String pass=boxPrefs.getString("lastPASS","");
  if(ssid.length()==0)return;
  chosenSSID=ssid;password=pass;
  lastAutoReconnectAttempt=millis();
  WiFi.begin(chosenSSID.c_str(),password.c_str());
}
void serviceAutoReconnect(){
  if(!autoReconnectEnabled || !nvsFilesReady || WiFi.status()==WL_CONNECTED || wifiConnecting)return;
  if(millis()-lastAutoReconnectAttempt<autoReconnectInterval)return;
  String ssid=boxPrefs.getString("lastSSID","");
  String pass=boxPrefs.getString("lastPASS","");
  if(ssid.length()==0)return;
  chosenSSID=ssid;password=pass;
  lastAutoReconnectAttempt=millis();
  WiFi.begin(chosenSSID.c_str(),password.c_str());
}
void scanWifi(){
  drawStatusBar("BUSCANDO WI-FI...");
  tft.setTextColor(uiText);tft.setCursor(8,55);tft.print("Escaneando redes");
  WiFi.mode(WIFI_STA);WiFi.disconnect(false,false);
  int found=WiFi.scanNetworks(false,true);
  networkCount=0;
  for(int i=0;i<found&&networkCount<18;i++)networks[networkCount++]=WiFi.SSID(i);
  WiFi.scanDelete();networkSelected=0;drawNetworkList();
}
void drawNetworkList(){
  screen=WIFI_SCAN;drawStatusBar("REDES WI-FI");
  if(networkCount==0){tft.setTextColor(uiText);tft.setCursor(10,40);tft.print("Nenhuma rede.");tft.setCursor(10,58);tft.print("#: atualizar");}
  else{
    int start=max(0,min(networkSelected-3,networkCount-5));
    for(int i=start;i<min(networkCount,start+5);i++){
      int y=25+(i-start)*19;
      if(i==networkSelected)tft.fillRoundRect(2,y-2,156,17,3,uiSelectFill);
      tft.setTextColor(i==networkSelected?cyan:uiText);tft.setCursor(7,y+3);
      String n=networks[i];if(n.length()>19)n=n.substring(0,19);tft.print(n);
    }
  }
  tft.setTextColor(cyan);tft.setCursor(3,118);tft.print("#: escolher  <- voltar");
}

void drawWifiStatus(const String& msg){
  screen=WIFI_STATUS;drawStatusBar("WI-FI");
  tft.setTextColor(uiText);tft.setCursor(8,45);tft.print(msg);
  if(WiFi.status()==WL_CONNECTED){tft.setCursor(8,65);tft.print(WiFi.localIP());}
  tft.setCursor(8,116);tft.print("#: continuar");
}

// ---------------- BOX BROWSER 1.0 ----------------
void drawBrowserHome(){
  screen=BROWSER_HOME;drawStatusBar("BOX BROWSER");
  tft.setTextColor(uiText);tft.setCursor(5,24);tft.print("Endereco:");
  tft.fillRoundRect(3,36,154,23,3,uiPanel);tft.drawRoundRect(3,36,154,23,3,cyan);
  String shown=browserAddress;if(shown.length()>24)shown=shown.substring(shown.length()-24);
  tft.setTextColor(uiText);tft.setCursor(7,44);tft.print(shown);
  const char* opts[]={"EDITAR ENDERECO","IR / ABRIR","PESQUISAR","YOUTUBE","VOLTAR"};
  for(int i=0;i<5;i++){
    int y=61+i*12;
    if(i==browserHomeSelected)tft.fillRoundRect(4,y-2,152,11,3,uiSelectFill);
    tft.drawRoundRect(4,y-2,152,11,3,i==browserHomeSelected?cyan:uiBorder);
    tft.setTextColor(i==browserHomeSelected?cyan:uiText);tft.setCursor(9,y);tft.print(opts[i]);
  }
}

String urlEncode(String text){
  String out="";const char *hex="0123456789ABCDEF";
  for(size_t i=0;i<text.length();i++){uint8_t c=text[i];if((c>='a'&&c<='z')||(c>='A'&&c<='Z')||(c>='0'&&c<='9')||c=='-'||c=='_'||c=='.'||c=='~')out+=(char)c;else if(c==' ')out+="+";else{out+='%';out+=hex[c>>4];out+=hex[c&15];}}
  return out;
}
String htmlToText(String html){
  String out="";bool inTag=false;bool inScript=false;bool inStyle=false;String tag="";
  for(size_t i=0;i<html.length()&&out.length()<3800;i++){
    char c=html[i];
    if(c=='<'){inTag=true;tag="";continue;}
    if(inTag){if(c=='>'){String low=tag;low.toLowerCase();if(low.startsWith("script"))inScript=true;if(low.startsWith("/script"))inScript=false;if(low.startsWith("style"))inStyle=true;if(low.startsWith("/style"))inStyle=false;if(low.startsWith("br")||low.startsWith("/p")||low.startsWith("/div")||low.startsWith("/li")||low.startsWith("/h"))out+='\n';inTag=false;}else if(tag.length()<24)tag+=c;continue;}
    if(inScript||inStyle)continue;
    if(c=='&'){int semi=html.indexOf(';',i);if(semi>0&&semi-i<8){String ent=html.substring(i,semi+1);if(ent=="&amp;")out+='&';else if(ent=="&lt;")out+='<';else if(ent=="&gt;")out+='>';else if(ent=="&quot;")out+='"';else if(ent=="&#39;")out+='\'';else out+=' ';i=semi;continue;}}
    if(c=='\r')continue;if(c=='\t')c=' ';if(c==' '&&out.length()&&out[out.length()-1]==' ')continue;out+=c;
  }
  out.replace("\n\n\n","\n\n");out.trim();return out;
}
void loadBrowserPage(bool searchMode){
  if(WiFi.status()!=WL_CONNECTED){browserPageText="Wi-Fi desconectado. Conecte no CONTROL CENTER > WI-FI.";browserScroll=0;drawBrowserPage();return;}
  String url=browserAddress;url.trim();
  if(searchMode){url="https://html.duckduckgo.com/html/?q="+urlEncode(url);}
  else if(!url.startsWith("http://")&&!url.startsWith("https://"))url="https://"+url;
  browserAddress=url;
  drawStatusBar("CARREGANDO WEB...");
  tft.setTextColor(uiText);tft.setCursor(8,55);tft.print("Recebendo texto...");
  WiFiClientSecure secureClient;secureClient.setInsecure();secureClient.setTimeout(7000);
  HTTPClient http;http.setTimeout(9000);http.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS);
  if(!http.begin(secureClient,url)){browserPageText="Falha ao iniciar conexao.";browserScroll=0;drawBrowserPage();return;}
  http.addHeader("User-Agent","BOXBrowser/1.0 (ESP32)");
  int code=http.GET();
  if(code>0){String body=http.getString();browserPageText=htmlToText(body);if(browserPageText.length()==0)browserPageText="Pagina sem texto visivel ou formato nao suportado.";if(browserPageText.length()>3800)browserPageText=browserPageText.substring(0,3800);}
  else browserPageText="Erro HTTP: "+http.errorToString(code)+". Tente outro endereco.";
  http.end();browserScroll=0;drawBrowserPage();
}
void drawBrowserPage(){
  screen=BROWSER_PAGE;drawStatusBar("BOX WEB / TEXTO");
  tft.setTextColor(cyan);tft.setCursor(3,21);String addr=browserAddress;if(addr.length()>25)addr=addr.substring(addr.length()-25);tft.print(addr);
  tft.drawFastHLine(2,31,156,uiBorder);
  const int charsPerLine=21;const int lineHeight=10;int y=36;int line=0;String current="";
  for(size_t i=0;i<browserPageText.length();i++){
    char c=browserPageText[i];if(c=='\r')continue;
    if(c=='\n'||current.length()>=charsPerLine){
      if(line>=browserScroll&&y<=105){tft.setTextColor(uiText);tft.setCursor(2,y);tft.print(current);y+=lineHeight;}
      line++;current="";if(c=='\n')continue;
    }
    current+=c;
  }
  if(current.length()&&line>=browserScroll&&y<=105){tft.setTextColor(uiText);tft.setCursor(2,y);tft.print(current);}
  tft.setTextColor(cyan);tft.setCursor(3,118);tft.print("#: menu  ^v: rolar");
}

// ---------- BOX BROWSER: pesquisa YouTube Data API v3 ----------
void searchYouTube(){
  youtubeQuery=browserAddress; youtubeQuery.trim();
  if(youtubeQuery.length()==0){browserPageText="Digite algo para pesquisar no YouTube.";drawBrowserPage();return;}
  if(String(YOUTUBE_API_KEY)=="COLOQUE_SUA_API_KEY_AQUI" || strlen(YOUTUBE_API_KEY)<20){
    browserPageText="Insira sua API Key no codigo e envie novamente.";browserAddress=youtubeQuery;drawBrowserPage();return;
  }
  if(WiFi.status()!=WL_CONNECTED){browserPageText="Wi-Fi desconectado. Conecte no Control Center.";drawBrowserPage();return;}
  drawStatusBar("YOUTUBE: PESQUISANDO");tft.setTextColor(uiText);tft.setCursor(8,55);tft.print("Buscando videos...");
  String url="https://www.googleapis.com/youtube/v3/search?part=snippet&type=video&maxResults=5&q="+urlEncode(youtubeQuery)+"&key="+String(YOUTUBE_API_KEY);
  WiFiClientSecure client;client.setInsecure();client.setTimeout(12000);
  HTTPClient http;http.setTimeout(15000);
  youtubeCount=0;browserPageText="";
  if(!http.begin(client,url)){browserPageText="Falha ao iniciar consulta YouTube.";drawBrowserPage();return;}
  int code=http.GET();
  if(code==200){
    DynamicJsonDocument doc(14000);
    DeserializationError err=deserializeJson(doc,http.getStream());
    if(!err){
      JsonArray items=doc["items"].as<JsonArray>();
      for(JsonObject item:items){
        if(youtubeCount>=5)break;
        youtubeTitles[youtubeCount]=item["snippet"]["title"].as<String>();
        youtubeChannels[youtubeCount]=item["snippet"]["channelTitle"].as<String>();
        youtubeIds[youtubeCount]=item["id"]["videoId"].as<String>();
        youtubeCount++;
      }
    }else browserPageText="Erro lendo resposta JSON do YouTube.";
  }else{
    String response=http.getString();
    browserPageText="Erro API: HTTP "+String(code);
    if(code==403)browserPageText+="\nVerifique a chave, restricoes e quota.";
    else if(code==400)browserPageText+="\nPesquisa ou requisicao invalida.";
    if(response.indexOf("keyInvalid")>=0)browserPageText+="\nAPI Key invalida.";
  }
  http.end();
  if(youtubeCount>0){youtubeSelected=0;drawYouTubeResults();}
  else {if(browserPageText.length()==0)browserPageText="Nenhum video encontrado.";browserAddress="https://www.youtube.com/results?search_query="+urlEncode(youtubeQuery);browserScroll=0;drawBrowserPage();}
}
void drawYouTubeResults(){
  screen=YOUTUBE_RESULTS;drawStatusBar("YOUTUBE / RESULTADOS");
  tft.setTextColor(cyan);tft.setCursor(3,20);tft.print("Busca: ");String q=youtubeQuery;if(q.length()>17)q=q.substring(0,17);tft.print(q);
  for(int i=0;i<youtubeCount;i++){
    int y=34+i*16;
    if(i==youtubeSelected)tft.fillRoundRect(2,y-2,156,14,3,uiSelectFill);
    tft.drawRoundRect(2,y-2,156,14,3,i==youtubeSelected?cyan:uiBorder);
    tft.setTextColor(i==youtubeSelected?cyan:uiText);String title=youtubeTitles[i];if(title.length()>23)title=title.substring(0,23);tft.setCursor(5,y+2);tft.print(title);
  }
  tft.setTextColor(cyan);tft.setCursor(3,118);tft.print("#: detalhes  <- voltar");
}
void drawYouTubeDetails(){
  screen=YOUTUBE_DETAILS;drawStatusBar("VIDEO / DETALHES");
  if(youtubeCount==0){tft.setTextColor(uiText);tft.setCursor(4,35);tft.print("Sem resultado.");}
  else{
    int y=24;String title=youtubeTitles[youtubeSelected];
    tft.setTextColor(cyan);tft.setCursor(3,y);tft.print("TITULO:");y+=12;
    for(int i=0;i<title.length()&&y<64;i+=21){String line=title.substring(i,min((int)title.length(),i+21));tft.setTextColor(uiText);tft.setCursor(3,y);tft.print(line);y+=10;}
    String channel=youtubeChannels[youtubeSelected];if(channel.length()>23)channel=channel.substring(0,23);
    tft.setTextColor(cyan);tft.setCursor(3,78);tft.print("CANAL:");tft.setTextColor(uiText);tft.setCursor(3,89);tft.print(channel);
    tft.setTextColor(cyan);tft.setCursor(3,101);tft.print("ID:");tft.setTextColor(uiText);tft.setCursor(3,111);String id=youtubeIds[youtubeSelected];if(id.length()>19)id=id.substring(0,19);tft.print(id);
  }
  tft.setTextColor(cyan);tft.setCursor(3,122);tft.print("#: voltar resultados");
}

void handleNavigation(int dir){
  switch(screen){
    case MENU: {
      int row=selected/4, col=selected%4;
      if(dir==-1) col=max(0,col-1);       // esquerda
      if(dir==1)  col=min(3,col+1);       // direita
      if(dir==-2) row=max(0,row-1);       // cima
      if(dir==2)  row=min(1,row+1);       // baixo
      selected=row*4+col;
      selected=constrain(selected,0,(int)APP_COUNT-1);
      drawMenu();
      break;
    }

    case WIFI_MENU:
      if(dir==-2||dir==-1)selected=max(0,selected-1);else if(dir==2||dir==1)selected=min(3,selected+1);
      drawWifiMenu();break;

    case ACCOUNT_MENU:
      if(dir==-2||dir==-1)selected=max(0,selected-1);else if(dir==2||dir==1)selected=min(2,selected+1);
      drawAccountMenu();break;

    case FILES_MENU:
      if(dir==-2||dir==-1)selected=max(0,selected-1);
      if(dir==2||dir==1)selected=min(2,selected+1);
      drawFilesMenu();break;

    case FILE_LIST:
      if(dir==-2)selected=max(0,selected-1);
      if(dir==2)selected=min(max(0,fileCount-1),selected+1);
      if(dir==-1){selected=1;drawFilesMenu();break;}
      drawFileList();break;

    case FILE_VIEW:
      if(dir==-1||dir==-2){selected=currentFileIndex;drawFileList();}
      else if(dir==1||dir==2){fileActionSelected=0;selected=0;drawFileActions();}
      break;

    case FILE_ACTIONS:
      if(dir==-2)selected=max(0,selected-1);
      if(dir==2)selected=min(3,selected+1);
      fileActionSelected=selected;drawFileActions();break;

    case FILE_CONFIRM_DELETE:
      if(dir==-1||dir==1)selected=1-selected;
      drawFileDeleteConfirm();break;

    case THEMES:
      if(dir==-2||dir==-1)selected=max(0,selected-1);
      if(dir==2||dir==1)selected=min(3,selected+1);
      drawThemesScreen();break;

    case STORE:
      if(dir==-2||dir==-1)selected=max(0,selected-1);
      if(dir==2||dir==1)selected=min(2,selected+1);
      drawStoreScreen();break;
    case STORE_CATALOG: case STORE_INSTALLED: case STORE_UPDATES:
      if(dir==-2||dir==-1)selected=max(0,selected-1);
      if(dir==2||dir==1)selected=min(max(0,storeListCount-1),selected+1);
      drawStoreGameList(screen==STORE_CATALOG?0:(screen==STORE_INSTALLED?1:2));break;
    case STORE_GAME_ACTIONS:
      if(dir==-2||dir==-1)storeActionSelected=max(0,storeActionSelected-1);
      if(dir==2||dir==1)storeActionSelected=min(gameIsInstalled(storeGameIndex)?3:2,storeActionSelected+1);
      drawStoreGameActions();break;
    case STORE_GAME_INFO:
      if(dir==-1||dir==1||dir==-2||dir==2)drawStoreGameActions();break;
    case GAME_CENTER:
      if(dir==-2||dir==-1)selected=max(0,selected-1);
      if(dir==2||dir==1)selected=min(max(0,storeListCount-1),selected+1);
      drawGameCenter();break;

    case WIFI_SAVED:
      if(dir==-2&&savedWifiCount>0)savedWifiSelected=max(0,savedWifiSelected-1);
      if(dir==2&&savedWifiCount>0)savedWifiSelected=min(savedWifiCount-1,savedWifiSelected+1);
      if(dir==-1){selected=2;drawWifiMenu();break;}
      drawSavedWifiList();break;

    case WIFI_SCAN:
      if(dir==-2)networkSelected=max(0,networkSelected-1);
      if(dir==2)networkSelected=min(networkCount-1,networkSelected+1);
      if(dir==-1){selected=0;drawWifiMenu();break;}
      if(dir==1){scanWifi();break;}
      drawNetworkList();break;

    case KEYBOARD:
    case FILE_KEYBOARD:
    case BROWSER_KEYBOARD:
    case ACCOUNT_EMAIL: case ACCOUNT_PASSWORD:
      navigateKeyboard(dir);break;

    case APP:
      if(appSelected==6){if(dir==-1)drawAppScreen(6);else{selected=0;drawWifiMenu();}}
      break;

    case BROWSER_HOME:
      if(dir==-2||dir==-1)browserHomeSelected=max(0,browserHomeSelected-1);
      if(dir==2||dir==1)browserHomeSelected=min(4,browserHomeSelected+1);
      drawBrowserHome();break;
    case BROWSER_PAGE:
      if(dir==-2)browserScroll=max(0,browserScroll-1);
      if(dir==2)browserScroll=min(max(0,(int)(browserPageText.length()/21)-6),browserScroll+1);
      if(dir==-1){browserHomeSelected=0;drawBrowserHome();break;}
      drawBrowserPage();break;
    case YOUTUBE_RESULTS:
      if(dir==-2||dir==-1)youtubeSelected=max(0,youtubeSelected-1);
      if(dir==2||dir==1)youtubeSelected=min(max(0,youtubeCount-1),youtubeSelected+1);
      drawYouTubeResults();break;
    case YOUTUBE_DETAILS:
      if(dir==-1||dir==1||dir==-2||dir==2)drawYouTubeResults();break;
    case WIFI_STATUS:break;
  }
}

void handleBack(){
  switch(screen){
    case MENU: break;
    case APP: drawMenu(); break;
    case WIFI_MENU: selected=6; drawAppScreen(6); break;
    case ACCOUNT_MENU: selected=0; drawWifiMenu(); break;
    case ACCOUNT_EMAIL: case ACCOUNT_PASSWORD: selected=0; drawAccountMenu(); break;
    case WIFI_SCAN: case WIFI_SAVED: selected=0; drawWifiMenu(); break;
    case KEYBOARD: selected=0; drawNetworkList(); break;
    case WIFI_STATUS: selected=0; drawWifiMenu(); break;
    case FILES_MENU: selected=0; drawMenu(); break;
    case FILE_LIST: selected=1; drawFilesMenu(); break;
    case FILE_VIEW: selected=currentFileIndex; drawFileList(); break;
    case FILE_ACTIONS: selected=currentFileIndex; drawFileView(); break;
    case FILE_CONFIRM_DELETE: selected=2; drawFileActions(); break;
    case FILE_KEYBOARD: selected=0; drawFilesMenu(); break;
    case THEMES: selected=2; drawMenu(); break;
    case STORE: selected=5; drawMenu(); break;
    case STORE_CATALOG: case STORE_INSTALLED: case STORE_UPDATES: selected=0;drawStoreScreen();break;
    case STORE_GAME_ACTIONS:
      if(storeReturnMode==3)drawGameCenter();else{selected=0;drawStoreGameList(storeReturnMode);}
      break;
    case STORE_GAME_INFO: drawStoreGameActions();break;
    case GAME_CENTER: selected=3;drawMenu();break;
    case BROWSER_HOME: drawMenu(); break;
    case BROWSER_KEYBOARD: drawBrowserHome(); break;
    case BROWSER_PAGE: browserHomeSelected=0; drawBrowserHome(); break;
    case YOUTUBE_RESULTS: browserHomeSelected=3; drawBrowserHome(); break;
    case YOUTUBE_DETAILS: drawYouTubeResults(); break;
  }
}

void handleSelect(){
  switch(screen){
    case MENU:
      if(selected==0){selected=0;lastFileMessage="";drawFilesMenu();}
      else if(selected==2){selected=0;drawThemesScreen();}
      else if(selected==5){selected=0;drawStoreScreen();}
      else if(selected==3){selected=0;drawGameCenter();}
      else if(selected==6){selected=0;drawWifiMenu();}
      else if(selected==7){browserHomeSelected=0;drawBrowserHome();}
      else drawAppScreen(selected);
      break;

    case APP:drawMenu();break;

    case WIFI_MENU:
      if(selected==0)drawAccountMenu();
      else if(selected==1)scanWifi();
      else if(selected==2){savedWifiSelected=0;drawSavedWifiList();}
      else{selected=6;drawAppScreen(6);}
      break;

    case ACCOUNT_MENU:
      if(selected==0){accountEmail="";keyboardPage=0;keyboardIndex=0;drawAccountEmailKeyboard();}
      else if(selected==1){accountEmail="";keyboardPage=0;keyboardIndex=0;drawAccountEmailKeyboard();}
      else{selected=0;drawWifiMenu();}
      break;

    case FILES_MENU:
      if(selected==0){fileName="";fileKeyboardMode=0;keyboardPage=0;keyboardIndex=0;drawFileKeyboard();}
      else if(selected==1){selected=0;lastFileMessage="";drawFileList();}
      else{selected=0;drawMenu();}
      break;

    case FILE_LIST:
      if(fileCount>0){currentFileIndex=selected;drawFileView();}
      else{selected=0;drawFilesMenu();}
      break;

    case FILE_VIEW:
      fileActionSelected=0;selected=0;drawFileActions();break;

    case FILE_ACTIONS:
      if(selected==0){selected=currentFileIndex;drawFileView();}
      else if(selected==1){fileName="";fileKeyboardMode=1;keyboardPage=0;keyboardIndex=0;drawFileKeyboard();}
      else if(selected==2){selected=0;drawFileDeleteConfirm();}
      else{selected=currentFileIndex;drawFileList();}
      break;

    case FILE_CONFIRM_DELETE:
      if(selected==1)deleteCurrentFile();else{fileActionSelected=2;selected=2;drawFileActions();}
      break;

    case STORE:
      if(selected==0){selected=0;drawStoreGameList(0);}
      else if(selected==1){selected=0;drawStoreGameList(1);}
      else {selected=0;drawStoreGameList(2);}
      break;
    case STORE_CATALOG: case STORE_INSTALLED: case STORE_UPDATES:
      if(storeListCount>0){storeGameIndex=storeListIds[selected];storeActionSelected=0;storeReturnMode=(screen==STORE_CATALOG?0:(screen==STORE_INSTALLED?1:2));drawStoreGameActions();}
      break;
    case STORE_GAME_ACTIONS: {
      bool installed=gameIsInstalled(storeGameIndex);
      if(!installed){
        if(storeActionSelected==0){setGameInstalled(storeGameIndex,true,1);storeActionSelected=0;drawStoreGameActions();}
        else if(storeActionSelected==1)drawStoreGameInfo();
        else {selected=0;if(storeReturnMode==3)drawGameCenter();else drawStoreGameList(storeReturnMode);}
      }else{
        if(storeActionSelected==0){setGameInstalled(storeGameIndex,true,gameLatestVersion[storeGameIndex]);storeActionSelected=0;drawStoreGameActions();}
        else if(storeActionSelected==1){setGameInstalled(storeGameIndex,false,0);storeActionSelected=0;drawStoreGameActions();}
        else if(storeActionSelected==2)drawStoreGameInfo();
        else {selected=0;if(storeReturnMode==3)drawGameCenter();else drawStoreGameList(storeReturnMode);}
      }
      break;
    }
    case STORE_GAME_INFO: drawStoreGameActions();break;
    case GAME_CENTER:
      if(storeListCount>0){storeGameIndex=storeListIds[selected];storeActionSelected=0;storeReturnMode=3;drawStoreGameActions();}
      break;

    case THEMES:
      themeIndex=(uint8_t)selected;applyTheme(themeIndex);
      boxPrefs.putUChar("theme",themeIndex);
      drawThemesScreen();
      break;

    case WIFI_SCAN:
      if(networkCount>0){chosenSSID=networks[networkSelected];password="";keyboardPage=0;keyboardIndex=0;drawKeyboard();}
      else scanWifi();
      break;
    case WIFI_SAVED:
      if(savedWifiCount>0){
        chosenSSID=savedWifiSSIDs[savedWifiSelected];
        String passKey="wsp";
        int slotFound=-1;
        for(int slot=0;slot<5;slot++){String ssidKey="wss"+String(slot);if(boxPrefs.getString(ssidKey.c_str(),"")==chosenSSID){slotFound=slot;break;}}
        if(slotFound>=0){passKey+=String(slotFound);password=boxPrefs.getString(passKey.c_str(),"");connectWiFi();}
        else drawSavedWifiList();
      }else drawWifiMenu();
      break;

    case KEYBOARD:handleKeyboardSelect();break;
    case FILE_KEYBOARD:handleKeyboardSelect();break;
    case ACCOUNT_EMAIL:handleKeyboardSelect();break;
    case ACCOUNT_PASSWORD:handleKeyboardSelect();break;
    case WIFI_STATUS:drawWifiMenu();break;
    case BROWSER_HOME:
      if(browserHomeSelected==0){keyboardPage=0;keyboardIndex=0;drawBrowserKeyboard();}
      else if(browserHomeSelected==1)loadBrowserPage(false);
      else if(browserHomeSelected==2)loadBrowserPage(true);
      else if(browserHomeSelected==3){youtubeQuery="";browserAddress="";keyboardPage=0;keyboardIndex=0;drawBrowserKeyboard();}
      else drawMenu();
      break;
    case BROWSER_KEYBOARD:loadBrowserPage(false);break;
    case BROWSER_PAGE:browserHomeSelected=0;drawBrowserHome();break;
    case YOUTUBE_RESULTS:drawYouTubeDetails();break;
    case YOUTUBE_DETAILS:drawYouTubeResults();break;
  }
}

void handleKeyboardSelect(){
  bool fileMode=(screen==FILE_KEYBOARD);
  bool browserMode=(screen==BROWSER_KEYBOARD);
  bool accountMode=(screen==ACCOUNT_EMAIL);
  bool accountPasswordMode=(screen==ACCOUNT_PASSWORD);
  if(keyboardIndex<26){
    int idx=keyboardIndex;char ch;
    const char** rows=(keyboardPage==0)?keyRowsLetters:keyRowsNumbers;
    if(idx<10)ch=rows[0][idx];
    else if(idx<19)ch=rows[1][idx-10];
    else ch=rows[2][idx-19];
    if(fileMode){
      bool valid=(ch>='A'&&ch<='Z')||(ch>='0'&&ch<='9')||ch=='_'||ch=='-'||ch==' ';
      if(valid&&fileName.length()<12)fileName+=ch;
      drawFileKeyboard();
    }else if(browserMode){
      if(browserAddress.length()<80)browserAddress+=ch;
      drawBrowserKeyboard();
    }else if(accountMode){
      if(accountEmail.length()<63){if(keyboardPage==0)ch=tolower(ch);accountEmail+=ch;}
      drawAccountEmailKeyboard();
    }else if(accountPasswordMode){
      if(keyboardPage==0 && !accountPasswordUpper)ch=tolower(ch);
      if(accountPassword.length()<128)accountPassword+=ch;
      drawAccountPasswordKeyboard();
    }else{
      if(password.length()<63)password+=ch;
      drawKeyboard();
    }
    return;
  }
  switch(keyboardIndex){
    case 26:keyboardPage=1-keyboardPage;keyboardIndex=0;redrawCurrentKeyboard();break;
    case 27:
      if(fileMode){if(fileName.length()<12)fileName+=' ';drawFileKeyboard();}
      else if(browserMode){if(browserAddress.length()<80)browserAddress+=' ';drawBrowserKeyboard();}
      else if(accountMode){if(accountEmail.length()<63)accountEmail+=' ';drawAccountEmailKeyboard();}
      else if(accountPasswordMode){accountPasswordUpper=!accountPasswordUpper;drawAccountPasswordKeyboard();}
      else{if(password.length()<63)password+=' ';drawKeyboard();}
      break;
    case 28:
      if(fileMode){if(fileName.length())fileName.remove(fileName.length()-1);drawFileKeyboard();}
      else if(browserMode){if(browserAddress.length())browserAddress.remove(browserAddress.length()-1);drawBrowserKeyboard();}
      else if(accountMode){if(accountEmail.length())accountEmail.remove(accountEmail.length()-1);drawAccountEmailKeyboard();}
      else if(accountPasswordMode){if(accountPassword.length())accountPassword.remove(accountPassword.length()-1);drawAccountPasswordKeyboard();}
      else{if(password.length())password.remove(password.length()-1);drawKeyboard();}
      break;
    case 29:
      if(fileMode){if(fileKeyboardMode==1)renameCurrentFile();else createNewFile();}
      else if(browserMode){if(browserHomeSelected==3)searchYouTube();else loadBrowserPage(false);}
      else if(accountMode){accountEmail.trim();accountPassword="";accountPasswordUpper=false;keyboardPage=0;keyboardIndex=0;drawAccountPasswordKeyboard();}
      else if(accountPasswordMode){loginBoxAccount();}
      else connectWiFi();
      break;
  }
}


void loginBoxAccount(){
  if(WiFi.status()!=WL_CONNECTED){
    drawStatusBar("BOX ACCOUNT");
    tft.setTextColor(ST7735_RED);tft.setCursor(5,42);tft.print("Wi-Fi desconectado");
    tft.setTextColor(uiText);tft.setCursor(5,62);tft.print("Conecte a internet");
    tft.setCursor(5,82);tft.print("e tente novamente.");
    tft.setTextColor(cyan);tft.setCursor(5,116);tft.print("S1 para voltar");
    return;
  }
  drawStatusBar("ENTRANDO NA CONTA");
  tft.setTextColor(uiText);tft.setCursor(5,48);tft.print("Conectando ao");
  tft.setCursor(5,62);tft.print("BOX CLOUD...");
  WiFiClientSecure client;
  client.setInsecure();
  client.setTimeout(15000);
  HTTPClient http;
  http.setTimeout(18000);
  const char* responseHeaders[]={"Set-Cookie"};
  if(!http.begin(client,"https://long-band-240c.jahfferlus12.workers.dev/api/account/login")){
    drawStatusBar("ERRO DE CONEXAO");
    tft.setTextColor(ST7735_RED);tft.setCursor(5,52);tft.print("Nao foi possivel");
    tft.setCursor(5,66);tft.print("iniciar o login.");
    tft.setTextColor(cyan);tft.setCursor(5,116);tft.print("S1 para voltar");
    return;
  }
  http.collectHeaders(responseHeaders,1);
  http.addHeader("Content-Type","application/json");
  http.addHeader("User-Agent","BOX OS 2.0 ESP32");
  DynamicJsonDocument requestDoc(512);
  requestDoc["email"]=accountEmail;
  requestDoc["password"]=accountPassword;
  String requestBody;
  serializeJson(requestDoc,requestBody);
  int code=http.POST(requestBody);
  String response=http.getString();
  String cookie=http.header("Set-Cookie");
  http.end();

  DynamicJsonDocument responseDoc(2048);
  DeserializationError parseError=deserializeJson(responseDoc,response);
  bool success=(code==200 && !parseError && responseDoc["ok"]==true);
  if(success){
    int start=cookie.indexOf("box_session=");
    if(start>=0){
      start+=12;
      int finish=cookie.indexOf(';',start);
      if(finish<0)finish=cookie.length();
      accountSessionToken=cookie.substring(start,finish);
      accountPrefs.putString("token",accountSessionToken);
    }
    accountPassword="";
    drawStatusBar("BOX ACCOUNT");
    tft.setTextColor(ST7735_GREEN);tft.setCursor(5,42);tft.print("LOGIN REALIZADO!");
    tft.setTextColor(uiText);tft.setCursor(5,62);tft.print("Conta conectada:");
    String email=responseDoc["user"]["email"]|accountEmail;
    if(email.length()>24)email=email.substring(0,24);
    tft.setTextColor(cyan);tft.setCursor(5,78);tft.print(email);
    tft.setTextColor(uiText);tft.setCursor(5,98);tft.print("BOX CLOUD conectado");
    tft.setTextColor(cyan);tft.setCursor(5,118);tft.print("S1 para voltar");
  }else{
    String errorMessage="Falha no login.";
    if(!parseError && responseDoc["error"].is<const char*>())errorMessage=responseDoc["error"].as<String>();
    else if(code>0)errorMessage="Erro HTTP "+String(code);
    else errorMessage="Sem resposta do servidor";
    accountPassword="";
    drawStatusBar("LOGIN NAO REALIZADO");
    tft.setTextColor(ST7735_RED);tft.setCursor(4,43);tft.print("Confira Gmail e");
    tft.setCursor(4,57);tft.print("senha e tente de");
    tft.setCursor(4,71);tft.print("novo.");
    tft.setTextColor(cyan);tft.setCursor(4,96);
    if(errorMessage.length()>24)errorMessage=errorMessage.substring(0,24);
    tft.print(errorMessage);
    tft.setCursor(4,118);tft.print("S1 para voltar");
  }
}

void connectWiFi(){
  wifiConnecting=true;
  lastAutoReconnectAttempt=millis();
  drawWifiStatus("Conectando...");
  WiFi.begin(chosenSSID.c_str(),password.c_str());
  unsigned long started=millis();
  while(WiFi.status()!=WL_CONNECTED&&millis()-started<15000){delay(250);}
  if(WiFi.status()==WL_CONNECTED){saveWifiCredentials(chosenSSID,password);drawWifiStatus("Conectado! Rede salva");}
  else drawWifiStatus("Falha na conexao");
  wifiConnecting=false;
  lastAutoReconnectAttempt=millis();
}