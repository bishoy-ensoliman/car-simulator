#include <mcp2515.h>
#include <SPI.h>
#include <Wire.h>
//#include <Keyboard.h>


//Definition
#define lo8(x) ((int)(x)&0xff)
#define hi8(x) (((int)(x)>>8)&0xff)

#define HAND_BRAKE_PIN 7
#define HAZARD_LIGHTS_PIN 9
#define HORN_PIN 8
#define LOW_LIGHT_BEAM_PIN 6
#define HIGH_LIGHT_BEAM_PIN 4
#define FOG_LIGHTS_PIN 5
#define IGNITION_KEY_PIN 3
#define HIGH_BEAM_PIN 23
#define WARNING_LIGHT_PIN 22
#define PARKING_BREAK_LIGHT_PIN 24

#define SIGNAL_LEVER_PIN_A0 A0
#define SIGNAL_LEVER_PIN_A1 A1
#define SIGNAL_LEVER_PIN_A2 A2
#define SIGNAL_LEVER_PIN_A3 A3



//Variables (Dashboard Functions)
int turning_lights = 3;
boolean turning_lights_blinking = true;
int turning_lights_counter = 0;
int temp_turning_lights = 0;
boolean backlight = false;
int oilpswitch = 8;
int pack_counter = 0;
boolean add_distance = false;
int drive_mode = 0;
boolean oil_pressure_simulation = true;
boolean door_open = false;
boolean clutch_control = false;
int temp_clutch_control = 0;
boolean check_lamp = false;
int temp_check_lamp = 0;
boolean trunklid_open = false;
int temp_trunklid_open = 0;
boolean battery_warning = false;
int temp_battery_warning = 0;
boolean keybattery_warning = false;
int temp_keybattery_warning = 0;
int lightmode = 0;
boolean seat_belt = false;
int temp_seat_belt = 0;
int engine_control = 0;
int temp_dpf_warning = 0;
boolean dpf_warning = false;
boolean light_fog = false;
int temp_light_fog = 0;
boolean light_highbeam = false;
int temp_light_highbeam = 0;
boolean signal_abs = false;
boolean signal_offroad = false;
boolean signal_handbrake = false;
boolean signal_lowtirepressure = false;
boolean signal_dieselpreheat = false;
boolean signal_watertemp = false;
int temp_signal_abs = 0;
int temp_signal_offroad = 0;
int temp_signal_handbrake = 0;
int temp_signal_lowtirepressure = 0;
int temp_signal_dieselpreheat = 0;
int temp_signal_watertemp = 0;

//Variables (Speed and RPM)
int carSpeed = 220 * 143;
int speedAdjusted = 0;
byte speedAdjustedL = 0;
byte speedAdjustedH = 0;
byte carSpeedL = 0;
byte carSpeedH = 0;

int rpm = 2500;
short tempRPM = 0;
byte rpmL = 0;
byte rpmH = 0;

int distance_adder = 0;
int distance_counter = 0;


//Variables CAN BUS
MCP2515 mcp2515(10);


//Setup Configuration
void setup()
{

  pinMode(3,INPUT);
  pinMode(4,INPUT);
  pinMode(5,INPUT);
  pinMode(6,INPUT);
  pinMode(7,INPUT);
  pinMode(8,INPUT);
  pinMode(9,INPUT);
  

  //Define Dashboard LEDs as Outputs
  pinMode(HIGH_BEAM_PIN, OUTPUT);
  pinMode(PARKING_BREAK_LIGHT_PIN, OUTPUT);
  pinMode(WARNING_LIGHT_PIN, OUTPUT);


  //Begin with Serial Connection
  Serial.begin(115200);
  Serial.setTimeout(0.1);
  SPI.begin();
 
  //Begin with CAN Bus Initialization
  mcp2515.reset();
  mcp2515.setBitrate(CAN_500KBPS, MCP_8MHZ);
  mcp2515.setNormalMode();

   //Immobilizer
  CanSend(0x3D0, 0, 0x80, 0, 0, 0, 0, 0, 0);
  
  //Engine on and ESP enabled
  //CanSend(0xDA0, 0x01, 0x80, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00);
  
  //CanSend(0xDA0, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00);
  
  //Enable Cruise Control
  //CanSend(0x289, 0x00, B00000001, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00);
}


//Send CAN Command (short version)
void CanSend(short address, byte a, byte b, byte c, byte d, byte e, byte f, byte g, byte h)
{
  struct can_frame frame;
  frame.can_id = address;
  frame.can_dlc = 8;
  frame.data[0] = a;
  frame.data[1] = b;
  frame.data[2] = c;
  frame.data[3] = d;
  frame.data[4] = e;
  frame.data[5] = f;
  frame.data[6] = g;
  frame.data[7] = h;
  
  /* send out the message to the bus and
  tell other devices this is a standard frame from 0x00. */
  mcp2515.sendMessage(&frame);
}


//Loop
void loop()
{
//##############################################################################################################  
  // SPEED:9.890483692288398e-06,RPM:712.906982421875###
  // SPEED:200,RPM:3000###
  //MAIN SETUP FOR OPERATION
  String message = "";
  while(Serial.available()){
    message = message + Serial.readString();
    if(message.indexOf("###") > 0) {
      Serial.println(message);
      int rpmIndex = message.indexOf(",RPM:");
      carSpeed = message.substring(6, rpmIndex).toInt();
      if(carSpeed > 240)
        carSpeed = 240;
      carSpeed = carSpeed * 143; //KMH=1.12 MPH=0.62
      rpm = message.substring(rpmIndex + 5, message.indexOf("###")).toInt();
      if(rpm > 5999)
        rpm = 5999;
      message = "";
    }
  }
  
  //Set Dashboard Functions
  backlight = true;                  //Turn the automatic dashboard backlight on or off
  turning_lights = 0;                //Turning Lights: 0 = none, 1 = left, 2 = right, 3 = both
  turning_lights_blinking = false;   //Choose the mode of the turning lights (blinking or just shining)
  signal_abs = false;                //Shows ABS Signal on dashboard
  signal_offroad = false;            //Simulates Offroad drive mode
  signal_handbrake = false;          //Enables handbrake
  signal_lowtirepressure = false;    //Simulates low tire pressure
  oil_pressure_simulation = true;    //Set this to true if dashboard starts to beep
  door_open = false;                 //Simulate open doors
  clutch_control = false;            //Displays the Message "Kupplung" (German for Clutch) on the dashboard's LCD
  check_lamp = false;                //Show 'Check Lamp' Signal on dashboard. B00010000 = on, B00000 = off
  trunklid_open = false;             //Simulate open trunk lid (Kofferraumklappe). B00100000 = open, B00000 = closed
  battery_warning = false;           //Show Battery Warning.
  keybattery_warning = false;        //Show message 'Key Battery Low' on Display. But just after first start of dashboard.
  light_fog = false;                 //Enable Fog Light
  light_highbeam = false;            //Enable High Beam Light
  seat_belt = false;                 //Switch Seat Betl warning light.
  signal_dieselpreheat = false;      //Simualtes Diesel Preheating
  signal_watertemp = false;          //Simualtes high water temperature
  dpf_warning = false;               //Shows the Diesel particle filter warning signal.
  
  
//##############################################################################################################  
  
  //Conversion Speed
  
  
  //Conversion Low and High Bytes
  //tempSpeed = carSpeed*4;
  speedAdjusted = carSpeed * 1.05;
  speedAdjustedL = lo8(speedAdjusted);
  speedAdjustedH = hi8(speedAdjusted);
  carSpeedL = lo8(carSpeed);
  carSpeedH = hi8(carSpeed);
  
  tempRPM = rpm*4;
  rpmL = lo8(tempRPM);
  rpmH = hi8(tempRPM);
 
  /*Send CAN BUS Data*/
  
  //Immobilizer
  //CanSend(0x3D0, 0, 0x80, 0, 0, 0, 0, 0, 0);
  
  //Engine on and ESP enabled
  //CanSend(0xDA0, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00);
  
  //Enable Cruise Control
  //CanSend(0x289, 0x00, B00000001, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00);
  
  //Dashboard Functions
  
  //Turning Light blinking
  if (turning_lights_blinking == true)
  {
    if (turning_lights_counter == 15)
    {
      temp_turning_lights = turning_lights;
      turning_lights_counter = turning_lights_counter + 1;
    }
    if (turning_lights_counter == 30)
    {
      temp_turning_lights = 0;
      turning_lights_counter = 0;
    }
    else
    {
      turning_lights_counter = turning_lights_counter + 1;
    }
  }
  else
  {
    temp_turning_lights = turning_lights;
  }
  
  //Check main settings
  
  //DPF
  if (dpf_warning == true) temp_dpf_warning = B00000010;
  else temp_dpf_warning = B00000000;
  
  //Seat Belt
  if (seat_belt == true) temp_seat_belt = B00000100;
  else temp_seat_belt = B00000000;
  
  //Battery Warning
  if (battery_warning == true) temp_battery_warning = B10000000;
  else temp_battery_warning = B00000000;
  
  //Trunk Lid (Kofferraumklappe)
  if (trunklid_open == true) temp_trunklid_open = B00100000;
  else temp_trunklid_open = B00000000;
  
  //Check Lamp Signal
  if (check_lamp == true) temp_check_lamp = B00010000;
  else temp_check_lamp = B00000000;
  
  //Clutch Text on LCD
  if (clutch_control == true) temp_clutch_control = B00000001;
  else temp_clutch_control = B00000000;
  
  //Warning for low key battery
  if (keybattery_warning == true) temp_keybattery_warning = B10000000;
  else temp_keybattery_warning = B00000000;
  
  //Lightmode Selection (Fog Light and/or High Beam)
  if (light_highbeam == true) temp_light_highbeam = B01000000;
  else temp_light_highbeam = B00000000;
  if (light_fog == true) temp_light_fog = B00100000;
  else temp_light_fog = B00000000;
  lightmode = temp_light_highbeam + temp_light_fog;
  
  //Engine Options (Water Temperature, Diesel Preheater)
  if (signal_dieselpreheat == true) temp_signal_dieselpreheat = B00000010;
  else temp_signal_dieselpreheat = B00000000;
  if (signal_watertemp == true) temp_signal_watertemp = B00010000;
  else temp_signal_watertemp = B00000000;
  engine_control = temp_signal_dieselpreheat + temp_signal_watertemp;
  
  //Drivemode Selection (ABS, Offroad, Low Tire Pressure, handbrake)
  if (signal_abs == true) temp_signal_abs = B0001;
  else temp_signal_abs = B0000;
  if (signal_offroad == true) temp_signal_offroad = B0010;
  else temp_signal_offroad = B0000;
  if (signal_handbrake == true) temp_signal_handbrake = B0100;
  else temp_signal_handbrake = B0000;
  if (signal_lowtirepressure == true) temp_signal_lowtirepressure = B1000;
  else temp_signal_lowtirepressure = B0000;
  
  drive_mode = temp_signal_abs + temp_signal_offroad + temp_signal_handbrake + temp_signal_lowtirepressure;
  
  
  //Send CAN data every 200ms
  pack_counter++;
  //if (pack_counter == 20)
  {
    //Turning Lights 2
    CanSend(0x470, temp_battery_warning + temp_turning_lights, temp_trunklid_open + door_open, backlight, 0x00, temp_check_lamp + temp_clutch_control, temp_keybattery_warning, 0x00, lightmode);
    
    //Diesel engine
    CanSend(0x480, 0x00, engine_control, 0x00, 0x00, 0x00, temp_dpf_warning, 0x00, 0x00);
    
    ///Engine
    //CanSend(0x388, 0x00, engine_control, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00);
    
    
    //Cruise Control
    //CanSend(0x289, 0x00, B00000101, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00);
    
    pack_counter = 0;
  }
  
  //MotorcarSpeed
  CanSend(0x320, 0xFF, 0xFF, 0xFF, carSpeedL, carSpeedH, speedAdjustedL, speedAdjustedH, 0x00);
  
  //RPM
  CanSend(0x280, 0x49, 0x0E, rpmL, rpmH, 0x0E, 0x00, 0x1B, 0x0E);


  //repeat kph signal
    //
    for(int i=0;i<5;i++){
       ////CanSend(0x5A0, 0x01, 0xFF, carSpeedL, carSpeedH, 0, 0x00, 0x00, 0x00);
       CanSend(0x5A0, 0xFF, carSpeedL, carSpeedH, drive_mode, 0x00, 0, 0, 0xad);
       //MotorcarSpeed
  CanSend(0x320, 0xFF, 0xFF, 0xFF, carSpeedL, carSpeedH, speedAdjustedL, speedAdjustedH, 0x00);
      delay(20);
      //Serial.println(i);
     
    }

//    for(int i=0;i<5;i++){
//       //CanSend(0x5A0, 0x01, 0xFF, carSpeedL, carSpeedH, drive_mode, 0x00, 0x00, 0x00);
//       CanSend(0x5A0, 0xFF, 0, carSpeedH, drive_mode, 0x00, lo8(distance_counter), hi8(distance_counter), 0xad);
//      delay(20);
//      //Serial.println(i);
//     
//    }

  //Speed
  //CanSend(0x5A0, 0xFF, carSpeedL, carSpeedH, drive_mode, 0x00, lo8(distance_counter), hi8(distance_counter), 0xad);
    
  //ABS
  CanSend(0x1A0, 0x18, carSpeedL, carSpeedH, 0x00, 0xfe, 0xfe, 0x00, 0xff);
  
  //Airbag
  CanSend(0x050, 0x00, 0x80, temp_seat_belt, 0x00, 0x00, 0x00, 0x00, 0x00);


  int currentButtonState3 = !digitalRead(3);
  int currentButtonState4 = !digitalRead(4);
  int currentButtonState5 = !digitalRead(5);
  int currentButtonState6 = !digitalRead(6);
  int currentButtonState7 = !digitalRead(7);
  int currentButtonState8 = !digitalRead(8);
  int currentButtonState9 = !digitalRead(9);

  Serial.println("Start");
  Serial.println(currentButtonState3);
  Serial.println(currentButtonState4);
  Serial.println(currentButtonState5);
  Serial.println(currentButtonState6);
  Serial.println(currentButtonState7);
  Serial.println(currentButtonState8);
  Serial.println(currentButtonState9);
  Serial.println("END");

  Serial.println("Start");
  Serial.println(analogRead(A0));
  Serial.println(analogRead(A1));
  Serial.println(analogRead(A2));
  Serial.println(analogRead(A3));
  Serial.println("END");

  //Keyboard.write(47 + index);
    digitalWrite(PARKING_BREAK_LIGHT_PIN, HIGH);
    digitalWrite(WARNING_LIGHT_PIN, HIGH);
  //Wait a time
  delay(20);
}
