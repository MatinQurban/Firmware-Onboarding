#include "mbed.h"
// I don't know which pins will be connected, so using dummy 
//pin values that seem to have matching colors for now
AnalogIn APPS0{PA_3};
AnalogIn APPS1{PA_4};
AnalogIn B_APPS0{PA_5}; 
AnalogIn B_APPS1{PA_6};
DigitalIn pit_switch{PA_0};
DigitalOut RTD{PA_1};

Timer implausible_timer;
bool timerStarted = false;

float calcPedalPos(int APPS_num, float APPS_val)
{
   // APPS_Val = (scale * pedal_pos) + volt_at_0
   int scale = APPS_num == 0 ? 2 : 2.4;
   float v0 = APPS_num == 0 ? 0.25 : 0.3;
   
   float pedal_pos = (APPS_val - v0) / scale;

   return pedal_pos;
}

bool validateNOR(int APPS_num, float APPS_val)
{
   // Normal Operating range for APPS0 is 0.25 <= v <= 2.25
   // Normal Operating range for APPS1 is 0.30 <= v <= 2.70
   if(APPS_num == 0)
   {
      return APPS_val >= 0.25 && APPS_val <= 2.25;
   }
   else if(APPS_num == 1)
   {
      return APPS_val >= 0.3 && APPS_val <= 2.7;
   }

}

void validatePedalPos(float pedal_pos)
{
   if(pedal_pos > 1) printf("ERROR: Invalid Pedal Position");
   if(pedal_pos < 0) printf("ERROR: Invalid Pedal Position");
   return;
}

int main()
{

   printf("\tLet's get ready to rumble!\nStart activation sequence to begin..\n");
   
   
   float B_pedal_position = 0;
   while(B_pedal_position < 0.8)
   {
      // Read APPS voltages
      float B_APPS0_VAL = B_APPS0.read()*3.3; // times 3.3 becasue .read() returns value between 0 and 1
      float B_APPS1_VAL = B_APPS1.read()*3.3; // times 3.3 becasue .read() returns value between 0 and 1
      // DEBUG:
            printf("B_APPS0 Value: %.3f\n", B_APPS0_VAL);
            printf("B_APPS1 Value: %.3f\n\n", B_APPS1_VAL);
      if(!validateNOR(0, B_APPS0_VAL))
      {
         printf("ERROR 0: B_APPS0 Failure, voltage detected outside normal operating range\n");
      }
      if(!validateNOR(1, B_APPS1_VAL))
      {
         printf("ERROR 0: B_APPS1 Failure, voltage detected outside normal operating range\n");
      }
      else
      {
         // Calculate position
         float B_pos0 = calcPedalPos(0, B_APPS0_VAL);
         float B_pos1 = calcPedalPos(1, B_APPS1_VAL);
         printf("Pedal position 0: %.3f\tPedal position 1: %.3f\n", B_pos0, B_pos1);
   
         B_pedal_position = (B_pos0+B_pos1)/2;
      }
   }

   RTD = 1;
   ThisThread::sleep_for(1s);
   RTD = 0;

   while(!pit_switch.read())
   {
      printf("Hit the switch!!!\n");
   }

   // Driving loop
   while(true) {

      // Read voltages
      float APPS0_VAL = APPS0.read()*3.3; // times 3.3 becasue .read() returns value between 0 and 1
      float APPS1_VAL = APPS1.read()*3.3; // times 3.3 becasue .read() returns value between 0 and 1
      //DEBUG:
            // printf("APPS0 Value: %.3f\n", APPS0_VAL);
            // printf("APPS1 Value: %.3f\n\n", APPS1_VAL);
      if(!validateNOR(0, APPS0_VAL))
      {
         printf("ERROR 0: APPS0 Failure, voltage detected outside normal operating range\n");
      }
      if(!validateNOR(1, APPS1_VAL))
      {
         printf("ERROR 0: APPS1 Failure, voltage detected outside normal operating range\n");
      }


      // Calculate position
      float pos0 = calcPedalPos(0, APPS0_VAL);
      float pos1 = calcPedalPos(1, APPS1_VAL);
      if(abs(pos0-pos1) > 0.1) // implausible check: difference greater than 10%
      {
         printf("IMPLAUSIBILITY DETECTED, SHUTDOWN IMMINENT\n");
         // start a timer
         if(!timerStarted)
         {
            implausible_timer.start();
            timerStarted = true;
         }
         // continue checking this timer until it has surpassed 100ms
         if(implausible_timer.elapsed_time().count()/1000 > 100)
         {
            // stop power if > 100ms 
            // for now just print 0
            //while(true) // don't need to make it a sticky error
            {
               printf("ERROR 0: Power stopped due to implausibility\n");
            }
         }
      }
      else
      {
         implausible_timer.stop();
         implausible_timer.reset();
         timerStarted = false;
      }

      float pedal_position = (pos0+pos1)/2; // average of two sensors to get final pedal position
      validatePedalPos(pos0);
      validatePedalPos(pos1);
      validatePedalPos(pedal_position);
      printf("Pedal position 0: %.3f\tPedal position 1: %.3f\n", pos0, pos1);
      printf("Pedal posiiton: %.3f\%", pedal_position*100);
      printf("\n-----------\n\n\n");
      ThisThread::sleep_for(500ms); // make serial monitor easier to read, remove when done
   }
   
   return 0;
}
