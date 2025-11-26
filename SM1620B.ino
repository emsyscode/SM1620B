/****************************************************/
/* This is only one example of code structure       */
/* OFFCOURSE this code can be optimized, but        */
/* the idea is let it so simple to be easy catch    */
/* where can do changes and look to the results     */
/****************************************************/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define VFD_in 7    // Data in and Data out pin
#define VFD_clk 8   // Pulse of clock
#define VFD_stb 9  // Must be pulsed to LCD fetch data of bus


#define AdjustPins PIND  // before is C, but I'm use port C to VFC Controle signals

/*Global Variables Declarations*/
unsigned char secU;
unsigned char secD;
unsigned char minU;
unsigned char minD;
unsigned char houU;
unsigned char houD;

unsigned char hours = 0;
unsigned char minutes = 0;
unsigned char seconds = 0;
unsigned char milisec = 0;
unsigned char points = 0;
unsigned char secs;

unsigned char digit = 0;
unsigned char grid = 0;
unsigned char gridSegments = 0b00000001;  // Here I define the number of GRIDs and Segments I'm using 5 grids 9 segments.

boolean flag = true;
boolean twoPoints = false;
//.................................--fedcba........g---  // Is visible here the segment "G", belongs at second Byte!!!
unsigned int numbers[17][2] = { {0b00111111, 0b00000000}, //0
                                {0b00000110, 0b00000000}, //1
                                {0b00011011, 0b00001000}, //2
                                {0b00001111, 0b00001000}, //3
                                {0b00100110, 0b00001000}, //4
                                {0b00101101, 0b00001000}, //5
                                {0b00111101, 0b00001000}, //6
                                {0b00000111, 0b00000000}, //7
                                {0b00111111, 0b00001000}, //8
                                {0b00101111, 0b00001000}, //9
                                {0b00110111, 0b00001000}, //A
                                {0b00111100, 0b00001000}, //B
                                {0b00111001, 0b00000000}, //C
                                {0b00011110, 0b00001000}, //D
                                {0b00111001, 0b00001000}, //E
                                {0b00110001, 0b00001000}, //F
                                {0b00000000, 0b00000000} //Empty
                            };

void clear_VFD(void);
void SM1620B_init(void) {
  delayMicroseconds(200);  //power_up delay
  // Note: Allways the first byte in the input data after the STB go to LOW is interpret as command!!!

  // Configure VFD display (grids)
  cmd_with_stb(gridSegments);  // cmd 1 // SM1620 is driver from 4 to 7 digits
  delayMicroseconds(1);
  // Write to memory display, increment address, normal operation
  cmd_with_stb(0b01000000);  //(BIN(01000000));
  delayMicroseconds(1);
  // Address 00H - 15H ( total of 11*2Bytes=176 Bits)
  cmd_with_stb(0b11000000);  //(BIN(01100110));
  delayMicroseconds(1);
  // set DIMM/PWM to value
  cmd_with_stb((0b10001000) | 7);  //0 min - 7 max  )(0b01010000)
  delayMicroseconds(1);
}
void cmd_without_stb(unsigned char a) {
  // send without stb
  unsigned char data = 170;  //value to transmit, binary 10101010
  unsigned char mask = 1;    //our bitmask

  data = a;
  //This don't send the strobe signal, to be used in burst data send
  for (mask = 0b00000001; mask > 0; mask <<= 1) {  //iterate through bit mask
    digitalWrite(VFD_clk, LOW);
    if (data & mask) {  // if bitwise AND resolves to true
      digitalWrite(VFD_in, HIGH);
      //Serial.print("1");
    } else {  //if bitwise and resolves to false
      digitalWrite(VFD_in, LOW);
      //Serial.print("0");
    }
    delayMicroseconds(5);
    digitalWrite(VFD_clk, HIGH);
    delayMicroseconds(5);
  }
  //digitalWrite(VFD_clk, LOW);
  //Serial.println(" 8");
}
void cmd_with_stb(unsigned char a) {
  // send with stb
  unsigned char data = 170;  //value to transmit, binary 10101010
  unsigned char mask = 1;    //our bitmask

  data = a;

  //This send the strobe signal
  //Note: The first byte input at in after the STB go LOW is interpreted as a command!!!
  digitalWrite(VFD_stb, LOW);
  delayMicroseconds(1);
  for (mask = 0b00000001; mask > 0; mask <<= 1) {  //iterate through bit mask
    digitalWrite(VFD_clk, LOW);
    delayMicroseconds(1);
    if (data & mask) {  // if bitwise AND resolves to true
      digitalWrite(VFD_in, HIGH);
    } else {  //if bitwise and resolves to false
      digitalWrite(VFD_in, LOW);
    }
    digitalWrite(VFD_clk, HIGH);
    delayMicroseconds(1);
  }
  digitalWrite(VFD_stb, HIGH);
  delayMicroseconds(1);
}
/******************************************************************/
/************************** Update Clock **************************/
/******************************************************************/
void adjustHMS(){
  //This function is only necessáry if you use keys external, not from the Driver.
  //Important is necessary put a pull-up resistor to the VCC(+5VDC) to this pins you use
  //if dont want adjust of the time comment the call of function on the loop
  /* Reset Seconds to 00 Pin number 3 Switch to GND*/
    if((AdjustPins & 0x08) == 0 )
    {
      _delay_ms(200);
      secs=00;
    }
    
    /* Set Minutes when SegCntrl Pin 4 Switch is Pressed*/
    if((AdjustPins & 0x10) == 0 )
    {
      _delay_ms(200);
      if(minutes < 59)
      minutes++;
      else
      minutes = 0;
    }
    /* Set Hours when SegCntrl Pin 5 Switch is Pressed*/
    if((AdjustPins & 0x20) == 0 )
    {
      _delay_ms(200);
      if(hours < 23)
      hours++;
      else
      hours = 0;
    }
}
void updateSetClock(void){
    if (secs >= 60){
      secs = 0;
      minutes++;
    }
    if (minutes >= 60){
      minutes = 0;
      hours++;
    }
    if (hours >= 24){
      hours = 0;
    }
   //*************************************************************
    secU = (secs%10);
    secD = (secs/10);
    updateClock();
    //*************************************************************
    minU = (minutes%10);
    minD = (minutes/10);
    updateClock();
    //**************************************************************
    houU = (hours%10);
    houD = (hours/10);
    updateClock();
    //**************************************************************
}
void updateClock(){
  digitalWrite(VFD_stb, LOW);
  delayMicroseconds(10);
      cmd_with_stb(gridSegments); // cmd 1 // 5 Grids & 10 numbers
      cmd_with_stb(0b01000000); // cmd 2 //Normal operation; Set pulse as 1/16
        //
        digitalWrite(VFD_stb, LOW);
        delayMicroseconds(10);
        cmd_without_stb((0b11000000) | 0x00); //cmd 3 wich define the start address (00H to 15H)
        //Please comment the next four lines to present Hours and Minuts! Uncomment four lines of next block!
        cmd_without_stb(numbers[minD][0]); cmd_without_stb(numbers[minD][1]); //Grid 0
        cmd_without_stb(numbers[minU][0]); cmd_without_stb(numbers[minU][1]); //Grid 1
        //
        cmd_without_stb(numbers[secD][0]); cmd_without_stb(numbers[secD][1]); //Grid 2
        cmd_without_stb(numbers[secU][0]); cmd_without_stb(numbers[secU][1]); //Grid 3
        //Please comment the next four lines to present Minuts and Seconds and uncomment the previous four lines!
        // cmd_without_stb(numbers[houD][0]); cmd_without_stb(numbers[houD][1]); //Grid 2
        // cmd_without_stb(numbers[houU][0]); cmd_without_stb(numbers[houU][1]); //Grid 3
        // //
        // cmd_without_stb(numbers[minD][0]); cmd_without_stb(numbers[minD][1]); //Grid 0
        // cmd_without_stb(numbers[minU][0]); cmd_without_stb(numbers[minU][1]); //Grid 1
        //
        if(twoPoints){
          cmd_without_stb(0x10); cmd_without_stb(0x00);//Grid 4  //This Grid is where are located the pre-defined symbols like: ":", MP3, MP4, etc...
        }else{
          cmd_without_stb(0x00); cmd_without_stb(0x00);//Grid 4  //This Grid is where are located the pre-defined symbols like: ":", MP3, MP4, etc...
        }
        twoPoints=!twoPoints;  //This boolean is used to control the two dots in the middle of display numbers.
        //
      digitalWrite(VFD_stb, HIGH);
      delayMicroseconds(10);
      cmd_with_stb((0b10001000) | 7); //cmd 4
      delay(5);      
}
void writeNumbers(uint8_t dig, uint8_t mem) {
  // This function receive the number of digit (hexadecimal format, because use also letters) and the
  // memory position corresponding at grid we want write!
      cmd_with_stb(0b01000000);  //       cmd 2 //Normal operation; Set pulse as 1/16
      digitalWrite(VFD_stb, LOW);
      delayMicroseconds(1);
      //
      cmd_without_stb((0b11000000) | mem);  // cmd 3 //wich define the start address (00H to 15H)
      cmd_without_stb(numbers[dig][0]);        // Data to fill table of 5 grids, first byte!
      cmd_without_stb(numbers[dig][1]);        // Data to fill table of 5 grids, second byte! 
      //
      digitalWrite(VFD_stb, HIGH);
      delayMicroseconds(1);
      cmd_with_stb((0b10001000) | 7); //cmd 4
      delay(1);
}
void showNumbers(void){
  writeNumbers(0x00,0);  //Digit "0" at grid from memory position 0
  delay(1000);
  writeNumbers(0x01,2);  //Digit "1" at grid from memory position 2
  delay(1000);
  writeNumbers(0x02,4);  //Digit "2" at grid from memory position 4
  delay(1000);
  writeNumbers(0x03,6);  //Digit "3" at grid from memory position 6
  delay(1000);
  clear_VFD();
  writeNumbers(0x04,0);  //Digit "4" at grid from memory position 0
  delay(1000);
  writeNumbers(0x05,2);  //Digit "5" at grid from memory position 2
  delay(1000);
  writeNumbers(0x06,4);  //Digit "6" at grid from memory position 4
  delay(1000);
  writeNumbers(0x07,6);  //Digit "7" at grid from memory position 6
  delay(1000);
  clear_VFD();
  writeNumbers(0x08,0);  //Digit "8" at grid from memory position 4
  delay(1000);
  writeNumbers(0x09,2);  //Digit "9" at grid from memory position 6
  delay(1000);
  writeNumbers(0x0A,4);  //Digit "A" at grid from memory position 0
  delay(1000);
  writeNumbers(0x0B,6);  //Digit "B" at grid from memory position 2
  delay(1000);
  clear_VFD();
  writeNumbers(0x0C,0);  //Digit "C" at grid from memory position 4
  delay(1000);
  writeNumbers(0x0D,2);  //Digit "D" at grid from memory position 6
  delay(1000);
  writeNumbers(0x0E,4);  //Digit "E" at grid from memory position 4
  delay(1000);
  writeNumbers(0x0F,6);  //Digit "F" at grid from memory position 6
  delay(1000);
  clear_VFD();
}
void clear_VFD(void) {
  /*
  Here I clean all registers 
  Could be done only on the number of grid
  to be more fast. The 12 * 3 bytes = 36 registers
  */
  for (int n = 0; n < 11; n=n+2) {  // important be 10, if not, bright the half of wells./this on the VFD of 6 grids)
    //cmd_with_stb(gridSegments); // cmd 1 // SM1620B is fixed to 5 grids
    cmd_with_stb(0b01000000);  //       cmd 2 //Normal operation; Set pulse as 1/16
    digitalWrite(VFD_stb, LOW);
    delayMicroseconds(1);
    cmd_without_stb((0b11000000) | n);  // cmd 3 //wich define the start address (00H to 15H)
    cmd_without_stb(0b00000000);        // Data to fill table of 6 grids * 15 segm = 80 bits on the table
    cmd_without_stb(0b00000000);        // Data to fill table of 6 grids * 15 segm = 80 bits on the table
    //
    //cmd_with_stb((0b10001000) | 7); //cmd 4
    digitalWrite(VFD_stb, HIGH);
    delayMicroseconds(1);
  }
}
void allOn(void) {
  /*
  Here I clean all registers 
  Could be done only on the number of grid
  to be more fast. The 12 * 3 bytes = 36 registers
  */
    for (int n = 0; n < 12; n=n+2) {  // important be 10, if not, bright the half of wells./this on the VFD of 6 grids)
      //cmd_with_stb(gridSegments); // cmd 1 // SM1620B is fixed to 5 grids
      cmd_with_stb(0b01000000);  //       cmd 2 //Normal operation; Set pulse as 1/16
      digitalWrite(VFD_stb, LOW);
      delayMicroseconds(1);
      cmd_without_stb((0b11000000) | n);  // cmd 3 //wich define the start address (00H to 15H)
      //------------------fedcba
      cmd_without_stb(0b11111111);        // Data to fill table of 6 grids * 15 segm = 80 bits on the table
      //----------------....g...
      cmd_without_stb(0b00001000);        // Data to fill table of 6 grids * 15 segm = 80 bits on the table
      //
      digitalWrite(VFD_stb, HIGH);
      delayMicroseconds(1);
      cmd_with_stb((0b10001000) | 7); //cmd 4
      delay(1);
    }
}
void setup() {
  // put your setup code here, to run once:
  pinMode(VFD_in, OUTPUT);
  pinMode(VFD_clk, OUTPUT);
  pinMode(VFD_stb, OUTPUT);
  // initialize digital pin LED_BUILTIN as an output.
  pinMode(LED_BUILTIN, OUTPUT);
  Serial.begin(115200);


  seconds = 0x00;
  minutes =0x00;
  hours = 0x00;
  /*CS12  CS11 CS10 DESCRIPTION
  0        0     0  Timer/Counter1 Disabled 
  0        0     1  No Prescaling
  0        1     0  Clock / 8
  0        1     1  Clock / 64
  1        0     0  Clock / 256
  1        0     1  Clock / 1024
  1        1     0  External clock source on T1 pin, Clock on Falling edge
  1        1     1  External clock source on T1 pin, Clock on rising edge
 */
  // initialize timer1 
  cli();           // disable all interrupts
  // initialize timer1 
  //noInterrupts();           // disable all interrupts
  TCCR1A = 0;
  TCCR1B = 0;// This initialisations is very important, to have sure the trigger take place!!!
  TCNT1  = 0;
  // Use 62499 to generate a cycle of 1 sex 2 X 0.5 Secs (16MHz / (2*256*(1+62449) = 0.5
  OCR1A = 62498;            // compare match register 16MHz/256/2Hz
  //OCR1A = 500;            // compare match register 16MHz/256/2Hz
  TCCR1B |= (1 << WGM12);   // CTC mode
  TCCR1B |= ((1 << CS12) | (0 << CS11) | (0 << CS10));    // 256 prescaler 
  TIMSK1 |= (1 << OCIE1A);  // enable timer compare interrupt
 
  // Note: this counts is done to a Arduino 1 with Atmega 328... Is possible you need adjust
  // a little the value 62499 upper or lower if the clock have a delay or advnce on hours.
    
  //  a=0x33;
  //  b=0x01;
  CLKPR=(0x80);
  //Set PORT
  DDRD = 0xFF;  // IMPORTANT: from pin 0 to 7 is port D, from pin 8 to 13 is port B
  PORTD=0x00;
  DDRB =0xFF;
  PORTB =0x00;

  //test_VFD();
  //clear_VFD();
  //only here I active the enable of interrupts to allow run the test of VFD
  //interrupts();             // enable all interrupts
  sei();


  SM1620B_init();
  clear_VFD();
}
void readButtons() {
  //Take special attention to the initialize digital pin LED_BUILTIN as an output.
  //
  int ledPin = 13;  // LED connected to digital pin 13
  int inPin = 7;    // pushbutton connected to digital pin 7
  int val = 0;      // variable to store the read value
  int dataIn = 0;

  byte array[8] = { 0, 0, 0, 0, 0, 0, 0, 0 };
  byte together = 0;

  unsigned char data = 0;  //value to transmit, binary 10101010
  unsigned char mask = 1;  //our bitmask

  array[0] = 1;

  unsigned char btn1 = 0x41;

  digitalWrite(VFD_stb, LOW);
  delayMicroseconds(2);
  cmd_without_stb(0b01000010);  // cmd 2 //10=Read Keys; 00=Wr DSP;
  delayMicroseconds(2);
  // cmd_without_stb((0b11000000)); //cmd 3 wich define the start address (00H to 15H)
  // send without stb

  pinMode(7, INPUT);  // Important this point! Here I'm changing the direction of the pin to INPUT data.
  delayMicroseconds(2);
  //PORTD != B01010100; // this will set only the pins you want and leave the rest alone at
  //their current value (0 or 1), be careful setting an input pin though as you may turn
  //on or off the pull up resistor
  //This don't send the strobe signal, to be used in burst data send
  for (int z = 0; z < 5; z++) {
    //for (mask=00000001; mask > 0; mask <<= 1) { //iterate through bit mask
    for (int h = 8; h > 0; h--) {
      digitalWrite(VFD_clk, HIGH);  // Remember wich the read data happen when the clk go from LOW to HIGH! Reverse from write data to out.
      delayMicroseconds(2);
      val = digitalRead(inPin);
      //digitalWrite(ledPin, val);    // sets the LED to the button's value
      if (val & mask) {  // if bitwise AND resolves to true
                         //Serial.print(val);
        //data =data | (1 << mask);
        array[h] = 1;
      } else {  //if bitwise and resolves to false
                //Serial.print(val);
        // data = data | (1 << mask);
        array[h] = 0;
      }
      digitalWrite(VFD_clk, LOW);
      delayMicroseconds(2);
    }

    Serial.print(z);  // All the lines of print is only used to debug, comment it, please!
    Serial.print(" - ");

    for (int bits = 7; bits > -1; bits--) {
      Serial.print(array[bits]);
    }


    if (z == 0) {
      if (array[5] == 1) {
        flag = !flag;  // 
      }
    }


    if (z == 0) {
      if (array[7] == 1) {
        digitalWrite(10, !digitalRead(10));
      }
    }

    if (z == 3) {
      if (array[7] == 1) {
        //digitalWrite(VFD_onRed, !digitalRead(VFD_onRed));
        //digitalWrite(VFD_onGreen, !digitalRead(VFD_onGreen));
      }
    }
    Serial.println();
  }                  // End of "for" of "z"
  Serial.println();  // This line is only used to debug, please comment it!

  digitalWrite(VFD_stb, HIGH);
  delayMicroseconds(2);
  cmd_with_stb((0b10001000) | 7);  //cmd 4
  delayMicroseconds(2);
  pinMode(7, OUTPUT);  // Important this point! Here I'm changing the direction of the pin to OUTPUT data.
  delay(1);
}
void loop() {
  //Note I keep the commands allways as format binary to be possible change a bit and see the result
  //offcourse a array or a matrix array of bytes will turn the length of code very short and allow to
  //use the function ADD or OR at send command like is done at example done with the shift.
  byte grid = 0x00;
   for(uint8_t s = 0x00; s<3; s++){
       allOn();
       delay(500);
       clear_VFD();
       delay(500);
   }
   showNumbers();
  //// I decide not use the dinamic refreshing, but you can do it!
  //                readButtons();
  //                delay(100);
  clear_VFD();
  while(1){
    updateSetClock();
     readButtons();
    delay(333);  //I use two actions by second to allow the swap of ":" 
  }
}

ISR(TIMER1_COMPA_vect)   {  //This is the interrupt request
      secs++;
}
