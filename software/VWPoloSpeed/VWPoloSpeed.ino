#include <mcp2515.h>
#include <SPI.h>

//Definition
#define lo8(x) ((int)(x)&0xff)
#define hi8(x) ((int)(x)>>8)

int fernlicht = 13;
int nebellicht = 12;
int bremse = 11;

int tempo = 0;
int rpm;
boolean hgb;
int blinker;
int tempBlinker;

byte rpmL = 0;
byte rpmH = 0;

byte tempoL = 0;
byte tempoH = 0;


// the cs pin of the version after v1.1 is default to D9
// v0.9b and v1.0 is default D10

MCP2515 mcp2515(10);                                   // Set CS pin

void setup()
{
  pinMode(fernlicht, OUTPUT);
  pinMode(nebellicht, OUTPUT); 
  pinMode(bremse, OUTPUT);
  
   //Initialisierung
    digitalWrite(fernlicht, HIGH);
    digitalWrite(nebellicht, HIGH);
    digitalWrite(bremse, LOW);
    delay(1000);               // wait for a second
    digitalWrite(fernlicht, LOW);
    delay(330);
    digitalWrite(nebellicht, LOW);
    
  Serial.begin(115200);
 
   //Begin with CAN Bus Initialization
  mcp2515.reset();
  mcp2515.setBitrate(CAN_500KBPS, MCP_8MHZ);
  mcp2515.setNormalMode();
    
  
//START_INIT:
//
//    if(CAN_OK == CAN.begin(CAN_500KBPS))                   // init can bus : baudrate = 500k
//    {
//        Serial.println("CAN BUS Shield init ok!");
//    }
//    else
//    {
//        Serial.println("CAN BUS Shield init fail");
//        Serial.println("Init CAN BUS Shield again");
//        delay(100);
//        goto START_INIT;
//    }
}


//Send CAN Command (short version)
void canSend(short address, byte a, byte b, byte c, byte d, byte e, byte f, byte g, byte h)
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

void loop()
{  
    tempo = 230;
    rpm = 1000;
    hgb = false;
    blinker = 0;
   

    //Umrechnung KMH
    tempo = tempo * 0.625 - (tempo*0.05);
    
    //Umrechnung RPM
    rpm = rpm * 0.0155;
    
    rpmL = lo8(rpm);
  rpmH = hi8(rpm);

  tempoL = lo8(tempo);
  tempoH = hi8(tempo);
       
  // send data:  id = 0x00, standrad flame, data len = 8, stmp: data buf
    
    
    //ABS
    unsigned char stmp1[] = {0,128};
    canSend(0x1A0, 0, 128, 0, 0, 0, 0, 0, 0);
    //canSend(0x1A0, 0x18, 0, 0, 0x00, 0xfe, 0xfe, 0x00, 0xff);
    
    
    //RPM
    unsigned char stmp4[4] = {1,0,0,rpm};
    canSend(0x280, 1,0,0,rpmL, rpmH, 0, 0, 0);
    
    
    //Lenkradschloss   
    unsigned char stmp6[2] = {0,128};
    canSend(0x3D0, 0, 128, 0, 0, 0, 0, 0, 0);
    

    //ESP & KMH enabled
    unsigned char stmp7[5] = {0,0,0,0,0};
    //canSend(0xDA0, 0,0,0,0,0, 0,0,0);
    canSend(0xDA0, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00);
   
  
    //turning lights and backlight
    unsigned char stmp5[3] = {blinker,0,hgb}; //1,0 = links; 2,0 = rechts; 3,0 = Warn
    //canSend(0x470, blinker,0,hgb, 0,0,0,0,0);
   
    //repeat kph signal
    for(int i=0;i<5;i++){
      
      unsigned char stmp[] = {1,128,tempo};
      canSend(0x5A0, 1,128,tempoL, tempoH, 0,0,0,0);
      delay(30);
      //Serial.println(i);
     
    }
   
    
    //Read CAN-Bus
    /*
    unsigned char len = 0;
    unsigned char buf[8];

    if(CAN_MSGAVAIL == CAN.checkReceive())            // check if data coming
    {
        CAN.readMsgBuf(&len, buf);    // read data,  len: data length, buf: data buf

        for(int i = 0; i<len; i++)    // print the data
        {
            Serial.print(buf[i]);Serial.print("\t");
        }
        Serial.println();
    }
    */
    
    delay(30);                       // send data per 100ms
}
