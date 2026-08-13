#include <iostream>
#include <pthread.h>
#include <string.h>
#include <unistd.h>
#include <stdio.h>
#include <errno.h>
#include <stdlib.h>
#include <string.h>
#include <sys/dispatch.h>
#include<cmath>
using namespace std;

//Channel used for Inter-Process Communication between Computer System and Radar Display
#define ATTACH_POINT_Computer_to_display "computer_to_display"

//Channel used for Inter-Process Communication between Computer System and Communication System
#define ATTACH_POINT_computer_to_communication "computer_to_communication"

//Channel used for Inter-Process Communication between Operator and Computer System
#define ATTACH_POINT_operator_to_computer "operator_to_computer"

//Channel used for Inter-Process Communication between Radar and Computer System a
#define ATTACH_POINT_radar_to_computer "radar_to_computer"

//Used for inter-process communication, that new message reception
typedef struct _pulse msg_header_t;

//Packet(Data) received from Radar Module
typedef struct my_data_radar{
	msg_header_t hdr;
	int plane_id;
	float X, Y, Z;
	float Speed_X, Speed_Y;
}my_data_radar_t;

//Packet(Data) received from Operator Module
typedef struct _my_data_operator {
    msg_header_t hdr;
    string task;
    float X,Y,Z, Speed_X,Speed_Y;
    int plane_id;
    string to_display;
    int to_display_time, collsion_pred_time;
} my_data_operator_t;

//Packet(Data) transmitted to Communication System
typedef struct _my_data_communication {
    msg_header_t hdr;
    int time_passed;
    char message[500];
} _my_data_communication_t;

//Packet(Data) transmitted to Radar Display
typedef struct  _my_data_display{
    msg_header_t hdr;
    int time_passed;
    float X, Y, Z;
    char message[50];
    int plane_id;
    float Speed_X, Speed_Y;
} _my_data_display_t;

//Radar Structure, it is used to calculate the aircraft location
struct Radar_Scan{
	int plane_id;
	float X_old, Y_old, Z_old;
	float X, Y, Z;
	float Speed_X, Speed_Y;
	float X_next_loc, Y_next_loc;
	float X_col_pred_loc, Y_col_pred_loc;
	int In_Air_Space;
};

//Message which is passed as an argument to a function which will transmit the message to Communication System
struct computer_to_comm_message{
	string message;
};

struct compuation_to_display{
	int plane_id;
	float X, Y, Z;
	float Speed_X, Speed_Y;
};

struct operator_command{
	string task;
	float X,Y,Z, Speed_X,Speed_Y;
    int plane_id;;
	string to_display;
};

//It is a pointer of Radar_scan Structure
struct radar_pointer {
    Radar_Scan* p_radar1;
    Radar_Scan* p_radar2;
};


struct operator_out {
	string task;
	int display_array[10];
	Radar_Scan* p_radar;
};


//Initial there are Zero plane, before Radar Scan has Began
int total_planes = 0;

//Global Structure that are used throught the code
struct Radar_Scan* Radarr[90000];
struct operator_command* command_received;

//Initial Simulation Time
int time_passed = 0;

//operator_command_for_display it is used to transmit data to Radar Display, Depending on Operator Command
//By Default, we are sending all plane details to Radar Display
string operator_command_for_display = "Display_All";

//It is array, which will contain the Specific plane  that Operator wish to see on Radar Display
int display_specific_plane_list[10];

//Refresh Time to transmit data to Display,  By default we are sending every 1 Second.
int to_display_time = 1;

//Collision Alarm time, By Default it is 10 Second
int collsion_pred_time = 10;
int ret;


//computer to communication system (client function)
//This function transmit the data/message to Communication System
int computer_commands_to_communication (void *arg){

		_my_data_communication_t msg;
	    int server_coid; //server connection ID.

	    if ((server_coid = name_open(ATTACH_POINT_computer_to_communication, 0)) == -1) {
	        return EXIT_FAILURE;
	    }

	    msg.hdr.type = 0x00;
	    msg.hdr.subtype = 0x01;

	    msg.time_passed = time_passed;
	    strncpy(msg.message, ((struct computer_to_comm_message*)arg)->message.c_str(), sizeof(msg.message));

	    if (MsgSend(server_coid, &msg, sizeof(msg), NULL, 0) == -1)
	    	    {
	    	    	cout<<"Error"<<std::endl;
	    	    }
	    printf("Client sending message to Computer system :-  %s \n", msg.message);



	    name_close(server_coid);
	    return EXIT_SUCCESS;
}


//This function is used to update plane Coordinates and speed Requested by Operator
void* update_radar (void* arg)
{
    radar_pointer* p_arg = static_cast<radar_pointer*>(arg);
    Radar_Scan* Radar = p_arg->p_radar1;
    Radar_Scan* Radar1 = p_arg->p_radar2;

    if (Radar->plane_id == Radar1->plane_id)
    {
    Radar->X = Radar1->X;
    Radar->Y = Radar1->Y;
    Radar->Z = Radar1->Z;
    Radar->Speed_X = Radar1->Speed_X;
    Radar->Speed_Y = Radar1->Speed_Y;
    }
	return NULL;
}

//This function debug the Command/Message Received from the Operator.
//Depending on the command Received, this function create control signal.
//This function will debug the  Task which are :-
// 1. Update Existing plane Coordinate
// 2. See Specific Aircraft on Radar Display
// 3. Display All Aircraft
// 4. Change time for displaying the Radar Screen
// 5. Change Alaram Prediciton time

void* Operator(void* command){

	operator_out* to_computation;
	struct computer_to_comm_message* task;
	task = (struct computer_to_comm_message*) malloc(sizeof(struct computer_to_comm_message));
	to_computation = (struct operator_out*) malloc(sizeof(struct operator_out));
	to_computation->p_radar = (struct Radar_Scan*) malloc(sizeof(struct Radar_Scan));

	if (((struct operator_command*)command)->task == "Display")
	{
		to_computation->task = "Display";

		task->message = "OPERATOR COMMAND, Display Specific planes with plane id :- " + ((struct operator_command*)command)->to_display;
		ret = computer_commands_to_communication(task);

		cout<<"Display Specific Aircraft received from operator :- Debugging"<<std::endl;
		operator_command_for_display = "Specific_planes";

		cout<<std::endl;

		int str_len = ((struct operator_command*)command)->to_display.length();
		int array[str_len] = {0};

		int j=0,i;

		for (i=0; ((struct operator_command*)command)->to_display[i] != '\0'; i++)
		{
			if (((struct operator_command*)command)->to_display[i] == ',')
			{
				j++;
			}
			else
			{
				array[j] = array[j] * 10 + (((struct operator_command*)command)->to_display[i] - 48);
			}
		}

		for(int i=0; i<=j; i++)
		{
			to_computation->display_array[i] = array[i];
		}
	}

	if (((struct operator_command*)command)->task == "Update")
	{
		to_computation->task = "Update";

		task->message = "OPERATOR COMMAND, Update coordinates of plane id :- " + to_string(((struct operator_command*)command)->plane_id);
		ret = computer_commands_to_communication(task);

		operator_command_for_display = "Display_All";

		cout<<"Update command received from operator :- Debugging"<<std::endl;
		cout<<std::endl;

		to_computation->p_radar->plane_id = ((struct operator_command*)command)->plane_id;
		to_computation->p_radar->X = ((struct operator_command*)command)->X;
		to_computation->p_radar->Y = ((struct operator_command*)command)->Y;
		to_computation->p_radar->Z = ((struct operator_command*)command)->Z;
		to_computation->p_radar->Speed_X = ((struct operator_command*)command)->Speed_X;
		to_computation->p_radar->Speed_Y = ((struct operator_command*)command)->Speed_Y;
	}

	if (((struct operator_command*)command)->task == "Display_All")
	{
		operator_command_for_display = "Display_All";
		task->message = "OPERATOR COMMAND, Display All Aircraft";
		ret = computer_commands_to_communication(task);

	}

	if (((struct operator_command*)command)->task == "Display_time_change")
	{
		to_computation->task = "Display_time_change";
	}

	if (((struct operator_command*)command)->task == "Coll_pred_time")
	{
		to_computation->task = "Coll_pred_time";
	}



	return to_computation; //array to update plane and planes to display
}


//This function will capture data/Packet which are transmitted by Radar
//All the Aircraft/Plane details are save in Radar_Scan Structure
int server_communication_for_radar() {

   name_attach_t *attach;
   my_data_radar_t msg;
   int rcvid;
   printf("Running Server 0 ... \n");
   /* Create a local name (/dev/name/local/...) */
   if ((attach = name_attach(NULL, ATTACH_POINT_radar_to_computer, 0)) == NULL) {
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

	    	  int found_status = 0;
	    	  //Check New plane/Aircraft Entered in Airspace
	    	  for(int i=0; i<total_planes;i++)
	    	  {
	    		  if(Radarr[i]->plane_id == msg.plane_id  && Radarr[i]->In_Air_Space == 1)
	    		  {
	    			  found_status = 1;
	    		  }
	    	  }

	    	  if(found_status == 0)
	    	  {
	    		  Radarr[total_planes] = (struct Radar_Scan*) malloc(sizeof(struct Radar_Scan));

	    		  Radarr[total_planes]->X= msg.X;
	    		  Radarr[total_planes]->Y=msg.Y;
	    		  Radarr[total_planes]->Z=msg.Z;
	    		  Radarr[total_planes]->plane_id = msg.plane_id;
	    		  Radarr[total_planes]->Speed_X =msg.Speed_X;
	    		  Radarr[total_planes]->Speed_Y =msg.Speed_Y;

	    		  cout<<"New Plane Enter Air Space :- "<<Radarr[total_planes]->plane_id<<std::endl;

	    		  struct computer_to_comm_message* plane_added_msg;
	    		  plane_added_msg = (struct computer_to_comm_message*) malloc(sizeof(struct computer_to_comm_message));

	    		  plane_added_msg->message = "New Plane Enter Air Space :- " + to_string(Radarr[total_planes]->plane_id);

	    		  ret = computer_commands_to_communication(plane_added_msg);

	    		  total_planes = total_planes + 1;
	    	  }

	    	  else
	    	  {
	    		  cout<<"Cannot Add Plane id :- "<<msg.plane_id<< " Because it already exist"<<std::endl;

	    		  struct computer_to_comm_message* plane_error_msg;
	    		  plane_error_msg = (struct computer_to_comm_message*) malloc(sizeof(struct computer_to_comm_message));

	    		  plane_error_msg->message = "Cannot Add Plane id :- " + to_string(msg.plane_id) + " Because it already exist";
	    		  ret = computer_commands_to_communication(plane_error_msg);

	    	  }

	      }
	   }
       MsgReply(rcvid, EOK, 0, 0);

   }

   /* Remove the name from the space */
   name_detach(attach, 0);

   return EXIT_SUCCESS;
}

//This function will capture data/Packet which are transmitted by Operator
//Depending on commands received, the operator will function.
int server_communication_operator() {

   name_attach_t *attach;
   my_data_operator_t msg;
   int rcvid;
   printf("Running Server1 ... \n");

   if ((attach = name_attach(NULL, ATTACH_POINT_operator_to_computer, 0)) == NULL) {
       return EXIT_FAILURE;
   }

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

	    	  command_received = (struct operator_command*) malloc(sizeof(struct operator_command));
	    	  command_received->task = msg.task;

	    	  command_received->plane_id = msg.plane_id;
	    	  command_received->X = msg.X;
	    	  command_received->Y = msg.Y;
	    	  command_received->Z = msg.Z;
	    	  command_received->Speed_X = msg.Speed_X;
	    	  command_received->Speed_Y = msg.Speed_Y;

	    	  command_received->to_display = msg.to_display;

	    	  string task((msg.task));
	    	  cout<<task<<std::endl;

	    	  pthread_t tid;
	    	  pthread_create(&tid, NULL, &Operator, command_received);
	    	  void* return_value2 =nullptr;
	    	  pthread_join(tid, &return_value2);   //computation output

	    	  if (((struct operator_out*)return_value2 )->task == "Display")
	    	  {
	    		  cout<<"Display specific plane to radar"<<std::endl;
	    		  int size = sizeof(((struct operator_out*)return_value2)->display_array) / sizeof(((struct operator_out*)return_value2)->display_array[0]);

	    		  for(int i=0; i<size ; i++)
	    		  {
	    			  display_specific_plane_list[i] = ((struct operator_out*)return_value2)->display_array[i];
	    		  }

	    	  }

	    	  else
	    	  if (((struct operator_out*)return_value2)->task == "Update")
	    	  {
	    		  cout<<"Updating plane Coordinates"<<std::endl;

	    		  int update_status = 0;

	    		  for(int i=0; i<total_planes; i++)
	    		  {
	    			  if(((struct operator_out*)return_value2)->p_radar->plane_id == Radarr[i]->plane_id)
	    			  {
	    				  cout<<"Updating coordinates of Plane id :-" << ((struct operator_out*)return_value2)->p_radar->plane_id <<" Completed" <<std::endl;
	    				  cout<<"Old Coordinates"<<std::endl;
	    				  cout<<Radarr[i]->X <<"  " <<Radarr[i]->Y<<std::endl;
	    				  struct radar_pointer arg = {Radarr[i], ((struct operator_out*)return_value2)->p_radar};
	    				  update_radar(&arg);
	    				  cout<<"New Coordinates"<<std::endl;
	    				  cout<<Radarr[i]->X <<"  " <<Radarr[i]->Y<<std::endl;

	    				  update_status = 1;
	    			  }

	    		  }

	    		  if(update_status == 1)
	    		  {
	    			  struct computer_to_comm_message* update_message;
	    			  update_message = (struct computer_to_comm_message*) malloc(sizeof(struct computer_to_comm_message));

	    			  update_message->message = "Update of plane id :- " + to_string(((struct operator_out*)return_value2)->p_radar->plane_id) +" Completed";

	    			  ret = computer_commands_to_communication(update_message);

	    		  }
	    		  else
	    		  {
	    			  struct computer_to_comm_message* update_message;
	    			  update_message = (struct computer_to_comm_message*) malloc(sizeof(struct computer_to_comm_message));

	    			  update_message->message = "Update of plane id :- " + to_string(((struct operator_out*)return_value2)->p_radar->plane_id) +" Failed, No Plane exit";

	    			  ret = computer_commands_to_communication(update_message);
	    		  }


	    	  }

	    	  else
	    	  if (((struct operator_out*)return_value2)->task == "Display_time_change")
	    	  {
	    		  to_display_time = msg.to_display_time;

	    		  struct computer_to_comm_message* update_message;
	    		  update_message = (struct computer_to_comm_message*) malloc(sizeof(struct computer_to_comm_message));

	    		  update_message->message = "OPERATOR COMMAND, Change in to Display time to Display Changed, new time :- " + to_string(msg.to_display_time) ;
	    		  ret = computer_commands_to_communication(update_message);
	    	  }

	    	  else
		      if (((struct operator_out*)return_value2)->task == "Coll_pred_time")
		      {
		    	  collsion_pred_time = msg.collsion_pred_time;

		    	  struct computer_to_comm_message* update_message;
		    	  update_message = (struct computer_to_comm_message*) malloc(sizeof(struct computer_to_comm_message));

	    		  update_message->message = "OPERATOR COMMAND, Change in to Collsion Prediction time, new time :- " + to_string(msg.collsion_pred_time) ;

		    	  ret = computer_commands_to_communication(update_message);

		      }



	      }
	   }

       MsgReply(rcvid, EOK, 0, 0);

   }

   /* Remove the name from the space */
   name_detach(attach, 0);

   return EXIT_SUCCESS;
}



//computer to display communication(client Function)
//This function transmit the data/message to Display, that Computer system is Ready to transmit packets
int client_for_display_start_packet() {

	_my_data_display_t msg;

    int server_coid; //server connection ID.

    if ((server_coid = name_open(ATTACH_POINT_Computer_to_display, 0)) == -1) {
        return EXIT_FAILURE;
    }


    /* We would have pre-defined data to stuff here */
    msg.hdr.type = 0x00;
    msg.hdr.subtype = 0x01;
    msg.time_passed = time_passed;

    strcpy(msg.message, "Start\0");

    if (MsgSend(server_coid, &msg, sizeof(msg), NULL, 0) == -1)
    {
    	cout<<"Error"<<std::endl;
    }
    printf("Client sending   :- %s \n", msg.message);

    name_close(server_coid);
    return EXIT_SUCCESS;
}

//computer to display communication(client Function)
//This function transmit the data/message to Display, that Computer system has transmitted all the packets
int client_for_display_end_packet() {

	_my_data_display_t msg;

    int server_coid; //server connection ID.

    if ((server_coid = name_open(ATTACH_POINT_Computer_to_display, 0)) == -1) {
        return EXIT_FAILURE;
    }


    /* We would have pre-defined data to stuff here */
    msg.hdr.type = 0x00;
    msg.hdr.subtype = 0x01;


    strcpy(msg.message, "End\0");

    if (MsgSend(server_coid, &msg, sizeof(msg), NULL, 0) == -1)
    {
    	cout<<"Error"<<std::endl;
    }
    printf("Client sending   :- %s \n", msg.message);

    name_close(server_coid);
    return EXIT_SUCCESS;
}


//computer to display communication(client Function)
//This function transmit the data/message to Display about the current coordinates of Aircraft
int client_for_display_coordinate_packet(void *arg) {

	_my_data_display_t msg;

    msg.X = ((struct compuation_to_display*)arg)->X;
    msg.Y = ((struct compuation_to_display*)arg)->Y;
    msg.plane_id = ((struct compuation_to_display*)arg)->plane_id;
    msg.Z =  ((struct compuation_to_display*)arg)->Z;
    msg.Speed_X = ((struct compuation_to_display*)arg)->Speed_X;
    msg.Speed_Y = ((struct compuation_to_display*)arg)->Speed_Y;
    int server_coid; //server connection ID.

    if ((server_coid = name_open(ATTACH_POINT_Computer_to_display, 0)) == -1)
    {
        return EXIT_FAILURE;
    }


    /* We would have pre-defined data to stuff here */
    msg.hdr.type = 0x00;
    msg.hdr.subtype = 0x01;


    strcpy(msg.message, "Entry\0");

    if (MsgSend(server_coid, &msg, sizeof(msg), NULL, 0) == -1)
    {
    	cout<<"Error"<<std::endl;
    }
    printf("Client sending   :- %s \n", msg.message);

    name_close(server_coid);

    return EXIT_SUCCESS;
}


//This Function is used to predict future location of Aircraft.
void* Predicted_location(void* Radar){

	//prediction formula at X second
	((struct Radar_Scan*)Radar)->X_next_loc =  ((struct Radar_Scan*)Radar)->X + ((((struct Radar_Scan*)Radar) -> Speed_X/3.6) * to_display_time);
	((struct Radar_Scan*)Radar)->Y_next_loc =  ((struct Radar_Scan*)Radar)->Y + ((((struct Radar_Scan*)Radar) -> Speed_X/3.6) * to_display_time);

	//prediction formula at Collsion pred. second
	((struct Radar_Scan*)Radar)->X_col_pred_loc =  ((struct Radar_Scan*)Radar)->X + ((((struct Radar_Scan*)Radar) -> Speed_X/3.6) * collsion_pred_time);
	((struct Radar_Scan*)Radar)->Y_col_pred_loc =  ((struct Radar_Scan*)Radar)->Y + ((((struct Radar_Scan*)Radar) -> Speed_Y/3.6) * collsion_pred_time);

	//Preserving Old values
	((struct Radar_Scan*)Radar)->X_old = ((struct Radar_Scan*)Radar)->X;
	((struct Radar_Scan*)Radar)->Y_old = ((struct Radar_Scan*)Radar)->Y;
	((struct Radar_Scan*)Radar)->Z_old = ((struct Radar_Scan*)Radar)->Z;

	//Updating location
	((struct Radar_Scan*)Radar)->X = ((struct Radar_Scan*)Radar)->X_next_loc ;
	((struct Radar_Scan*)Radar)->Y = ((struct Radar_Scan*)Radar)->Y_next_loc ;

	return Radar;
}

//This function Check that, Is aircraft is in Range or Not
void* Check_range(void* Radar){

	if ( (((struct Radar_Scan*)Radar)->X <= 100000) && (((struct Radar_Scan*)Radar)->Y <= 100000)  && (((struct Radar_Scan*)Radar)->Z >= 15000)  && (((struct Radar_Scan*)Radar)->Z <= 25000))
	{
		((struct Radar_Scan*)Radar)->In_Air_Space = 1;
		cout<<"Plane id :- " <<((struct Radar_Scan*)Radar)->plane_id << "  in radar range"<<std::endl;
	}
	else
	{
		((struct Radar_Scan*)Radar)->In_Air_Space = 0;
	}

	return NULL;
}

//This Function is used to predict any collision after X Seconds.
//If it found collision, then it will transmit Alert Message To Communication System
void* Collision_Alert_system(float Alert[][4]){
	cout<< "Collision Avoidance of Aircraft Started " << std::endl;
	int collsion_state = 0;

	for (int i = 0; i< total_planes; i++)
	{
		for (int j=0; j<total_planes; j++)
		{
			if (i != j  && Alert[i][1] != 0.0 && Alert[i][2] != 0.0 && Alert[j][1] != 0 && Alert[j][2] != 0 && Alert[i][0] != Alert[j][0])
			{
				float distance_x = abs(Alert[i][1] - Alert[j][1]);
				float distance_y = abs(Alert[i][2] - Alert[j][2]);
				float distance_z = abs(Alert[i][3] - Alert[j][3]);

				if (distance_x <= 3000 && distance_y <= 3000 && distance_z <=1000)
				{
					cout<<"collision should happen  between plane id "<< Alert[i][0] <<" and " << Alert[j][0] << " of both the planes" <<std::endl;
					string message;
					struct computer_to_comm_message* messages;
					messages = (struct computer_to_comm_message*) malloc(sizeof(struct computer_to_comm_message));

					messages->message = "##########################ALERT#############################";
					ret = computer_commands_to_communication(messages);


					messages->message = "collision should happen  between plane id " + to_string(Alert[i][0]) + " and " + to_string(Alert[j][0]) + " of both the planes";
					cout<<"Sending Collision information to Communication System"<<std::endl;
					ret = computer_commands_to_communication(messages);

					messages->message = "#######################################################";

					ret = computer_commands_to_communication(messages);
					collsion_state = 1;
				}
			}
		}
	}

	if(collsion_state == 0)
	{
		cout<<"NO Collision in next 10 Second"<<std::endl;
	}
	cout<<std::endl;
	return NULL;
}



//It is Main Function of Computer System, that will Predict each aircraft next location on thread.
//This function also check the possibility of Collision, and transmit the Data to Display on thread, Every refresh rate.
void* computer_system_main ()
{
	while(1)
	{

	float collsion_pred_loc_array[total_planes][4];
	float next_loc_array[total_planes][6];

	pthread_t tid[total_planes];
	cout<<"Total Planes in database :- " <<total_planes<<std::endl;

	for (int i=0; i<total_planes; i++)

	{
		Check_range(Radarr[i]);

		if (Radarr[i]->In_Air_Space == 1)
		{
			pthread_create(&tid[i], NULL, &Predicted_location, Radarr[i]);
			cout<<"Thread Number "<<i<< " Started to Predict next location"<<std::endl;
			cout<<std::endl;
		}

	}

	for (int i=0; i<total_planes; i++)
	{
		if (Radarr[i]->In_Air_Space == 1)
		{
			void* return_value =nullptr;
			pthread_join(tid[i], &return_value);

			cout<<"Thread Number "<<i <<" Prediction Completed"<<std::endl;


			collsion_pred_loc_array[i][0] = ((struct Radar_Scan*)return_value)->plane_id;
			collsion_pred_loc_array[i][1] = ((struct Radar_Scan*)return_value)->X_col_pred_loc;
			collsion_pred_loc_array[i][2] = ((struct Radar_Scan*)return_value)->Y_col_pred_loc;
			collsion_pred_loc_array[i][3] = ((struct Radar_Scan*)return_value)->Z;

			next_loc_array[i][0] = ((struct Radar_Scan*)return_value)->plane_id;
			next_loc_array[i][1] = ((struct Radar_Scan*)return_value)->X_old;
			next_loc_array[i][2] = ((struct Radar_Scan*)return_value)->Y_old;
			next_loc_array[i][3] = ((struct Radar_Scan*)return_value)->Z_old;
			next_loc_array[i][4] = ((struct Radar_Scan*)return_value)->Speed_X;
			next_loc_array[i][5] = ((struct Radar_Scan*)return_value)->Speed_Y;
		}
		else  //out of range planes

		{
			collsion_pred_loc_array[i][0] = 0.00;
			collsion_pred_loc_array[i][1] = 0.00;
			collsion_pred_loc_array[i][2] = 0.00;
			collsion_pred_loc_array[i][3] = 0.00;


			next_loc_array[i][0] = 0.00;
			next_loc_array[i][1] = 0.00;
			next_loc_array[i][2] = 0.00;
			next_loc_array[i][3] = 0.00;
			next_loc_array[i][4] = 0.00;
			next_loc_array[i][5] = 0.00;

		}
	}

	cout<<std::endl;
	Collision_Alert_system(collsion_pred_loc_array);

	if (operator_command_for_display == "Display_All")
	{


	 struct computer_to_comm_message* display_message;
	 display_message = (struct computer_to_comm_message*) malloc(sizeof(struct computer_to_comm_message));
	 display_message->message = "Displaying ALL planes to RADAR SCREEN";
	 ret = computer_commands_to_communication(display_message);


	 ret = client_for_display_start_packet();


	 for(int i = 0; i<total_planes; i++)
	 {
		 if (next_loc_array[i][1] != 0.0 && next_loc_array[i][2] != 0)
		 {
			 struct compuation_to_display* send_data;
			 send_data = (struct compuation_to_display*) malloc(sizeof(struct compuation_to_display));
			 send_data->plane_id = next_loc_array[i][0];
			 send_data->X = next_loc_array[i][1];
			 send_data->Y = next_loc_array[i][2];
			 send_data->Z = next_loc_array[i][3];
			 send_data->Speed_X = next_loc_array[i][4];
			 send_data->Speed_Y = next_loc_array[i][5];
			 pthread_create(&tid[i], NULL,  (void* (*)(void*)) &client_for_display_coordinate_packet, send_data);
			 cout<<"Thread Number "<<i<< " Started to transmit coordinates to display"<<std::endl;

		 }

	 }
	 		//for loop all Plane list

	 for(int i=0;i<total_planes;i++)
	 {
		 if (next_loc_array[i][1] != 0.0 && next_loc_array[i][2] != 0)
		 {
			 void* return_value =nullptr;
			 pthread_join(tid[i], &return_value);
			 cout<<"Thread Number "<<i<< " transmission to display completed"<<std::endl;

		 }

	 }
	 ret = client_for_display_end_packet();

	}

	else
	if (operator_command_for_display == "Specific_planes")
	{

		int k=0;
		float new_array_to_display[10][6];


		for (int i=0; i<total_planes; i++)
		{
			for(int j=0; j<=10; j++)
			{
				if (Radarr[i]->plane_id == display_specific_plane_list[j]  && Radarr[i]->In_Air_Space == 1 && display_specific_plane_list[j] != 0)
				{
					cout<<"Plane id number :-  "	<<	Radarr[i]->plane_id <<std::endl;
					//create new Array that will display specific aircraft requested by Operator
					new_array_to_display[k][0] = Radarr[i]->plane_id;
					new_array_to_display[k][1] = Radarr[i]->X;
					new_array_to_display[k][2] = Radarr[i]->Y;
					new_array_to_display[k][3] = Radarr[i]->Z;
					k++;
				}

			}
		}


		 struct computer_to_comm_message* display_specific_message;
		 display_specific_message = (struct computer_to_comm_message*) malloc(sizeof(struct computer_to_comm_message));
		 display_specific_message->message = "Displaying Specific planes to RADAR SCREEN Plane ID";
		 ret = computer_commands_to_communication(display_specific_message);

		 ret = client_for_display_start_packet();

		for (int i=0; i<k; i++)
		{
			struct compuation_to_display* send_data;
			send_data = (struct compuation_to_display*) malloc(sizeof(struct compuation_to_display));
			send_data->plane_id = new_array_to_display[i][0];
			send_data->X = new_array_to_display[i][1];
			send_data->Y = new_array_to_display[i][2];
			send_data->Z = new_array_to_display[i][3];
			send_data->Speed_X = new_array_to_display[i][4];
			send_data->Speed_Y = new_array_to_display[i][5];

			struct computer_to_comm_message* display_specific_pane_id_message;
			display_specific_pane_id_message = (struct computer_to_comm_message*) malloc(sizeof(struct computer_to_comm_message));
			display_specific_pane_id_message->message = to_string(send_data->plane_id);
			ret = computer_commands_to_communication(display_specific_pane_id_message);

			pthread_create(&tid[i], NULL,  (void* (*)(void*)) &client_for_display_coordinate_packet, send_data);
			cout<<"Thread Number "<<i<< " Started to transmit coordinates to display"<<std::endl;
		}

		for (int i; i<k; i++)
		{
			void* return_value =nullptr;
			pthread_join(tid[i], &return_value);
			cout<<"Thread Number "<<i<< " transmission to display completed"<<std::endl;

		}

		ret = client_for_display_end_packet();

	}
	usleep(to_display_time*1000000);
	time_passed = time_passed + to_display_time;
	}
	return 0;

}

//////////////////////////////////////////////////////////////////////////////////////////////////
//////////////////////////////////////////////////////////////////////////////////////////////////
//////////////////////////////////////////////////////////////////////////////////////////////////
//////////////////////////////////////////////////////////////////////////////////////////////////

int main(){


	pthread_t tid1, tid2, tid3;
	pthread_create(&tid1, NULL, (void* (*)(void*)) &server_communication_for_radar, NULL);
	pthread_create(&tid2, NULL, (void* (*)(void*)) &server_communication_operator, NULL);
	pthread_create(&tid3, NULL, (void* (*)(void*)) &computer_system_main, NULL);

	void* return_value2 =nullptr;
	pthread_join(tid1, &return_value2);

	void* return_value =nullptr;
	pthread_join(tid2, &return_value);

	void* return_value3 =nullptr;
	pthread_join(tid3, &return_value3);
	return 0;
}
