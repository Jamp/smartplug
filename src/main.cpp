/**
 * SmartPlug - Control de Enchufe Inteligente con ESP8266
 *
 * @file main.cpp
 * @author Jaro Marval <jampgold@gmail.com>
 * @brief Firmware completo para enchufe inteligente con WiFi, MQTT, OTA y Home Assistant
 * @version 1.0.1
 * @date 2025
 *
 * Características:
 * - Portal Cautivo para configuración WiFi
 * - Interfaz Web moderna y responsive
 * - API REST completa
 * - Integración MQTT con Home Assistant auto-discovery
 * - Actualización OTA (Over-The-Air)
 * - Persistencia de configuración en EEPROM
 * - Reconexión automática WiFi y MQTT
 * - Control mediante botón físico
 * - LEDs indicadores de estado
 *
 * @copyright Copyright (c) 2025 Jaro Marval
 * @license MIT License
 *
 * Repository: https://github.com/Jamp/smartplug
 */

#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>
#include <ESP8266mDNS.h>
#include <PubSubClient.h>
#include <EEPROM.h>
#include <ArduinoJson.h>
#include <ArduinoOTA.h>
#include <DNSServer.h>
#include "config.h"

// ========== ESTRUCTURAS DE CONFIGURACIÓN ==========
struct Config {
    char wifi_ssid[MAX_SSID_LENGTH + 1];
    char wifi_pass[MAX_PASSWORD_LENGTH + 1];
    char mqtt_server[MAX_MQTT_SERVER_LENGTH + 1];
    int mqtt_port;
    char mqtt_user[MAX_MQTT_USER_LENGTH + 1];
    char mqtt_pass[MAX_MQTT_PASS_LENGTH + 1];
    char device_name[MAX_DEVICE_NAME_LENGTH + 1];
    char mqtt_topic[MAX_MQTT_TOPIC_LENGTH + 1];
    bool mqtt_enabled;
    int power_on_state;  // 0=OFF, 1=ON, 2=Last State
    bool button_enabled;
    char magic[4];  // Para verificar EEPROM válida
} config;

// ========== OBJETOS GLOBALES ==========
ESP8266WebServer server(80);
DNSServer dnsServer;
WiFiClient espClient;
PubSubClient mqttClient(espClient);

// ========== VARIABLES DE ESTADO ==========
bool relayState = false;
bool lastButtonState = HIGH;
bool configMode = false;
bool shouldRestart = false;
unsigned long lastDebounce = 0;
unsigned long lastMqttReconnect = 0;
unsigned long lastWifiCheck = 0;
unsigned long uptimeSeconds = 0;
unsigned long lastUptimeUpdate = 0;

// ========== DECLARACIÓN DE FUNCIONES ==========
void setupPins();
void loadConfig();
void saveConfig();
void setDefaultConfig();
void startConfigMode();
void connectWiFi();
void setupWebServer();
void setupOTA();
void setupMQTT();
void connectMQTT();
void handleMQTT();
void mqttCallback(char* topic, byte* payload, unsigned int length);
void publishMQTTState();
void publishHomeAssistantDiscovery();
void setRelay(bool state);
void restorePowerState();
void handleButton();
String getMqttTopic(const char* suffix);
void safeCopy(char* dest, const char* src, size_t destSize);

// Handlers del servidor web
void handleRoot();
void handleStatus();
void handleConfig();
void handleControl();
void handleScan();
void handleSaveWifi();
void handleSaveMqtt();
void handleSaveSystem();
void handleRestart();
void handleFactoryReset();

// ========== FUNCIONES AUXILIARES ==========

// Copiar string de forma segura
void safeCopy(char* dest, const char* src, size_t destSize) {
    if (src == nullptr || dest == nullptr || destSize == 0) return;
    strncpy(dest, src, destSize - 1);
    dest[destSize - 1] = '\0';
}

// Construir topic MQTT completo
String getMqttTopic(const char* suffix) {
    return String(config.mqtt_topic) + suffix;
}

// ========== HTML EMBEBIDO ==========
const char CONFIG_HTML[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
    <meta charset="UTF-8">
    <meta name="viewport" content="width=device-width, initial-scale=1.0">
    <title>Smart Plug Config</title>
    <style>
        * { box-sizing: border-box; margin: 0; padding: 0; }
        body {
            font-family: -apple-system, BlinkMacSystemFont, "Segoe UI", Roboto, sans-serif;
            background: linear-gradient(135deg, #667eea 0%, #764ba2 100%);
            min-height: 100vh;
            display: flex;
            justify-content: center;
            align-items: center;
            padding: 20px;
        }
        .container {
            background: white;
            border-radius: 20px;
            box-shadow: 0 20px 60px rgba(0,0,0,0.3);
            padding: 30px;
            width: 100%;
            max-width: 450px;
        }
        h1 {
            color: #333;
            margin-bottom: 10px;
            font-size: 28px;
        }
        .status {
            background: #f0f0f0;
            padding: 10px;
            border-radius: 10px;
            margin-bottom: 20px;
            font-size: 14px;
        }
        .status-line {
            display: flex;
            justify-content: space-between;
            margin: 5px 0;
        }
        .status-indicator {
            display: inline-block;
            width: 10px;
            height: 10px;
            border-radius: 50%;
            margin-right: 5px;
        }
        .online { background: #4caf50; }
        .offline { background: #f44336; }
        .tabs {
            display: flex;
            gap: 10px;
            margin-bottom: 20px;
            border-bottom: 2px solid #eee;
        }
        .tab {
            padding: 10px 20px;
            cursor: pointer;
            border: none;
            background: none;
            font-size: 16px;
            color: #666;
            transition: all 0.3s;
        }
        .tab.active {
            color: #667eea;
            border-bottom: 3px solid #667eea;
            margin-bottom: -2px;
        }
        .tab-content {
            display: none;
        }
        .tab-content.active {
            display: block;
        }
        .form-group {
            margin-bottom: 20px;
        }
        label {
            display: block;
            margin-bottom: 8px;
            color: #555;
            font-weight: 500;
        }
        input, select {
            width: 100%;
            padding: 12px;
            border: 2px solid #e0e0e0;
            border-radius: 10px;
            font-size: 16px;
            transition: border 0.3s;
        }
        input:focus, select:focus {
            outline: none;
            border-color: #667eea;
        }
        .checkbox-group {
            display: flex;
            align-items: center;
            gap: 10px;
        }
        input[type="checkbox"] {
            width: auto;
        }
        button {
            background: linear-gradient(135deg, #667eea 0%, #764ba2 100%);
            color: white;
            border: none;
            padding: 12px 24px;
            border-radius: 10px;
            font-size: 16px;
            font-weight: 600;
            cursor: pointer;
            transition: transform 0.2s, box-shadow 0.2s;
            width: 100%;
            margin-top: 10px;
        }
        button:hover {
            transform: translateY(-2px);
            box-shadow: 0 10px 20px rgba(102, 126, 234, 0.4);
        }
        .control-buttons {
            display: grid;
            grid-template-columns: 1fr 1fr;
            gap: 10px;
            margin-bottom: 20px;
        }
        .btn-on { background: linear-gradient(135deg, #4caf50, #45a049); }
        .btn-off { background: linear-gradient(135deg, #f44336, #da190b); }
        .info-box {
            background: #e3f2fd;
            border-left: 4px solid #2196f3;
            padding: 12px;
            margin: 15px 0;
            border-radius: 5px;
        }
        .json-output {
            background: #f5f5f5;
            padding: 10px;
            border-radius: 5px;
            font-family: monospace;
            font-size: 12px;
            word-break: break-all;
            max-height: 200px;
            overflow-y: auto;
        }
        @keyframes pulse {
            0% { transform: scale(1); }
            50% { transform: scale(1.05); }
            100% { transform: scale(1); }
        }
        .updating {
            animation: pulse 1s infinite;
        }
    </style>
</head>
<body>
    <div class="container">
        <h1>⚡ Smart Plug Control</h1>
        
        <div class="status">
            <div class="status-line">
                <span><span class="status-indicator" id="wifiStatus"></span>WiFi</span>
                <span id="wifiInfo">-</span>
            </div>
            <div class="status-line">
                <span><span class="status-indicator" id="mqttStatus"></span>MQTT</span>
                <span id="mqttInfo">-</span>
            </div>
            <div class="status-line">
                <span>Uptime</span>
                <span id="uptime">-</span>
            </div>
            <div class="status-line">
                <span>Relay</span>
                <span id="relayStatus">-</span>
            </div>
        </div>

        <div class="tabs">
            <button class="tab active" onclick="showTab('control')">Control</button>
            <button class="tab" onclick="showTab('wifi')">WiFi</button>
            <button class="tab" onclick="showTab('mqtt')">MQTT</button>
            <button class="tab" onclick="showTab('system')">System</button>
        </div>

        <!-- TAB CONTROL -->
        <div id="control" class="tab-content active">
            <div class="control-buttons">
                <button class="btn-on" onclick="sendCommand('on')">🔴 ON</button>
                <button class="btn-off" onclick="sendCommand('off')">⚫ OFF</button>
            </div>
            <button onclick="sendCommand('toggle')">🔄 Toggle</button>
            
            <div class="info-box">
                <strong>Quick Info:</strong><br>
                Device: <span id="deviceName">-</span><br>
                IP: <span id="ipAddress">-</span><br>
                RSSI: <span id="rssi">-</span> dBm
            </div>
        </div>

        <!-- TAB WIFI -->
        <div id="wifi" class="tab-content">
            <form id="wifiForm">
                <div class="form-group">
                    <label>Network Name (SSID)</label>
                    <input type="text" name="wifi_ssid" maxlength="31" required>
                </div>
                <div class="form-group">
                    <label>Password</label>
                    <input type="password" name="wifi_pass" maxlength="63">
                </div>
                <button type="submit">💾 Save WiFi Settings</button>
            </form>
            <button onclick="scanNetworks()" style="background: #2196f3;">📡 Scan Networks</button>
            <div id="networkList"></div>
        </div>

        <!-- TAB MQTT -->
        <div id="mqtt" class="tab-content">
            <form id="mqttForm">
                <div class="form-group checkbox-group">
                    <input type="checkbox" id="mqtt_enabled" name="mqtt_enabled">
                    <label for="mqtt_enabled">Enable MQTT</label>
                </div>
                <div class="form-group">
                    <label>MQTT Broker</label>
                    <input type="text" name="mqtt_server" placeholder="192.168.1.100">
                </div>
                <div class="form-group">
                    <label>Port</label>
                    <input type="number" name="mqtt_port" value="1883">
                </div>
                <div class="form-group">
                    <label>Username (optional)</label>
                    <input type="text" name="mqtt_user">
                </div>
                <div class="form-group">
                    <label>Password (optional)</label>
                    <input type="password" name="mqtt_pass">
                </div>
                <div class="form-group">
                    <label>Base Topic</label>
                    <input type="text" name="mqtt_topic" value="home/plug">
                </div>
                <button type="submit">💾 Save MQTT Settings</button>
            </form>
        </div>

        <!-- TAB SYSTEM -->
        <div id="system" class="tab-content">
            <form id="systemForm">
                <div class="form-group">
                    <label>Device Name</label>
                    <input type="text" name="device_name" value="SmartPlug">
                </div>
                <div class="form-group">
                    <label>Power On State</label>
                    <select name="power_on_state">
                        <option value="0">Always OFF</option>
                        <option value="1">Always ON</option>
                        <option value="2">Last State</option>
                    </select>
                </div>
                <div class="form-group checkbox-group">
                    <input type="checkbox" id="button_enabled" name="button_enabled" checked>
                    <label for="button_enabled">Physical Button Enabled</label>
                </div>
                <button type="submit">💾 Save System Settings</button>
            </form>
            
            <button onclick="restart()" style="background: #ff9800;">🔄 Restart Device</button>
            <button onclick="factoryReset()" style="background: #f44336;">⚠️ Factory Reset</button>
            
            <div class="info-box">
                <strong>System Info:</strong><br>
                Free Heap: <span id="freeHeap">-</span> bytes<br>
                Chip ID: <span id="chipId">-</span><br>
                Flash Size: <span id="flashSize">-</span><br>
                Firmware: v1.0.0
            </div>
        </div>
    </div>

    <script>
        // Actualizar estado cada 2 segundos
        setInterval(updateStatus, 2000);
        updateStatus();
        loadConfig();

        function showTab(tabName) {
            // Ocultar todos los tabs
            document.querySelectorAll('.tab-content').forEach(tab => {
                tab.classList.remove('active');
            });
            document.querySelectorAll('.tab').forEach(tab => {
                tab.classList.remove('active');
            });
            
            // Mostrar tab seleccionado
            document.getElementById(tabName).classList.add('active');
            event.target.classList.add('active');
        }

        async function updateStatus() {
            try {
                const response = await fetch('/status');
                const data = await response.json();
                
                // Actualizar indicadores
                document.getElementById('wifiStatus').className = 
                    'status-indicator ' + (data.wifi_connected ? 'online' : 'offline');
                document.getElementById('mqttStatus').className = 
                    'status-indicator ' + (data.mqtt_connected ? 'online' : 'offline');
                
                // Actualizar información
                document.getElementById('wifiInfo').textContent = 
                    data.wifi_connected ? data.wifi_ssid : 'Disconnected';
                document.getElementById('mqttInfo').textContent = 
                    data.mqtt_connected ? 'Connected' : 'Disconnected';
                document.getElementById('uptime').textContent = formatUptime(data.uptime);
                document.getElementById('relayStatus').textContent = 
                    data.relay_state ? 'ON' : 'OFF';
                
                // Info adicional
                document.getElementById('deviceName').textContent = data.device_name;
                document.getElementById('ipAddress').textContent = data.ip;
                document.getElementById('rssi').textContent = data.rssi;
                document.getElementById('freeHeap').textContent = data.free_heap;
                document.getElementById('chipId').textContent = data.chip_id;
                document.getElementById('flashSize').textContent = data.flash_size + ' KB';
            } catch (e) {
                console.error('Error updating status:', e);
            }
        }

        async function loadConfig() {
            try {
                const response = await fetch('/config');
                const data = await response.json();
                
                // Llenar formularios con config actual
                document.querySelector('[name="wifi_ssid"]').value = data.wifi_ssid || '';
                document.querySelector('[name="mqtt_server"]').value = data.mqtt_server || '';
                document.querySelector('[name="mqtt_port"]').value = data.mqtt_port || 1883;
                document.querySelector('[name="mqtt_user"]').value = data.mqtt_user || '';
                document.querySelector('[name="mqtt_topic"]').value = data.mqtt_topic || 'home/plug';
                document.querySelector('[name="device_name"]').value = data.device_name || 'SmartPlug';
                document.querySelector('[name="power_on_state"]').value = data.power_on_state || 0;
                document.getElementById('mqtt_enabled').checked = data.mqtt_enabled;
                document.getElementById('button_enabled').checked = data.button_enabled;
            } catch (e) {
                console.error('Error loading config:', e);
            }
        }

        async function sendCommand(cmd) {
            try {
                const response = await fetch(`/control?cmd=${cmd}`);
                const data = await response.json();
                updateStatus();
            } catch (e) {
                console.error('Error:', e);
            }
        }

        async function scanNetworks() {
            const list = document.getElementById('networkList');
            list.innerHTML = '<p>Scanning...</p>';
            
            try {
                const response = await fetch('/scan');
                const networks = await response.json();
                
                list.innerHTML = '<h3>Available Networks:</h3>';
                networks.forEach(net => {
                    list.innerHTML += `
                        <div style="padding: 5px; cursor: pointer;" 
                             onclick="document.querySelector('[name=wifi_ssid]').value='${net.ssid}'">
                            📶 ${net.ssid} (${net.rssi} dBm) ${net.secure ? '🔒' : ''}
                        </div>
                    `;
                });
            } catch (e) {
                list.innerHTML = '<p>Error scanning networks</p>';
            }
        }

        function formatUptime(seconds) {
            const days = Math.floor(seconds / 86400);
            const hours = Math.floor((seconds % 86400) / 3600);
            const minutes = Math.floor((seconds % 3600) / 60);
            const secs = seconds % 60;
            
            if (days > 0) {
                return `${days}d ${hours}h ${minutes}m`;
            } else if (hours > 0) {
                return `${hours}h ${minutes}m ${secs}s`;
            } else {
                return `${minutes}m ${secs}s`;
            }
        }

        // Manejo de formularios
        document.getElementById('wifiForm').addEventListener('submit', async (e) => {
            e.preventDefault();
            const formData = new FormData(e.target);
            const data = Object.fromEntries(formData);
            
            try {
                const response = await fetch('/save_wifi', {
                    method: 'POST',
                    headers: {'Content-Type': 'application/json'},
                    body: JSON.stringify(data)
                });
                
                if (response.ok) {
                    alert('WiFi settings saved! Restarting...');
                    setTimeout(() => window.location.reload(), 3000);
                }
            } catch (e) {
                alert('Error saving settings');
            }
        });

        document.getElementById('mqttForm').addEventListener('submit', async (e) => {
            e.preventDefault();
            const formData = new FormData(e.target);
            const data = Object.fromEntries(formData);
            data.mqtt_enabled = document.getElementById('mqtt_enabled').checked;
            
            try {
                const response = await fetch('/save_mqtt', {
                    method: 'POST',
                    headers: {'Content-Type': 'application/json'},
                    body: JSON.stringify(data)
                });
                
                if (response.ok) {
                    alert('MQTT settings saved!');
                    updateStatus();
                }
            } catch (e) {
                alert('Error saving settings');
            }
        });

        document.getElementById('systemForm').addEventListener('submit', async (e) => {
            e.preventDefault();
            const formData = new FormData(e.target);
            const data = Object.fromEntries(formData);
            data.button_enabled = document.getElementById('button_enabled').checked;
            
            try {
                const response = await fetch('/save_system', {
                    method: 'POST',
                    headers: {'Content-Type': 'application/json'},
                    body: JSON.stringify(data)
                });
                
                if (response.ok) {
                    alert('System settings saved!');
                }
            } catch (e) {
                alert('Error saving settings');
            }
        });

        async function restart() {
            if (confirm('Restart device?')) {
                await fetch('/restart');
                alert('Device restarting...');
            }
        }

        async function factoryReset() {
            if (confirm('This will erase all settings. Continue?')) {
                await fetch('/factory_reset');
                alert('Factory reset complete. Device restarting...');
            }
        }
    </script>
</body>
</html>
)rawliteral";

// ========== SETUP ==========
void setup() {
    Serial.begin(115200);
    delay(100);
    Serial.print("\n\n=== Smart Plug Custom Firmware v");
    Serial.print(FIRMWARE_VERSION);
    Serial.println(" ===");
    
    // Inicializar pines
    setupPins();
    
    // Cargar configuración
    loadConfig();
    
    // Verificar botón para entrar en modo config
    if (digitalRead(PIN_BUTTON) == LOW) {
        Serial.println("Button pressed - Entering config mode");
        startConfigMode();
    } else {
        // Intentar conectar WiFi
        if (strlen(config.wifi_ssid) > 0) {
            connectWiFi();
        } else {
            startConfigMode();
        }
    }
    
    // Configurar servidor web
    setupWebServer();
    
    // Configurar OTA
    setupOTA();
    
    // Configurar MQTT si está habilitado
    if (config.mqtt_enabled && WiFi.status() == WL_CONNECTED) {
        setupMQTT();
    }
    
    // Restaurar estado del relé
    restorePowerState();
}

// ========== LOOP PRINCIPAL ==========
void loop() {
    // Manejar servidor web
    server.handleClient();
    
    // Manejar DNS en modo AP
    if (configMode) {
        dnsServer.processNextRequest();
    }
    
    // Manejar OTA
    ArduinoOTA.handle();
    
    // Manejar MQTT
    if (config.mqtt_enabled && !configMode) {
        handleMQTT();
    }
    
    // Leer botón
    if (config.button_enabled) {
        handleButton();
    }
    
    // Verificar reconexión WiFi
    if (!configMode && millis() - lastWifiCheck > WIFI_CHECK_INTERVAL) {
        lastWifiCheck = millis();
        if (WiFi.status() != WL_CONNECTED) {
            Serial.println("WiFi connection lost. Reconnecting...");
            connectWiFi();
        }
    }

    // Actualizar uptime
    if (millis() - lastUptimeUpdate > UPTIME_UPDATE_INTERVAL) {
        lastUptimeUpdate = millis();
        uptimeSeconds++;
    }
    
    // Reiniciar si es necesario
    if (shouldRestart) {
        delay(1000);
        ESP.restart();
    }
}

// ========== FUNCIONES DE CONFIGURACIÓN ==========
void setupPins() {
    pinMode(PIN_RELAY, OUTPUT);
    pinMode(PIN_LED, OUTPUT);
    pinMode(PIN_LED_LINK, OUTPUT);
    pinMode(PIN_BUTTON, INPUT_PULLUP);
    
    digitalWrite(PIN_RELAY, LOW);
    digitalWrite(PIN_LED, HIGH);  // LED invertido
    digitalWrite(PIN_LED_LINK, HIGH);  // LED invertido
}

void loadConfig() {
    EEPROM.begin(sizeof(config));
    EEPROM.get(0, config);
    
    // Verificar si la EEPROM tiene datos válidos
    if (String(config.magic) != "CFG") {
        Serial.println("Invalid config, loading defaults");
        setDefaultConfig();
        saveConfig();
    } else {
        Serial.println("Config loaded from EEPROM");
    }
}

void setDefaultConfig() {
    safeCopy(config.magic, CONFIG_MAGIC, sizeof(config.magic));
    config.wifi_ssid[0] = '\0';
    config.wifi_pass[0] = '\0';
    config.mqtt_server[0] = '\0';
    config.mqtt_port = 1883;
    config.mqtt_user[0] = '\0';
    config.mqtt_pass[0] = '\0';
    safeCopy(config.device_name, "SmartPlug", sizeof(config.device_name));
    safeCopy(config.mqtt_topic, "home/plug", sizeof(config.mqtt_topic));
    config.mqtt_enabled = false;
    config.power_on_state = POWER_STATE_ALWAYS_OFF;
    config.button_enabled = true;
}

void saveConfig() {
    EEPROM.put(0, config);
    EEPROM.commit();
    Serial.println("Config saved to EEPROM");
}

// ========== MODO CONFIGURACIÓN AP ==========
void startConfigMode() {
    configMode = true;
    Serial.println("Starting Config Mode");
    
    // Crear AP
    WiFi.mode(WIFI_AP);
    WiFi.softAP(AP_SSID, AP_PASS);
    
    IPAddress IP = WiFi.softAPIP();
    Serial.print("AP IP: ");
    Serial.println(IP);
    
    // Iniciar servidor DNS para captive portal
    dnsServer.start(53, "*", IP);
    
    // LED indicando modo config
    digitalWrite(PIN_LED_LINK, LOW);  // Encendido fijo
}

// ========== CONEXIÓN WIFI ==========
void connectWiFi() {
    Serial.print("Connecting to WiFi: ");
    Serial.println(config.wifi_ssid);

    WiFi.mode(WIFI_STA);
    WiFi.begin(config.wifi_ssid, config.wifi_pass);

    int attempts = 0;
    while (WiFi.status() != WL_CONNECTED && attempts < WIFI_CONNECT_TIMEOUT) {
        delay(500);
        Serial.print(".");
        digitalWrite(PIN_LED_LINK, !digitalRead(PIN_LED_LINK));
        attempts++;
    }

    if (WiFi.status() == WL_CONNECTED) {
        Serial.println("\nWiFi connected!");
        Serial.print("IP: ");
        Serial.println(WiFi.localIP());
        digitalWrite(PIN_LED_LINK, LOW);  // LED encendido
        configMode = false;

        // Configurar mDNS
        if (MDNS.begin(config.device_name)) {
            Serial.println("mDNS responder started");
        }
    } else {
        Serial.println("\nWiFi connection failed!");
        startConfigMode();
    }
}

// ========== SERVIDOR WEB ==========
void setupWebServer() {
    server.on("/", handleRoot);
    server.on("/status", handleStatus);
    server.on("/config", handleConfig);
    server.on("/control", handleControl);
    server.on("/scan", handleScan);
    server.on("/save_wifi", HTTP_POST, handleSaveWifi);
    server.on("/save_mqtt", HTTP_POST, handleSaveMqtt);
    server.on("/save_system", HTTP_POST, handleSaveSystem);
    server.on("/restart", handleRestart);
    server.on("/factory_reset", handleFactoryReset);
    server.onNotFound(handleRoot);  // Captive portal

    server.begin();
    Serial.println("Web server started");
}

// Handler: Página principal
void handleRoot() {
    server.send(200, "text/html", CONFIG_HTML);
}

// Handler: Estado del dispositivo
void handleStatus() {
    StaticJsonDocument<JSON_BUFFER_MEDIUM> doc;

    bool wifiConnected = (WiFi.status() == WL_CONNECTED);
    doc["wifi_connected"] = wifiConnected;
    doc["wifi_ssid"] = wifiConnected ? WiFi.SSID() : "";
    doc["ip"] = wifiConnected ? WiFi.localIP().toString() : "";
    doc["rssi"] = wifiConnected ? WiFi.RSSI() : 0;
    doc["mqtt_connected"] = mqttClient.connected();
    doc["relay_state"] = relayState;
    doc["uptime"] = uptimeSeconds;
    doc["device_name"] = config.device_name;
    doc["free_heap"] = ESP.getFreeHeap();
    doc["chip_id"] = ESP.getChipId();
    doc["flash_size"] = ESP.getFlashChipSize() / 1024;

    String response;
    serializeJson(doc, response);
    server.send(200, "application/json", response);
}

// Handler: Configuración actual
void handleConfig() {
    StaticJsonDocument<JSON_BUFFER_MEDIUM> doc;
    doc["wifi_ssid"] = config.wifi_ssid;
    doc["mqtt_server"] = config.mqtt_server;
    doc["mqtt_port"] = config.mqtt_port;
    doc["mqtt_user"] = config.mqtt_user;
    doc["mqtt_topic"] = config.mqtt_topic;
    doc["mqtt_enabled"] = config.mqtt_enabled;
    doc["device_name"] = config.device_name;
    doc["power_on_state"] = config.power_on_state;
    doc["button_enabled"] = config.button_enabled;

    String response;
    serializeJson(doc, response);
    server.send(200, "application/json", response);
}

// Handler: Control del relé
void handleControl() {
    String cmd = server.arg("cmd");

    if (cmd == "on") {
        setRelay(true);
    } else if (cmd == "off") {
        setRelay(false);
    } else if (cmd == "toggle") {
        setRelay(!relayState);
    }

    StaticJsonDocument<JSON_BUFFER_SMALL> doc;
    doc["success"] = true;
    doc["state"] = relayState;

    String response;
    serializeJson(doc, response);
    server.send(200, "application/json", response);
}

// Handler: Escanear redes WiFi
void handleScan() {
    int n = WiFi.scanNetworks();
    StaticJsonDocument<JSON_BUFFER_LARGE> doc;
    JsonArray networks = doc.to<JsonArray>();

    for (int i = 0; i < n; i++) {
        JsonObject net = networks.createNestedObject();
        net["ssid"] = WiFi.SSID(i);
        net["rssi"] = WiFi.RSSI(i);
        net["secure"] = (WiFi.encryptionType(i) != ENC_TYPE_NONE);
    }

    String response;
    serializeJson(doc, response);
    server.send(200, "application/json", response);
}

// Handler: Guardar configuración WiFi
void handleSaveWifi() {
    StaticJsonDocument<JSON_BUFFER_SMALL> doc;
    DeserializationError error = deserializeJson(doc, server.arg("plain"));

    if (error) {
        server.send(400, "application/json", "{\"success\":false,\"error\":\"Invalid JSON\"}");
        return;
    }

    const char* ssid = doc["wifi_ssid"] | "";
    const char* pass = doc["wifi_pass"] | "";

    safeCopy(config.wifi_ssid, ssid, sizeof(config.wifi_ssid));
    safeCopy(config.wifi_pass, pass, sizeof(config.wifi_pass));
    saveConfig();

    server.send(200, "application/json", "{\"success\":true}");
    shouldRestart = true;
}

// Handler: Guardar configuración MQTT
void handleSaveMqtt() {
    StaticJsonDocument<JSON_BUFFER_MEDIUM> doc;
    DeserializationError error = deserializeJson(doc, server.arg("plain"));

    if (error) {
        server.send(400, "application/json", "{\"success\":false,\"error\":\"Invalid JSON\"}");
        return;
    }

    safeCopy(config.mqtt_server, doc["mqtt_server"] | "", sizeof(config.mqtt_server));
    config.mqtt_port = doc["mqtt_port"] | 1883;
    safeCopy(config.mqtt_user, doc["mqtt_user"] | "", sizeof(config.mqtt_user));
    safeCopy(config.mqtt_pass, doc["mqtt_pass"] | "", sizeof(config.mqtt_pass));
    safeCopy(config.mqtt_topic, doc["mqtt_topic"] | "home/plug", sizeof(config.mqtt_topic));
    config.mqtt_enabled = doc["mqtt_enabled"] | false;
    saveConfig();

    if (config.mqtt_enabled) {
        setupMQTT();
    }

    server.send(200, "application/json", "{\"success\":true}");
}

// Handler: Guardar configuración del sistema
void handleSaveSystem() {
    StaticJsonDocument<JSON_BUFFER_SMALL> doc;
    DeserializationError error = deserializeJson(doc, server.arg("plain"));

    if (error) {
        server.send(400, "application/json", "{\"success\":false,\"error\":\"Invalid JSON\"}");
        return;
    }

    safeCopy(config.device_name, doc["device_name"] | "SmartPlug", sizeof(config.device_name));
    config.power_on_state = doc["power_on_state"] | POWER_STATE_ALWAYS_OFF;
    config.button_enabled = doc["button_enabled"] | true;
    saveConfig();

    server.send(200, "application/json", "{\"success\":true}");
}

// Handler: Reiniciar dispositivo
void handleRestart() {
    server.send(200, "application/json", "{\"success\":true}");
    shouldRestart = true;
}

// Handler: Reset de fábrica
void handleFactoryReset() {
    setDefaultConfig();
    saveConfig();
    server.send(200, "application/json", "{\"success\":true}");
    shouldRestart = true;
}

// ========== MQTT ==========
void setupMQTT() {
    if (strlen(config.mqtt_server) > 0) {
        mqttClient.setServer(config.mqtt_server, config.mqtt_port);
        mqttClient.setCallback(mqttCallback);
        connectMQTT();
    }
}

void connectMQTT() {
    if (!mqttClient.connected() && strlen(config.mqtt_server) > 0) {
        Serial.print("Connecting to MQTT...");

        String clientId = String(config.device_name) + "_" + String(ESP.getChipId());
        String willTopic = getMqttTopic(MQTT_TOPIC_STATUS);

        bool connected = false;
        if (strlen(config.mqtt_user) > 0) {
            connected = mqttClient.connect(clientId.c_str(),
                                          config.mqtt_user,
                                          config.mqtt_pass,
                                          willTopic.c_str(),
                                          0, true, "offline");
        } else {
            connected = mqttClient.connect(clientId.c_str(),
                                          willTopic.c_str(),
                                          0, true, "offline");
        }

        if (connected) {
            Serial.println(" connected!");

            // Publicar estado online
            mqttClient.publish(willTopic.c_str(), "online", true);

            // Suscribirse a comandos
            String cmdTopic = getMqttTopic(MQTT_TOPIC_SET);
            mqttClient.subscribe(cmdTopic.c_str());

            // Publicar estado actual
            publishMQTTState();

            // Publicar auto-discovery para Home Assistant
            publishHomeAssistantDiscovery();
        } else {
            Serial.print(" failed, rc=");
            Serial.println(mqttClient.state());
        }
    }
}

void handleMQTT() {
    if (!mqttClient.connected()) {
        if (millis() - lastMqttReconnect > MQTT_RECONNECT_INTERVAL) {
            lastMqttReconnect = millis();
            connectMQTT();
        }
    } else {
        mqttClient.loop();
    }
}

void mqttCallback(char* topic, byte* payload, unsigned int length) {
    String message;
    for (int i = 0; i < length; i++) {
        message += (char)payload[i];
    }
    
    Serial.print("MQTT message: ");
    Serial.println(message);
    
    if (message == "ON" || message == "1") {
        setRelay(true);
    } else if (message == "OFF" || message == "0") {
        setRelay(false);
    } else if (message == "TOGGLE") {
        setRelay(!relayState);
    }
}

void publishMQTTState() {
    if (!mqttClient.connected()) return;

    String stateTopic = getMqttTopic(MQTT_TOPIC_STATE);
    mqttClient.publish(stateTopic.c_str(), relayState ? "ON" : "OFF", true);

    // Publicar JSON con más información
    StaticJsonDocument<JSON_BUFFER_SMALL> doc;
    doc["state"] = relayState ? "ON" : "OFF";
    doc["ip"] = WiFi.localIP().toString();
    doc["rssi"] = WiFi.RSSI();
    doc["uptime"] = uptimeSeconds;

    String infoTopic = getMqttTopic(MQTT_TOPIC_INFO);
    String info;
    serializeJson(doc, info);
    mqttClient.publish(infoTopic.c_str(), info.c_str());
}

void publishHomeAssistantDiscovery() {
    if (!mqttClient.connected()) return;

    StaticJsonDocument<JSON_BUFFER_MEDIUM> doc;
    String deviceId = String(config.device_name) + "_" + String(ESP.getChipId());

    doc["name"] = config.device_name;
    doc["unique_id"] = deviceId;
    doc["command_topic"] = getMqttTopic(MQTT_TOPIC_SET);
    doc["state_topic"] = getMqttTopic(MQTT_TOPIC_STATE);
    doc["availability_topic"] = getMqttTopic(MQTT_TOPIC_STATUS);
    doc["payload_on"] = "ON";
    doc["payload_off"] = "OFF";

    JsonObject device = doc.createNestedObject("device");
    device["identifiers"][0] = deviceId;
    device["name"] = config.device_name;
    device["model"] = "Custom Smart Plug";
    device["manufacturer"] = "DIY";
    device["sw_version"] = FIRMWARE_VERSION;

    String discoveryTopic = String(MQTT_HOMEASSISTANT_PREFIX) + deviceId + MQTT_HOMEASSISTANT_SUFFIX;
    String payload;
    serializeJson(doc, payload);

    mqttClient.publish(discoveryTopic.c_str(), payload.c_str(), true);
}

// ========== CONTROL DEL RELÉ ==========
void setRelay(bool state) {
    relayState = state;
    digitalWrite(PIN_RELAY, state ? HIGH : LOW);
    digitalWrite(PIN_LED, state ? LOW : HIGH);  // LED invertido

    Serial.print("Relay: ");
    Serial.println(state ? "ON" : "OFF");

    // Guardar último estado si está configurado
    if (config.power_on_state == POWER_STATE_LAST) {
        EEPROM.write(sizeof(config), state);
        EEPROM.commit();
    }

    // Publicar estado MQTT
    publishMQTTState();
}

void restorePowerState() {
    switch (config.power_on_state) {
        case POWER_STATE_ALWAYS_OFF:
            setRelay(false);
            break;
        case POWER_STATE_ALWAYS_ON:
            setRelay(true);
            break;
        case POWER_STATE_LAST: {
            bool lastState = EEPROM.read(sizeof(config));
            setRelay(lastState);
            break;
        }
        default:
            setRelay(false);
            break;
    }
}

// ========== BOTÓN FÍSICO ==========
void handleButton() {
    bool buttonState = digitalRead(PIN_BUTTON);

    if (buttonState != lastButtonState) {
        lastDebounce = millis();
    }

    if ((millis() - lastDebounce) > BUTTON_DEBOUNCE_TIME) {
        if (buttonState == LOW && lastButtonState == HIGH) {
            // Botón presionado
            setRelay(!relayState);
        }
    }

    lastButtonState = buttonState;
}

// ========== OTA ==========
void setupOTA() {
    ArduinoOTA.setHostname(config.device_name);
    
    ArduinoOTA.onStart([]() {
        Serial.println("Starting OTA update...");
    });
    
    ArduinoOTA.onEnd([]() {
        Serial.println("\nOTA update complete!");
    });
    
    ArduinoOTA.onProgress([](unsigned int progress, unsigned int total) {
        Serial.printf("Progress: %u%%\r", (progress / (total / 100)));
    });
    
    ArduinoOTA.onError([](ota_error_t error) {
        Serial.printf("Error[%u]: ", error);
    });
    
    ArduinoOTA.begin();
}
