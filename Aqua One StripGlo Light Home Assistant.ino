#include <DFRobot_GP8XXX.h>
#include <WiFi.h>
#include <ArduinoHA.h>

#define ssid "wifi"         // Change this to your WiFi SSID
#define password "password"  // Change this to your WiFi password

#define BROKER_ADDR     IPAddress(10,0,0,4)
#define PORT            1883
#define BROKER_USERNAME     "Username" // replace with your credentials
#define BROKER_PASSWORD     "Password"

#define WL_MAC_ADDR_LENGTH 3

double THRESHOLD = 120;
double MAX_THRESHOLD = (1 << 8) - 1;
double THRESHOLD_DIFFERENCE = MAX_THRESHOLD - THRESHOLD;
double THRESHOLD_STEPS = THRESHOLD_DIFFERENCE/MAX_THRESHOLD;
double THRESHOLD_WAIT =  100;//*(1/THRESHOLD_STEPS)

volatile unsigned long currentMillis = 0;


typedef struct _LightMode{
  unsigned long StartTime = 0;
  double CurrentBrightness = 0;
  double DesiredBrightness = 0;
  double LastDesiredBrightness = MAX_THRESHOLD;
} LightMode;
//Output the IO port.
int pwmPin = 3;
DFRobot_GP8101S GP8101S(pwmPin);
LightMode TankLight = {};



byte mac[] = {0x00, 0x10, 0xFA, 0x6E, 0x38, 0x3E};

WiFiClient client;
HADevice device(mac, sizeof(mac));
HAMqtt mqtt(client, device);

// HALight::BrightnessFeature enables support for setting brightness of the light.
// HALight::ColorTemperatureFeature enables support for setting color temperature of the light.
// Both features are optional and you can remove them if they're not needed.
// "prettyLight" is unique ID of the light. You should define your own ID.
HALight light("AQTankLight", HALight::BrightnessFeature);

char ShouldWater(const char* data){
  uint16_t length = strlen(data);
  bool Start = false;
  const char name[] =  "Brightness";
  uint8_t nameLength = 10;
  uint8_t FindPos = 0;
  int i;
  for (i =0; i < length; i++){
    Serial.print(data[i]);
    if ((data[i] == '/') && (!Start) && (FindPos == nameLength)){
      Start = true;
    }
    if ((Start) && (data[i] != '/')){
      Serial.println("Finding sign");
      Serial.println("what is level");
      Serial.println(data[i]=='9');
        if('0' == data[i]){
          Serial.println('Set mib');
          TankLight.DesiredBrightness = 0;
        }
        else if('1'== data[i]){
          Serial.println('Set 1');
          TankLight.DesiredBrightness = 0.1*MAX_THRESHOLD;
        }
        else if('2'== data[i]){
          Serial.println('Set 2');
          TankLight.DesiredBrightness = 0.2*MAX_THRESHOLD;
        }
        else if('3'== data[i]){
          Serial.println('Set 3');
          TankLight.DesiredBrightness = 0.3*MAX_THRESHOLD;
        }
        else if('4'== data[i]){
          Serial.println('Set 4');
          TankLight.DesiredBrightness = 0.4*MAX_THRESHOLD;
        }
        else if('5'== data[i]){
          Serial.println('Set 5');
          TankLight.DesiredBrightness = 0.5*MAX_THRESHOLD;
        }
        else if('6' == data[i]){
          Serial.println('Set 6');
          TankLight.DesiredBrightness = 0.6*MAX_THRESHOLD;
        }
        else if('7' == data[i]){
          Serial.println('Set 7');
          TankLight.DesiredBrightness = 0.7*MAX_THRESHOLD;
        }
        else if('8' == data[i]){
          Serial.println('Set 8');
          TankLight.DesiredBrightness = 0.8*MAX_THRESHOLD;
        }
        else if('9' == data[i]){
          Serial.println('Set 9');
          Serial.println('Set max');
          TankLight.DesiredBrightness = 1*MAX_THRESHOLD;
        }
        else{
          Serial.println('Set else');
          TankLight.DesiredBrightness = 0*MAX_THRESHOLD;
        }
        Serial.println(TankLight.DesiredBrightness);
      return data[i];
    }
    if (!Start){
      if (data[i] == name[FindPos]){
        FindPos++;
        if(FindPos == nameLength){
          FindPos = 10;
        }
      } else {
        FindPos = 0;
      }
    } 
  } 
  return '0';
}

void onStateCommand(bool state, HALight* sender) {
  Serial.print("| State: ");
    if (!state){
      TankLight.LastDesiredBrightness = TankLight.DesiredBrightness;
      TankLight.DesiredBrightness = 0;
    }else{
      if(TankLight.DesiredBrightness == 0){
        TankLight.DesiredBrightness=TankLight.LastDesiredBrightness;
        sender->setBrightness((uint8_t)((TankLight.LastDesiredBrightness - THRESHOLD)/THRESHOLD_STEPS)); 
      }
    }
    Serial.println(TankLight.DesiredBrightness);
    sender->setState(state); // report state back to the Home Assistant
}
void StepBrightness(LightMode* light){
  if (light->CurrentBrightness != light->DesiredBrightness){
    if (light->StartTime <= millis()){
      if (light->CurrentBrightness < light->DesiredBrightness){
        light->CurrentBrightness+=THRESHOLD_STEPS;
        if (light->CurrentBrightness < THRESHOLD){
          light->CurrentBrightness = THRESHOLD;
        }
        if (light->CurrentBrightness>light->DesiredBrightness){
          light->CurrentBrightness = light->DesiredBrightness;
        }
        
      } else {
        light->CurrentBrightness+=-THRESHOLD_STEPS;
        if (light->CurrentBrightness < THRESHOLD){
          light->CurrentBrightness = 0;
        }
        if (light->CurrentBrightness<light->DesiredBrightness){
          light->CurrentBrightness = light->DesiredBrightness;
        }
        
      }
      light->StartTime = millis()+(uint8_t)(THRESHOLD_WAIT);
    }
    GP8101S.setDACOutVoltage((uint8_t)light->CurrentBrightness);
  }
}
void onBrightnessCommand(uint8_t brightness, HALight* sender) {
    
    TankLight.DesiredBrightness = THRESHOLD+((double)brightness*THRESHOLD_STEPS);
    Serial.println(TankLight.DesiredBrightness);
    sender->setBrightness(brightness); 
}

void onMqttConnected() {
    Serial.println("Connected to the broker!");

    // You can subscribe to custom topic if you need
    mqtt.subscribe("LightLevelGet");
    mqtt.publish("LightLevel", "0");
}

void onMqttDisconnected() {
    Serial.println("Disconnected from the broker!");
}

void onMqttStateChanged(HAMqtt::ConnectionState state) {
    Serial.print("MQTT state changed to: ");
    Serial.println(static_cast<int8_t>(state));
}
void onMqttMessage(const char* topic, const uint8_t* payload, uint16_t length) {
    // This callback is called when message from MQTT broker is received.
    // Please note that you should always verify if the message's topic is the one you expect.
    // For example: if (memcmp(topic, "myCustomTopic") == 0) { ... }
    Serial.print("New message on topic: ");
    Serial.println(topic);
    Serial.print("Data: ");
    Serial.println((const char*)payload);
    char level = ShouldWater((const char*)payload);
    Serial.println("what is level");
    Serial.println(level);
    
    Serial.print("Got light Message\n");
}



void setup() {
  pinMode(pwmPin, OUTPUT);
  digitalWrite(pwmPin, 0);
  GP8101S.begin();
    Serial.begin(9600);

    WiFi.begin(ssid, password);
    while (WiFi.status() != WL_CONNECTED) {
        Serial.print(".");
        delay(500); 
    }
    Serial.print("\n Connected");
    device.setName("AquaTC_Light");
    device.setSoftwareVersion("1.0.0");
    light.setName("ATCLight");
    light.onStateCommand(onStateCommand);
    light.onBrightnessCommand(onBrightnessCommand);
    mqtt.onMessage(onMqttMessage);
    mqtt.onConnected(onMqttConnected);
    mqtt.onDisconnected(onMqttDisconnected);
    mqtt.onStateChanged(onMqttStateChanged);
    mqtt.begin(BROKER_ADDR, PORT,BROKER_USERNAME,BROKER_PASSWORD);
    TankLight.DesiredBrightness = 1;
}

void loop() {
    mqtt.loop();
    StepBrightness(&TankLight);
     if ((millis() - currentMillis)  > 1000){
        mqtt.publish("LightLevel", "0");
     }
     currentMillis = millis();
}