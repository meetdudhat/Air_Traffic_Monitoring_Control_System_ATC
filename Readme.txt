Project Name: Air Traffic Monitoring Control (ATC)
Source Code
---------------------------------------------------

Code Folder Contains 8 files:

1) Communication_System
Description:- This CPP file contains code for the communication system, which acts as a server for the computer system. All the messages received from the computer system are stored in a CSV file named "Communication_System.csv

 

2) Computer_system
Description:- This module serves as the central component of our design, acting as a server for both the Operator and Radar modules. Additionally, it acts as a client for the Communication System and Radar Screen modules. It is responsible for transmitting all necessary information to the respective modules and making changes based on operator commands.


3) Operator
Description:- This file acts as a client for the computer system and sends commands to make changes.

4) Radar
Description:- This file also acts as a client to the computer system. It reads all the aircraft information from the "radar_initial_scan.csv" file and transmits the aircraft details to the computer system. Additionally, this file provides an option for the user to manually enter more planes.


5) Radar_Screen
Description:- This file is responsible for saving all the aircraft coordinates received from the computer system to the "Display.csv" file. Additionally, it has the functionality to display specific aircraft coordinates upon request by the operator.

6) Radar_initial_scan.csv
Description:- This file contains the aircraft information that is used to load our system with the initial aircraft in the airspace.

7) Display.csv
Description:- This file is used to save the coordinates of aircraft, which can be helpful for debugging purposes.

8) Communication_System.csv
Description:- This file saves all the commands of the operator, important messages, and also alerts if two planes are colliding after X time.