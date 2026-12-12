# PWM fan controller with arduino nano esp32
I made this project to control a single speed radiator fan(or any fan) based on coolant temp(or any temp).

This device is made to work with mazda/mitsubishi/infiniti fan controllers(P/N 21493B210B). 
It needs a coolant temperature sensor that then you will calibrate the ADC values(AI can help with this). You can adjust the code to increase/decrease the temperature which the fan kicks/ramps. 
This generates the PWM signal that can work the fan from 50% to 100% perfectly, OEM style.

