#include <WiFi.h>
#include <WebSocketsClient.h>
#include <ArduinoJson.h>
#include <WebServer.h>
#include <Preferences.h>

// =================== БАЗОВЫЕ НАСТРОЙКИ WI-FI ===================
const char* ssid     = ""; // Впиши свой Wi-Fi (2.4 ГГц)
const char* password = "";     // Впиши пароль от Wi-Fi

// =================== ПИНЫ ДЛЯ МОДУЛЕЙ HW-479 ===================
#define TALLY_R     2   // Красный канал для ВЕРХНИХ двух светодиодов
#define TALLY_G     3   // Зеленый канал для ВЕРХНИХ двух светодиодов
#define STATUS_B    4   // Синий канал для НИЖНЕГО третьего светодиода (статус)

// Переменные для динамических настроек
String obs_host;
int obs_port;
String target_scene;

WebSocketsClient webSocket;
WebServer server(80); // Веб-сервер на стандартном 80 порту
Preferences prefs;    // Энергонезависимая память ESP32

bool isCameraActive = false;

// Управление верхними Tally-светодиодами (HIGH = ВКЛ, LOW = ВЫКЛ)
void setTallyColor(bool r, bool g) {
  digitalWrite(TALLY_R, r ? HIGH : LOW);
  digitalWrite(TALLY_G, g ? HIGH : LOW);
}

// Страница настроек (HTML-код простейшего окошка для Айфона)
void handleRoot() {
  String html = "<html><head><meta charset='UTF-8'><meta name='viewport' content='width=device-width, initial-scale=1.0'><title>Tally Settings</title>";
  html += "<style>body{font-family:sans-serif;background:#222;color:#fff;padding:20px;}input{display:block;margin:10px 0;padding:8px;width:100%;max-width:300px;background:#333;color:#fff;border:1px solid #555;border-radius:4px;}button{padding:10px 20px;background:#0078d7;color:#fff;border:0;border-radius:4px;cursor:pointer;font-size:16px;}</style></head><body>";
  html += "<h2>Настройки Tally Индикатора</h2>";
  html += "<form action='/save' method='POST'>";
  html += "<label>IP Компьютера с OBS:</label><input type='text' name='host' value='" + obs_host + "'>";
  html += "<label>Порт WebSocket OBS:</label><input type='text' name='port' value='" + String(obs_port) + "'>";
  html += "<label>Имя сцены в OBS:</label><input type='text' name='scene' value='" + target_scene + "'>";
  html += "<br><button type='submit'>Сохранить и Перезагрузить</button>";
  html += "</form></body></html>";
  server.send(200, "text/html", html);
}

// Обработчик сохранения данных из веб-интерфейса
void handleSave() {
  if (server.hasArg("host")) prefs.putString("host", server.arg("host"));
  if (server.hasArg("port")) prefs.putInt("port", server.arg("port").toInt());
  if (server.hasArg("scene")) prefs.putString("scene", server.arg("scene"));
  
  server.send(200, "text/html", "<html><meta charset='UTF-8'><body><h3>Настройки сохранены! Плата перезагружается...</h3></body></html>");
  delay(1000);
  ESP.restart(); // Перезагружаем плату, чтобы применить настройки
}

// Обработчик событий WebSocket по спецификации OBS v5
// Обработчик событий WebSocket по спецификации OBS v5
void webSocketEvent(WStype_t type, uint8_t * payload, size_t length) {
  JsonDocument doc;
  
  switch(type) {
    case WStype_DISCONNECTED:
      Serial.println("[WS] Отключено от OBS Studio");
      isCameraActive = false;
      setTallyColor(true, true); // ЖЕЛТЫЙ (Красный + Зеленый) — нет связи с OBS
      break;
      
    case WStype_CONNECTED:
      Serial.println("[WS] Соединение установлено, ждем Hello...");
      break;
      
    case WStype_TEXT: { 
      DeserializationError error = deserializeJson(doc, payload);
      if (error) return;

      int op = doc["op"]; // Код операции OBS v5
      
      // Шаг 1: Ответ на Hello от сервера OBS (Отправляем Identify)
      if (op == 0) { 
        JsonDocument idDoc;
        idDoc["op"] = 1; 
        idDoc["d"]["rpcVersion"] = 1;
        idDoc["d"]["eventSubscriptions"] = 20; // 4 (Сцены) + 16 (Переходы) = 20
        
        String idString;
        serializeJson(idDoc, idString);
        webSocket.sendTXT(idString);
        
        setTallyColor(false, false); // Всё гаснет — Tally готов к работе, ждем эфира
        Serial.println("[WS] Успешная авторизация в OBS v5!");
      }
      
      // Шаг 2: Обработка ПРЯМЫХ ОТВЕТОВ на наши запросы (Response)
      if (op == 7) {
        String requestType = doc["d"]["requestType"];
        String requestId = doc["d"]["requestId"];
        
        // Это пришел ответ на наш принудительный запрос о сцене в Превью
        if (requestType == "GetCurrentPreviewScene" && requestId == "check_preview_after_trans") {
          String previewScene = doc["d"]["responseData"]["currentPreviewSceneName"];
          if (previewScene == target_scene) {
            if (isCameraActive) {
              setTallyColor(true, false); // Если она еще и в эфире — приоритет красному
            } else {
              setTallyColor(false, true); // ЯРКИЙ ЗЕЛЕНЫЙ — сцена вернулась в превью!
            }
          } else {
            if (!isCameraActive) setTallyColor(false, false);
          }
        }
      }
      
      // Шаг 3: Обработка входящих автоматических событий (Event)
      if (op == 5) { 
        String eventType = doc["d"]["eventType"];
        
        // Сцена вышла в главный ЭФИР (PROGRAM)
        if (eventType == "CurrentProgramSceneChanged") {
          String activeScene = doc["d"]["eventData"]["sceneName"];
          if (activeScene == target_scene) {
            setTallyColor(true, false); // ЯРКИЙ КРАСНЫЙ — Камера в эфире!
            isCameraActive = true;
          } else {
            setTallyColor(false, false); // Выключаем свет, если ушли на другую сцену
            isCameraActive = false;
          }
        }
        
        // Сцена попала в ПРЕДПРОСМОТР (PREVIEW / Кликом мышки в OBS)
        if (eventType == "CurrentPreviewSceneChanged") {
          String previewScene = doc["d"]["eventData"]["sceneName"];
          if (previewScene == target_scene) {
            if (isCameraActive) {
              setTallyColor(true, false); 
            } else {
              setTallyColor(false, true); // ЯРКИЙ ЗЕЛЕНЫЙ
            }
          } else {
            if (!isCameraActive) setTallyColor(false, false);
          }
        }

        // Кнопка перехода сработала, трансляция сцены завершилась
        if (eventType == "SceneTransitionEnded") {
          // OBS завершил анимацию. Принудительно спрашиваем его: "Что сейчас в превью?"
          JsonDocument reqDoc;
          reqDoc["op"] = 6; // Код операции 6 — Request (Запрос)
          reqDoc["d"]["requestType"] = "GetCurrentPreviewScene";
          reqDoc["d"]["requestId"] = "check_preview_after_trans"; // Наша метка
          
          String reqString;
          serializeJson(reqDoc, reqString);
          webSocket.sendTXT(reqString); // Отправляем запрос в OBS
        }
      }
      break;
    }
    default:
      break;
  }
}


void setup() {
  // СНИЖАЕМ ЧАСТОТУ ПРОЦЕССОРА ДО 80 МГц — плата Super Mini будет ХОЛОДНОЙ
  setCpuFrequencyMhz(80);
  
  Serial.begin(115200);
  
  pinMode(TALLY_R, OUTPUT);
  pinMode(TALLY_G, OUTPUT);
  pinMode(STATUS_B, OUTPUT);
  
  // При поиске Wi-Fi верхние выключены, а нижний просто горит синим
  setTallyColor(false, false);
  analogWrite(STATUS_B, 150); 

  // Открываем защищенное хранилище настроек платы
  prefs.begin("tally-config", false);
  // Читаем данные. Если плата зашита впервые, подставятся дефолтные значения
  obs_host = prefs.getString("host", "192.168.1.35"); 
  obs_port = prefs.getInt("port", 4455);
  target_scene = prefs.getString("scene", "16 айфон");

  // Задаем красивое имя платы для роутера Keenetic
  WiFi.setHostname("Tally-Indicator");

  WiFi.begin(ssid, password);
  WiFi.setSleep(WIFI_PS_MIN_MODEM); // Энергосбережение Wi-Fi против нагрева чипа

  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\n[Wi-Fi] Успешно подключено к роутеру!");
  Serial.print("[Wi-Fi] IP адрес платы: ");
  Serial.println(WiFi.localIP()); // Выводим IP, чтобы ты мог зайти на веб-страницу настроек
  
  setTallyColor(true, true); // ЖЕЛТЫЙ — Wi-Fi есть, ищем запущенную OBS Studio...

  // Запуск локального веб-сервера для настроек
  server.on("/", handleRoot);
  server.on("/save", handleSave);
  server.begin();

  // Настройка WebSocket клиента для связи с OBS
  webSocket.begin(obs_host, obs_port, "/");
  webSocket.onEvent(webSocketEvent);
  webSocket.setReconnectInterval(3000); 
}

void loop() {
  server.handleClient(); // Проверяем, не зашел ли кто-то на страницу настроек
  webSocket.loop();      // Проверяем статус соединения с OBS
  
  // ЭФФЕКТ ДЫХАНИЯ ДЛЯ НИЖНЕГО СВЕТОДИОДА:
  float ledDelta = (sin(millis() / 1000.0) + 1.0) / 2.0; 
  int brightness = 10 + (ledDelta * 110); 
  analogWrite(STATUS_B, brightness);

  delay(1); // Разгружаем планировщик задач ESP32
}
