#include <stdio.h>
#include <errno.h>
#include <stdlib.h>
#include <string.h>
#include <sys/dispatch.h>
#include <iostream>
#include<fstream>
using namespace std;

//Channel used for Inter-Process Communication between Computer System and Radar Display
#define ATTACH_POINT_Computer_to_Radar "computer_to_display"

typedef struct _pulse msg_header_t;

//Packet(Data) Received at Radar Display
typedef struct _my_data {
    msg_header_t hdr;
    int time_passed;
    float X, Y, Z;
    char message[50];
    int plane_id;
    float Speed_X, Speed_Y;
} my_data_t;


//This Function will write message to CSV File.
void write_csv_file(string& str)
{

	ofstream display;
	display.open("Display.csv", ios::app);


	display<<str<<"\n";
}

//This Function will delete all the content of the log file.
void delete_old_content()
{
	ofstream display;
	display.open("Display.csv", ofstream::trunc);
	display.close();
}

//This function will received all the packets which are transmitted from Computer System and save them to lo0g file.
int server() {
   name_attach_t *attach;
   my_data_t msg;
   int rcvid;

   delete_old_content();
   /* Create a local name (/dev/name/local/...) */
   if ((attach = name_attach(NULL, ATTACH_POINT_Computer_to_Radar, 0)) == NULL) {
       return EXIT_FAILURE;
   }


   /* Do your MsgReceive's here now with the chid */
   while (1) {

       rcvid = MsgReceive(attach->chid, &msg, sizeof(msg), NULL);


       if (rcvid == -1) {/* Error condition, exit */
           break;
       }

       if (rcvid == 0) {/* Pulse received */
           switch (msg.hdr.code) {
           case _PULSE_CODE_DISCONNECT:

               ConnectDetach(msg.hdr.scoid);
               break;
           case _PULSE_CODE_UNBLOCK:

               break;
           default:

               break;
           }
           continue;
       }

       /* name_open() sends a connect message, must EOK this */
       if (msg.hdr.type == _IO_CONNECT ) {
           MsgReply( rcvid, EOK, NULL, 0 );
           continue;
       }

       /* Some other QNX IO message was received; reject it */
       if (msg.hdr.type > _IO_BASE && msg.hdr.type <= _IO_MAX ) {
           MsgError( rcvid, ENOSYS );
           continue;
       }



	   if (msg.hdr.type == 0x00) {
	      if (msg.hdr.subtype == 0x01) {
              /* A message (presumable ours) received, handle */

              string string_msg((msg.message));
              //cout<<string_msg<<std::endl;

              	 if(string_msg == "End")
              	 {
              		 cout<<std::endl;
              		 string str;
              		 str= "\n";
              		 write_csv_file(str);
              	 }

                 if(string_msg == "Entry")
                 {
                	 cout<<"Plane id :- "<<msg.plane_id<<"  X = "<<msg.X <<"  Y = "<<msg.Y <<" Z = "<<msg.Z<<std::endl;
                	 string str ;
                	 str = "Plane id :- " + to_string(msg.plane_id) + "  X = " + to_string(msg.X) + "  Y = " + to_string(msg.Y) +  " Z = "+ to_string(msg.Z)  + " X-Speed = " + to_string(msg.Speed_X) + " Y-Speed = " + to_string(msg.Speed_Y) ;
                	 write_csv_file(str);
                 }

                 if(string_msg == "Start")
                 {
                	 cout<<"At " <<msg.time_passed << " Second" <<std::endl;
                	 string str;
                	 str= "At " + to_string(msg.time_passed) + " Second";
                	 write_csv_file(str);
                 }

	      }
	   }

       MsgReply(rcvid, EOK, 0, 0);

   }

   /* Remove the name from the space */
   name_detach(attach, 0);

   return EXIT_SUCCESS;
}




int main() {
   // int ret;

    pthread_t tid;
    pthread_create(&tid, NULL, (void* (*)(void*)) &server, NULL);

    void* return_value =nullptr;
    pthread_join(tid, &return_value);

    printf("Running Server ... \n");
    //ret = server();


   // return ret;
}
