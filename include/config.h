/**
 * SmartPlug Configuration
 *
 * @file config.h
 * @author Jaro Marval <jampgold@gmail.com>
 * @brief Configuración centralizada del firmware SmartPlug
 * @version 1.0.1
 * @date 2025
 *
 * @copyright Copyright (c) 2025 Jaro Marval
 * @license MIT License
 *
 * Repository: https://github.com/Jamp/smartplug
 */

#ifndef CONFIG_H
#define CONFIG_H

// ========== VERSION ==========
#define FIRMWARE_VERSION "1.0.1"

// ========== CONFIGURACIÓN DE PINES ==========
#define PIN_RELAY 5        // GPIO5 - Relé
#define PIN_LED 4          // GPIO4 - LED (invertido)
#define PIN_BUTTON 0       // GPIO0 - Botón
#define PIN_LED_LINK 13    // GPIO13 - LED WiFi

// ========== CONFIGURACIÓN AP ==========
#define AP_SSID "SmartPlug-Setup"
#define AP_PASS "12345678"

// ========== TIMEOUTS Y DELAYS ==========
#define WIFI_CONNECT_TIMEOUT 20        // Intentos de conexión WiFi
#define WIFI_CHECK_INTERVAL 30000      // Verificar WiFi cada 30s
#define MQTT_RECONNECT_INTERVAL 10000  // Reintentar MQTT cada 10s
#define BUTTON_DEBOUNCE_TIME 50        // Debounce del botón en ms
#define UPTIME_UPDATE_INTERVAL 1000    // Actualizar uptime cada 1s

// ========== TAMAÑOS DE BUFFER ==========
#define JSON_BUFFER_SMALL 256
#define JSON_BUFFER_MEDIUM 512
#define JSON_BUFFER_LARGE 2048

// ========== VALIDACIÓN DE STRINGS ==========
#define MAX_SSID_LENGTH 31
#define MAX_PASSWORD_LENGTH 63
#define MAX_MQTT_SERVER_LENGTH 39
#define MAX_MQTT_USER_LENGTH 31
#define MAX_MQTT_PASS_LENGTH 31
#define MAX_DEVICE_NAME_LENGTH 31
#define MAX_MQTT_TOPIC_LENGTH 63

// ========== MQTT TOPICS ==========
#define MQTT_TOPIC_SET "/set"
#define MQTT_TOPIC_STATE "/state"
#define MQTT_TOPIC_STATUS "/status"
#define MQTT_TOPIC_INFO "/info"
#define MQTT_HOMEASSISTANT_PREFIX "homeassistant/switch/"
#define MQTT_HOMEASSISTANT_SUFFIX "/config"

// ========== ESTADOS DE ENCENDIDO ==========
enum PowerOnState {
    POWER_STATE_ALWAYS_OFF = 0,
    POWER_STATE_ALWAYS_ON = 1,
    POWER_STATE_LAST = 2
};

// ========== MAGIC NUMBER PARA EEPROM ==========
#define CONFIG_MAGIC "CFG"

#endif // CONFIG_H
