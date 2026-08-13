#include <iostream>
#include <fstream>
#include <vector>
#include <string.h>
#include <unistd.h>
#include <stdio.h>
#include <errno.h>
#include <stdlib.h>
#include <sys/dispatch.h>


using namespace std;

//Channel used for Inter-Process Communication between Radar and Computer System a
#define ATTACH_POINT_radar_to_computer "radar_to_computer"

typedef struct _pulse msg_header_t;

//Packet(Data) Transmitted to Computer System
typedef struct my_data_radar{
	msg_header_t hdr;
	int plane_id;
	float X, Y, Z;
	float Speed_X, Speed_Y;
}my_data_radar_t;


struct radar_scan{
	int plane_id;
	float X, Y, Z;
	float Speed_X, Speed_Y;
};


struct radar_scan* plane_info[90000];
int total_plane = 0;

//This is a client for Computer System, and it will transmit data to Computer System
int radar_commands_to_computer (void *arg){

	my_data_radar_t msg;

	    int server_coid; //server connection ID.

	    if ((server_coid = name_open(ATTACH_POINT_radar_to_computer, 0)) == -1) {
	        return EXIT_FAILURE;
	    }


	    /* We would have pre-defined data to stuff here */
	    msg.hdr.type = 0x00;
	    msg.hdr.subtype = 0x01;

	    msg.plane_id = ((struct radar_scan*)arg)->plane_id;
	    msg.X = ((struct radar_scan*)arg)->X;
	    msg.Y = ((struct radar_scan*)arg)->Y;
	    msg.Z = ((struct radar_scan*)arg)->Z;
	    msg.Speed_X = ((struct radar_scan*)arg)->Speed_X;
	    msg.Speed_Y = ((struct radar_scan*)arg)->Speed_Y;
	    cout<<"client Sending Detail of Aircraft :-  : "<<msg.plane_id<<std::endl;
	    if (MsgSend(server_coid, &msg, sizeof(msg), NULL, 0) == -1)
	    	    {
	    	    	cout<<"Error"<<std::endl;
	    	    }

	    name_close(server_coid);
	    return EXIT_SUCCESS;
}

//This function will read CSV file and transmit each Aircraft to Computer System through thread using radar_commands_to_computer function.
void Read_initial_csv()
{
	char buffer[FILENAME_MAX];
		    if (getcwd(buffer, FILENAME_MAX) != nullptr) {
		        cout << "Current directory is: " << buffer << endl;
		    } else {
		        cerr << "Error getting current directory" << endl;
		    }

	    ifstream file("radar_initial_scan.csv"); // open the CSV file

	    vector<string> lines; // vector to store each line of the CSV file

	    if (file.is_open()) {
	        string line;
	        cout<<"file opened"<<std::endl;
	        while (getline(file, line)) { // read each line of the file
	            lines.push_back(line); // add the line to the vector
	        }

	        file.close(); // close the file
	    }


	    string arr[lines.size()]; // create an array to store the lines
	    copy(lines.begin(), lines.end(), arr); // copy the lines from the vector to the array
	    int size = lines.size();

	//Start reading radar from line 1

	    for(int i=1; i< size; i++)
	    {
	    	float radar_array[6] ={0};
	    	int j=0;

	    	for (int k=0; arr[i][k] != '\0'; k++ )
	    	{
	    		if (arr[i][k] == ',')
	    		{
	    			j++;
	    		}
	    		else
	    		{
	    			radar_array[j] = radar_array[j]  * 10 + (arr[i][k] - 48);
	    		}

	    	}


	    		plane_info[total_plane] = (struct radar_scan*) malloc(sizeof(struct radar_scan));

	    		plane_info[total_plane]->plane_id = radar_array[0];
	    		plane_info[total_plane]->X = radar_array[1];
	    		plane_info[total_plane]->Y = radar_array[2];
	    		plane_info[total_plane]->Z = radar_array[3];
	    		plane_info[total_plane]->Speed_X = radar_array[4];
	    		plane_info[total_plane]->Speed_Y = radar_array[5];

	    		total_plane = total_plane + 1;

	    }


	    pthread_t tid[total_plane];

	    for(int i=0; i<total_plane; i++)
	    {
	    	//cout<<"create thread and call client function"<<std::endl;
	    	pthread_create(&tid[i], NULL,  (void* (*)(void*)) &radar_commands_to_computer, plane_info[i]);
	    }

	    for (int i=0; i<total_plane; i++)
	    {
	    	void* return_value =nullptr;
	    	pthread_join(tid[i], &return_value);
	    }



}

//////////////////////////////////////////////////////////////////////////////////////////////////
//////////////////////////////////////////////////////////////////////////////////////////////////
//////////////////////////////////////////////////////////////////////////////////////////////////
//////////////////////////////////////////////////////////////////////////////////////////////////


int main() {

	pthread_t tid;
	pthread_create(&tid, NULL, (void* (*)(void*)) &Read_initial_csv, NULL);
	void* return_value =nullptr;
	pthread_join(tid, &return_value);

	start:
	char input;
	cout<<"Add New Plane to Airspace :- (Y/N) "; cin>>input;

	if(input == 'Y' || input == 'y')
	{
		pthread_t tid;

		float plane_id, X, Y, Z, Speed_X, Speed_Y;
		cout<<"Enter Plane Number :- "<<std::endl; cin>>plane_id;
		cout<<"Enter X Co-ordinate :- "<<std::endl; cin>>X;
		cout<<"Enter Y Co-ordinate :- "<<std::endl; cin>>Y;
		cout<<"Enter Z Co-ordinate :- "<<std::endl; cin>>Z;
		cout<<"Enter Speed in X Direction :- "<<std::endl; cin>>Speed_X;
		cout<<"Enter Speed in Y Direction :- "<<std::endl; cin>>Speed_Y;

		plane_info[total_plane] = (struct radar_scan*) malloc(sizeof(struct radar_scan));

		plane_info[total_plane]->plane_id = plane_id;
		plane_info[total_plane]->X = X;
		plane_info[total_plane]->Y = Y;
		plane_info[total_plane]->Z = Z;
		plane_info[total_plane]->Speed_X = Speed_X;
		plane_info[total_plane]->Speed_Y = Speed_Y;



		pthread_create(&tid, NULL,  (void* (*)(void*)) &radar_commands_to_computer, plane_info[total_plane]);
		total_plane = total_plane + 1;
		void* return_value =nullptr;
		pthread_join(tid, &return_value);
		goto start;

	}
	else
	{
		goto start;
	}

    return 0;
}
