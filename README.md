# Home Assistant Water Pump
Within this Repo is code to allow a ESP32-C3 board to act as a IOT device to control aquarium light.


## Features


* PWM light output to allow for dimming of the light to simulate daytime
* 24V max input for power
* Wifi connectivity
* Home Assistant light device integration with brightness slider


To connect to a Home Assistant server the following Arduino Library was used with it allowing for the creation of various devices through the Home Assistant MQTT integration. 


[Home Assistant Arudio Library](https://docs.arduino.cc/libraries/home-assistant-integration/)


Th schematic for the micro connections can be found in the supplied schematic in the repo.


For the other external components used a list can be seen below:

* [DC-DC Adjustable Step-down Module 5A 75W](https://core-electronics.com.au/dc-dc-adjustable-step-down-module-5a-75w.html)
* [Aqua One Tropical StripGlo LED Reflector](https://aquaone.com.au/2015-04-16-04-47-04/reflectors-2/item/3999-59019)
* [Dymax REX LED Freshwater](https://www.aquaticsupplies.com.au/products/dymax-rex-led-freshwater-planted-pink-white)

## Light Setup

### Dymax REX LED Freshwater

This light is a simple light to get to work with the PWM controller and only requires the shorting of the lights positive voltage line to the 12V input bypassing the tiny switch on the side of the light. To get into the light to short the PCB. you will need to unscrew the side that the button is on and disconnect the wires going to the button and then short the 12V power to the lights positive rails. Once done the light can be re assembled.

To provide power to the light and microcontroller the 12V power supply included can be used with the barrel jack being cut off and attached to the end of the PWM generator once done the light should be able to be controlled by the PWM generator. 


### Aqua One Tropical StripGlo LED Reflector

This light can not be easily modified as they have dipped the whole PCB and LED board in a clear resin material that incases the whole light. This means that no changes can be made to the circuit on the light. This means the PWM function will not work on this light as there is an onboard regulator that will only turn the light on when the input voltage is around 20V. Lucky the on board micro controller will keep its current state when power is removed from the light meaning that the PWM generator can still use Home Assistant to turn the light on and off remotely. 

To provide power to the light and microcontroller the 24V power supply included can be used with the barrel jack being cut off and attached to the end of the PWM generator once done the light should be able to be controlled by the PWM generator. 
