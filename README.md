# SmartPlug - Control de Enchufe Inteligente con ESP8266

Firmware completo para enchufe inteligente basado en ESP8266EX con interfaz web moderna, integración MQTT, Home Assistant, OTA y modo de configuración por portal cautivo.

![Version](https://img.shields.io/badge/version-1.0.1-blue)
![License](https://img.shields.io/badge/license-MIT-green)
![Platform](https://img.shields.io/badge/platform-ESP8266-orange)

## Características Principales

### Control y Conectividad
- ✅ **Portal Cautivo**: Configuración WiFi mediante Access Point (SmartPlug-Setup)
- ✅ **Interfaz Web Moderna**: Panel de control responsive con diseño profesional
- ✅ **API REST**: Endpoints para integración con otros sistemas
- ✅ **MQTT**: Publicación de estado y suscripción a comandos
- ✅ **Home Assistant**: Auto-discovery para integración automática
- ✅ **mDNS**: Acceso mediante nombre (smartplug.local)
- ✅ **OTA**: Actualización de firmware por WiFi

### Funcionalidades
- ✅ **Control de Relé**: Encendido/Apagado/Toggle mediante web, API, MQTT o botón físico
- ✅ **Botón Físico**: Control manual con debounce
- ✅ **LEDs Indicadores**: Estado del relé y conexión WiFi
- ✅ **Persistencia**: Configuración y último estado guardados en EEPROM
- ✅ **Reconexión Automática**: WiFi y MQTT con reintentos inteligentes
- ✅ **Monitoreo**: Uptime, RSSI, memoria libre, estado de conexiones

### Configuración Flexible
- ✅ **Estado al Encender**: Siempre OFF, Siempre ON, o Último Estado
- ✅ **Botón Configurable**: Habilitar/deshabilitar control físico
- ✅ **MQTT Opcional**: Funciona con o sin broker MQTT
- ✅ **Escaneo de Redes**: Lista de redes WiFi disponibles

## Hardware Requerido

### Componentes Básicos
- **Microcontrolador**: ESP8266 (ESP-01, ESP12E, NodeMCU, Wemos D1 Mini, etc.)
- **Relé**: Módulo de relé 5V/10A (recomendado: con optoacoplador)
- **Fuente de Alimentación**: 5V/1A mínimo (Hi-Link HLK-PM01 recomendado)
- **Botón**: Pulsador NO (Normally Open)
- **LEDs**: 2x LEDs (opcional, para indicadores visuales)

### Conexiones de Pines

```
┌─────────────────────────────────────────────┐
│ ESP8266 GPIO5 (D1)  → Señal del relé        │
│ ESP8266 GPIO4 (D2)  → LED estado relé (-)   │
│ ESP8266 GPIO13 (D7) → LED estado WiFi (-)   │
│ ESP8266 GPIO0 (D3)  → Botón físico (GND)    │
│                                              │
│ ESP8266 GND → GND común                     │
│ ESP8266 VCC → 3.3V                          │
└─────────────────────────────────────────────┘

Nota: Los LEDs son invertidos (LOW = encendido)
```

### Esquema de Conexión

```
        ESP8266
     ┌───────────┐
     │   GPIO5   │──────► Relé (señal)
     │   GPIO4   │──────► LED1 (-)
     │   GPIO13  │──────► LED2 (-)
     │   GPIO0   │──────► Botón → GND
     │           │
     │   GND     │──────► GND común
     │   3V3     │──────► 3.3V
     └───────────┘
```

## Configuración del Proyecto

### 1. Clonar el Repositorio

```bash
git clone https://github.com/Jamp/smartplug.git
cd smartplug
```

### 2. Ajustar Configuración (Opcional)

Editar `include/config.h` para personalizar:

```cpp
// Pines del hardware
#define PIN_RELAY 5        // GPIO del relé
#define PIN_LED 4          // GPIO LED estado
#define PIN_LED_LINK 13    // GPIO LED WiFi
#define PIN_BUTTON 0       // GPIO botón

// Credenciales del AP de configuración
#define AP_SSID "SmartPlug-Setup"
#define AP_PASS "12345678"

// Timeouts y configuración
#define WIFI_CONNECT_TIMEOUT 20        // Intentos de conexión WiFi
#define WIFI_CHECK_INTERVAL 30000      // Reconexión WiFi (ms)
#define MQTT_RECONNECT_INTERVAL 10000  // Reconexión MQTT (ms)
```

### 3. Compilar y Cargar

```bash
# Instalar dependencias (primera vez)
pio pkg install

# Compilar el proyecto
pio run

# Cargar al ESP8266 (vía USB)
pio run --target upload

# Monitorear puerto serial
pio device monitor --baud 115200
```

## Uso del Dispositivo

### Primera Configuración

1. **Encender el dispositivo** → Se crea un Access Point "SmartPlug-Setup"
2. **Conectar al WiFi** "SmartPlug-Setup" (contraseña: 12345678)
3. **Portal automático** → Se abre automáticamente (o ir a http://192.168.4.1)
4. **Configurar WiFi** → Pestaña "WiFi", escanear redes y guardar credenciales
5. **Configurar MQTT** (opcional) → Pestaña "MQTT", ingresar datos del broker
6. **Guardar y reiniciar** → El dispositivo se conectará a tu red WiFi

### Acceso a la Interfaz Web

Una vez conectado a tu red WiFi:

```
http://[IP_DEL_ESP8266]
o
http://smartplug.local  (si mDNS funciona en tu red)
```

La IP se muestra en el monitor serial durante el arranque.

### Interfaz Web - Pestañas

#### 🎛️ Control
- Botones ON/OFF/Toggle
- Estado actual del relé
- Información rápida (IP, RSSI, nombre del dispositivo)

#### 📡 WiFi
- Configuración de red WiFi
- Escaneo de redes disponibles
- Selección rápida desde lista

#### 📨 MQTT
- Habilitar/deshabilitar MQTT
- Configuración de broker (IP, puerto, credenciales)
- Topic base personalizable

#### ⚙️ System
- Nombre del dispositivo
- Estado al encender (OFF/ON/Último estado)
- Habilitar/deshabilitar botón físico
- Reiniciar dispositivo
- Reset de fábrica
- Información del sistema (Heap, Chip ID, Flash)

## API REST

### Endpoints Disponibles

#### Control del Relé

```bash
# Encender el relé
curl http://[IP]/control?cmd=on

# Apagar el relé
curl http://[IP]/control?cmd=off

# Alternar estado
curl http://[IP]/control?cmd=toggle
```

**Respuesta:**
```json
{
  "success": true,
  "state": true
}
```

#### Estado del Dispositivo

```bash
curl http://[IP]/status
```

**Respuesta:**
```json
{
  "wifi_connected": true,
  "wifi_ssid": "MiRedWiFi",
  "ip": "192.168.1.100",
  "rssi": -45,
  "mqtt_connected": true,
  "relay_state": true,
  "uptime": 3600,
  "device_name": "SmartPlug",
  "free_heap": 35248,
  "chip_id": 12345678,
  "flash_size": 1024
}
```

#### Configuración Actual

```bash
curl http://[IP]/config
```

#### Escanear Redes WiFi

```bash
curl http://[IP]/scan
```

**Respuesta:**
```json
[
  {
    "ssid": "MiRedWiFi",
    "rssi": -45,
    "secure": true
  },
  {
    "ssid": "RedeVecino",
    "rssi": -78,
    "secure": true
  }
]
```

#### Guardar Configuraciones (POST)

```bash
# Guardar WiFi
curl -X POST http://[IP]/save_wifi \
  -H "Content-Type: application/json" \
  -d '{"wifi_ssid":"MiRed","wifi_pass":"contraseña"}'

# Guardar MQTT
curl -X POST http://[IP]/save_mqtt \
  -H "Content-Type: application/json" \
  -d '{
    "mqtt_server":"192.168.1.10",
    "mqtt_port":1883,
    "mqtt_enabled":true,
    "mqtt_topic":"home/plug"
  }'

# Guardar sistema
curl -X POST http://[IP]/save_system \
  -H "Content-Type: application/json" \
  -d '{
    "device_name":"Enchufe Sala",
    "power_on_state":2,
    "button_enabled":true
  }'
```

#### Otras Acciones

```bash
# Reiniciar dispositivo
curl http://[IP]/restart

# Reset de fábrica
curl http://[IP]/factory_reset
```

## Integración MQTT

### Topics

El dispositivo usa un topic base configurable (por defecto: `home/plug`):

```
home/plug/set        → Comandos (suscrito)
home/plug/state      → Estado del relé (publicado)
home/plug/status     → Online/Offline (LWT)
home/plug/info       → Información detallada (JSON)
```

### Comandos MQTT

```bash
# Encender
mosquitto_pub -h [BROKER_IP] -t "home/plug/set" -m "ON"

# Apagar
mosquitto_pub -h [BROKER_IP] -t "home/plug/set" -m "OFF"

# Alternar
mosquitto_pub -h [BROKER_IP] -t "home/plug/set" -m "TOGGLE"

# También acepta: "1", "0"
```

### Estado Publicado

```bash
# Estado simple
mosquitto_sub -h [BROKER_IP] -t "home/plug/state"
# Respuesta: "ON" o "OFF"

# Información detallada
mosquitto_sub -h [BROKER_IP] -t "home/plug/info"
```

**Respuesta info:**
```json
{
  "state": "ON",
  "ip": "192.168.1.100",
  "rssi": -45,
  "uptime": 3600
}
```

## Integración con Home Assistant

### Auto-Discovery

El dispositivo se detecta automáticamente en Home Assistant si tienes MQTT configurado.

Topic de discovery:
```
homeassistant/switch/[DEVICE_ID]/config
```

### Configuración Manual (YAML)

Si prefieres configuración manual:

```yaml
mqtt:
  switch:
    - name: "Enchufe Inteligente"
      unique_id: "smartplug_sala"
      state_topic: "home/plug/state"
      command_topic: "home/plug/set"
      availability_topic: "home/plug/status"
      payload_on: "ON"
      payload_off: "OFF"
      state_on: "ON"
      state_off: "OFF"
      optimistic: false
      qos: 0
      retain: true
```

### Automatizaciones Ejemplo

```yaml
# Encender al atardecer
automation:
  - alias: "Encender lámpara al atardecer"
    trigger:
      platform: sun
      event: sunset
    action:
      service: switch.turn_on
      target:
        entity_id: switch.enchufe_inteligente

# Apagar si nadie está en casa
automation:
  - alias: "Apagar si casa vacía"
    trigger:
      platform: state
      entity_id: group.all_persons
      to: "not_home"
    action:
      service: switch.turn_off
      target:
        entity_id: switch.enchufe_inteligente
```

## Actualización OTA (Over-The-Air)

### Vía PlatformIO

```bash
# Actualizar por WiFi (requiere conocer la IP)
pio run --target upload --upload-port [IP_DEL_ESP8266]
```

### Vía ArduinoIDE

1. Herramientas → Puerto → [Nombre del dispositivo] at [IP]
2. Cargar como habitualmente

### Configuración OTA Segura (Opcional)

Editar `src/main.cpp` y agregar en `setupOTA()`:

```cpp
ArduinoOTA.setPassword("tu_contraseña_segura");
```

## Modo de Recuperación

Si pierdes las credenciales WiFi o necesitas reconfigurar:

**Método 1: Botón durante arranque**
1. Mantén presionado el botón físico
2. Enciende el dispositivo
3. Suelta el botón después de 3 segundos
4. El dispositivo entra en modo AP

**Método 2: Reset de fábrica**
1. Accede a la interfaz web
2. Pestaña "System"
3. Clic en "Factory Reset"

## Estructura del Proyecto

```
smartplug/
├── include/
│   └── config.h           # Configuración centralizada
├── src/
│   └── main.cpp           # Código principal refactorizado
├── lib/                   # Librerías personalizadas (vacío)
├── test/                  # Tests unitarios (vacío)
├── platformio.ini         # Configuración PlatformIO
└── README.md              # Este archivo
```

## Dependencias

Las siguientes librerías se instalan automáticamente:

```ini
ESP8266WiFi           # WiFi para ESP8266
ESP8266WebServer      # Servidor web
ESP8266mDNS           # Resolución de nombres .local
PubSubClient @ ^2.8   # Cliente MQTT
ArduinoJson @ ^7.0    # Serialización JSON
ArduinoOTA            # Actualización por WiFi
DNSServer             # Portal cautivo
EEPROM                # Almacenamiento persistente
```

## Solución de Problemas

### El dispositivo no se conecta a WiFi

1. Verifica las credenciales en la configuración
2. Asegúrate de que la red sea 2.4GHz (ESP8266 no soporta 5GHz)
3. Revisa que el SSID y contraseña no tengan caracteres especiales problemáticos
4. Intenta un reset de fábrica

### No puedo acceder a la interfaz web

1. Verifica la IP en el monitor serial
2. Asegúrate de estar en la misma red WiFi
3. Intenta con `http://smartplug.local` (si mDNS funciona)
4. Deshabilita el firewall temporalmente para probar
5. Intenta desde otro dispositivo

### MQTT no se conecta

1. Verifica que el broker MQTT esté funcionando
2. Comprueba IP y puerto del broker
3. Verifica usuario/contraseña si el broker requiere autenticación
4. Revisa los logs en el monitor serial
5. Asegúrate de que no haya firewall bloqueando el puerto 1883

### El relé no responde

1. Verifica las conexiones físicas
2. Comprueba que el pin del relé sea el correcto en `config.h`
3. Algunos relés trabajan con lógica invertida (probar cambiar HIGH/LOW)
4. Verifica la alimentación del relé (5V suficiente)

### Consumo de memoria alto

```bash
# Ver uso de memoria durante compilación
pio run -v

# Optimizaciones posibles:
# - Reducir tamaños de buffers JSON en config.h
# - Minimizar el HTML (remover espacios/comentarios)
# - Deshabilitar características no usadas
```

### Reset continuo / Watchdog Timer

1. Problema típico de consumo de corriente
2. Usa una fuente de alimentación de al menos 1A
3. Agrega capacitor de 100-470µF en la alimentación del ESP8266
4. Verifica que el relé no esté consumiendo demasiado

## Mejoras Futuras Planificadas

- [ ] Medición de consumo eléctrico (con sensor PZEM-004T)
- [ ] Programación de horarios (scheduler)
- [ ] Múltiples temporizadores
- [ ] Estadísticas de uso
- [ ] Gráficas de consumo histórico
- [ ] Integración con Alexa/Google Home
- [ ] Modo vacaciones (encendido aleatorio)
- [ ] Protección por contraseña web
- [ ] Notificaciones push

## Seguridad Implementada

- ✅ **Validación de inputs**: Todos los datos recibidos son validados
- ✅ **Buffer overflow protection**: Uso de `safeCopy()` en lugar de `strcpy()`
- ✅ **Error handling**: Manejo de errores en deserialización JSON
- ✅ **Valores por defecto**: Protección contra valores nulos
- ✅ **Límites definidos**: Constantes para tamaños máximos de strings

### Recomendaciones de Seguridad

1. **Cambiar contraseña del AP**: Editar `AP_PASS` en `config.h`
2. **No exponer a Internet**: Mantener el dispositivo en red local
3. **Usar MQTT con autenticación**: Configurar usuario/contraseña en el broker
4. **Actualizar regularmente**: Mantener el firmware actualizado
5. **Red separada IoT**: Considera usar una VLAN para dispositivos IoT

## Contribuir

Las contribuciones son bienvenidas. Por favor:

1. Fork el proyecto desde [https://github.com/Jamp/smartplug](https://github.com/Jamp/smartplug)
2. Crea una rama para tu feature (`git checkout -b feature/AmazingFeature`)
3. Commit tus cambios (`git commit -m 'Add some AmazingFeature'`)
4. Push a la rama (`git push origin feature/AmazingFeature`)
5. Abre un Pull Request

## Licencia

Este proyecto está bajo la Licencia MIT. Ver el archivo `LICENSE` para más detalles.

## Créditos

- **Desarrollo**: Jaro Marval <jampgold@gmail.com>
- **Librerías**: ESP8266 Community, PubSubClient, ArduinoJson
- **Inspiración**: Tasmota, ESPHome

## Contacto

- Issues: [GitHub Issues](https://github.com/Jamp/smartplug/issues)
- Email: jampgold@gmail.com
- Documentación: [Wiki del Proyecto](https://github.com/Jamp/smartplug/wiki)

---

**Nota**: Este proyecto es para uso educativo y personal. Trabajar con corriente alterna (110V/220V) puede ser peligroso. Si no tienes experiencia con instalaciones eléctricas, consulta con un electricista profesional.
