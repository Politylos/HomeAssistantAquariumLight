#include <DFRobot_GP8XXX.h>
#include <WiFi.h>
#include <ArduinoHA.h>

#define ssid "wifi"         // Change this to your WiFi SSID
#define password "password"  // Change this to your WiFi password

#define BROKER_ADDR     IPAddress(10,0,0,4)
#define PORT            1883
#define BROKER_USERNAME     "Username" // replace with your credentials
#define BROKER_PASSWORD     "Password"

#define WL_MAC_ADDR_LENGTH 6

double THRESHOLD = 0;
double MAX_THRESHOLD = (1 << 8) - 1;
double THRESHOLD_DIFFERENCE = MAX_THRESHOLD - THRESHOLD;
double THRESHOLD_STEPS = THRESHOLD_DIFFERENCE/MAX_THRESHOLD;
double THRESHOLD_WAIT =  100;//*(1/THRESHOLD_STEPS)



typedef struct _LightMode{
  unsigned long StartTime = 0;
  double CurrentBrightness = 0;
  double DesiredBrightness = 0;
  double LastDesiredBrightness = MAX_THRESHOLD;
} LightMode;
//Output the IO port.
int pwmPin = 6;
DFRobot_GP8101S GP8101S(pwmPin);
LightMode TankLight = {};



byte mac[] = {0x00, 0x10, 0xFA, 0x64, 0x38, 0x5F};

WiFiClient client;
HADevice device(mac, sizeof(mac));
HAMqtt mqtt(client, device);

// HALight::BrightnessFeature enables support for setting brightness of the light.
// HALight::ColorTemperatureFeature enables support for setting color temperature of the light.
// Both features are optional and you can remove them if they're not needed.
// "prettyLight" is unique ID of the light. You should define your own ID.
HALight light("TankLight", HALight::BrightnessFeature);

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

void setup() {
    GP8101S.begin();
    Serial.begin(9600);

    WiFi.begin(ssid, password);
    while (WiFi.status() != WL_CONNECTED) {
        Serial.print(".");
        delay(500); 
    }
    device.setName("Fish Tank Light Community");
    device.setSoftwareVersion("1.0.0");
    light.setName("Fish Tank Light Community");
    light.onStateCommand(onStateCommand);
    light.onBrightnessCommand(onBrightnessCommand);
    mqtt.begin(BROKER_ADDR, PORT,BROKER_USERNAME,BROKER_PASSWORD);
}

void loop() {
    mqtt.loop();
    StepBrightness(&TankLight);
}