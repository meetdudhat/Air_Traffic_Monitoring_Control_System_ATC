#include <stdio.h>
#include <errno.h>
#include <stdlib.h>
#include <string.h>
#include <sys/dispatch.h>
#include <iostream>
using namespace std;


typedef struct _pulse msg_header_t;

//Channel used for Inter-Process Communication between Operator and Computer System
#define ATTACH_POINT_oper_to_com "operator_to_computer"

//Packet(Data) transmitted to Computer System
typedef struct _my_data_operator {
    msg_header_t hdr;
    string task;
    float X,Y,Z, Speed_X,Speed_Y;
    int plane_id;
    string to_display;
    int to_display_time, collsion_pred_time;
} my_data_operator_t;



//This Function will Generate and Transmit message, Depending on Operator Choice.
int operator_commands (){

	my_data_operator_t msg;

	    int server_coid; //server connection ID.

	    if ((server_coid = name_open(ATTACH_POINT_oper_to_com, 0)) == -1) {
	        return EXIT_FAILURE;
	    }

	    msg.hdr.type = 0x00;
	    msg.hdr.subtype = 0x01;


	    repeat:
	    int ans;
	    int time;
	    cout<<"Operator Console"<<std::endl;
	    cout<<std::endl;
	    cout<<"1. Update Existing plane Coordinate "<<std::endl;
	    cout<<"2. See Specific Aircraft on Radar Display "<<std::endl;
	    cout<<"3. Display All Aircraft "<<std::endl;
	    cout<<"4. Change time for displaying the Radar Screen"<<std::endl;
	    cout<<"5. Change Alaram Prediciton time"<<std::endl;
	    cout<<std::endl;

	   cout<<"Enter your Choice :- ";
	   cin>>ans;
	   string str;
	   if (ans == 1)
	   {
		   msg.task = "Update";
		   cout<<std::endl;
		   cout<<"Enter plane id :- " <<std::endl; cin>>msg.plane_id;
		   cout<<"Enter X-Coordinate :- " <<std::endl; cin>>msg.X;
		   cout<<"Enter Y-Coordinate :- " <<std::endl; cin>>msg.Y;
		   cout<<"Enter Z-Corrdinate :- " <<std::endl; cin>>msg.Z;
		   cout<<"Enter X-direction_speed :- " <<std::endl; cin>>msg.Speed_X;
		   cout<<"Enter Y-Direction_speed :- " <<std::endl; cin>>msg.Speed_Y;
	   }
	   else
	   if (ans == 2)
	   {
		   msg.task = "Display";
		   cout<<std::endl;
		   cout<<"Enter Aircraft Number that you want to see on Display :- "<<std::endl;
		   cout<<"Example: 21,15,85,65,70,20"<<std::endl;
		   cin>>str;
		   msg.to_display = str;

	   }

	   else
	   if (ans == 3)
	   {
		   msg.task = "Display_All";
	   }

	   else
	   if (ans == 4)
	   {
		   msg.task = "Display_time_change";
		   cout<<std::endl;
		   cout<<"Enter new time in Seconds :- "<<std::endl;
		   cin>>time;
		   msg.to_display_time = time;
	   }
	   else
	   if (ans == 5)
	   {
		   msg.task = "Coll_pred_time";
		   cout<<std::endl;
		   cout<<"Enter new Collision prediction time in Seconds :- "<<std::endl;
		   cin>>time;
		   msg.collsion_pred_time = time;
	   }
	   else
	   {
		   cout<<"Invalid Input, Enter Valid Input";
		   goto repeat;
	   }


	    if (MsgSend(server_coid, &msg, sizeof(msg), NULL, 0) == -1)
	    {
	    	cout<<"Error"<<std::endl;
	    }
	    printf("Client sending   %s \n", msg.task);

	    name_close(server_coid);
	    return EXIT_SUCCESS;
}



int main() {



    int ret;


     printf("Running Client ... \n");

     ret = operator_commands();

     return ret;

}
