#include <stdio.h>
#include <errno.h>
#include <stdlib.h>
#include <string.h>
#include <sys/dispatch.h>
#include <iostream>
#include<fstream>

using namespace std;

//Channel used for Inter-Process Communication between Computer System and Communication System
#define ATTACH_POINT_computer_to_communication "computer_to_communication"

typedef struct _pulse msg_header_t;

//This function will save all the received message  from Computer System to csv file
void write_csv_file(string& str)
{

	ofstream display;
	display.open("Communication_System.csv", ios::app);


	display<<str<<"\n";
}

//This Function is used to delete all the content of csv file, Every time we call this function
void delete_old_content()
{
	ofstream display;
	display.open("Communication_System.csv", ofstream::trunc);
	display.close();
}

//Packet(Data) received at Communication System
typedef struct _my_data {
    msg_header_t hdr;
    int time_passed;
    char message[500];
} my_data_t_computer;

/*** Server Side of the code ***/
//This function will Capture all the messages transmitted from Computer System and Save the messages to Log file.
int server_communication() {

   name_attach_t *attach;
   my_data_t_computer msg;
   int rcvid;
   delete_old_content();
   /* Create a local name (/dev/name/local/...) */
   if ((attach = name_attach(NULL, ATTACH_POINT_computer_to_communication, 0)) == NULL) {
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

	    	  string string_msg((msg.message));
	    	  cout<<string_msg<<std::endl;
	    	  string time_passed = "AT time = " + to_string(msg.time_passed) + " :" + string_msg;
	    	  write_csv_file(time_passed);

	      }
	   }

       MsgReply(rcvid, EOK, 0, 0);

   }

   /* Remove the name from the space */
   name_detach(attach, 0);

   return EXIT_SUCCESS;
}



int main(int argc, char **argv) {


    pthread_t tid;
    pthread_create(&tid, NULL, (void* (*)(void*)) &server_communication, NULL);

    void* return_value =nullptr;
    pthread_join(tid, &return_value);

    printf("Running Server ... \n");



}
