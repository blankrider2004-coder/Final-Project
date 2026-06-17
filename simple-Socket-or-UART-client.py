# Author: Phillip Jones
# Date: 08/19/2022, updated 05/25/2023, updated 07/13/2023
# Description: Simple client for sending/recieveing information using a UART interface, or Network Socket
#              to either a mock CyBot server, or the actual CyBot

# General Python tutorials (W3schools):  https://www.w3schools.com/python/

# Serial library:  https://pyserial.readthedocs.io/en/latest/shortintro.html 
# import serial  # If using UART option (i.e., using a physical cable), then make sure serial library has been installed, and uncomment this line.
import time # Time library   
# Socket library:  https://realpython.com/python-sockets/  
# See: Background, Socket API Overview, and TCP Sockets  
import socket   
import numpy as np
import matplotlib.pyplot as plt

# Choose to create either a UART or TCP port socket to communicate with Cybot (Not both!!: I.e, comment out the one not being used)
# UART BEGIN
#cybot = serial.Serial('COM100', 115200)  # UART (Make sure you are using the correct COM port and Baud rate!!)
# UART END

# TCP Socket BEGIN (See Echo Client example): https://realpython.com/python-sockets/#echo-client-and-server
HOST = "192.168.1.1"  # The server's hostname or IP address
PORT = 288        # The port used by the server
cybot_socket = socket.socket(socket.AF_INET, socket.SOCK_STREAM)  # Create a socket object
cybot_socket.connect((HOST, PORT))   # Connect to the socket  (Note: Server must first be running)
                      
cybot = cybot_socket.makefile("rbw", buffering=0)  # makefile creates a file object out of a socket:  https://pythontic.com/modules/socket/makefile
# TCP Socket END

# Send some text: Either 1) Choose "Hello" or 2) have the user enter text to send
#send_message = "Hello\n"                            # 1) Hard code message to "Hello", or
send_message = input("Enter a message:") + '\n'   # 2) Have user enter text

cybot.write(send_message.encode()) # Convert String to bytes (i.e., encode), and send data to the server
cybot.flush()

print("Sent to server: " + send_message) 

# Send messges to server until user sends "quit"
while send_message != 'quit\n':
        print("Waiting for server reply...")
        rx_message = cybot.readline()      # Wait for a message, readline expects message to end with "\n"
        message = rx_message.decode().strip() # Decode and strip any extra whitespace
        
        print("Got a message from server: " + message + "\n")

        # Check if the message is our "START_SCAN" signal
        if message == "START_SCAN":
            print("Receiving scan data...")
            distance = [] # Initialize an empty list to store distances
            
            try:
                # Loop to receive all 91 data points
                while True:
                    data_line_bytes = cybot.readline()
                    data_line = data_line_bytes.decode().strip()

                    # Check for the "END_SCAN" signal
                    if data_line == "END_SCAN":
                        print(f"Scan complete. Received {len(distance)} data points.")
                        break # Exit the data collection loop
                    
                    # If it's not the end, it's data
                    distance.append(float(data_line))

                # Now, check if we have the right amount of data and plot
                if len(distance) == 91:
                    print("Processing and plotting...")
                    
                    # 2. Generate angle vector
                    angle_degrees = np.linspace(0, 180, len(distance))

                    # 3. Use the plotting code (from your original file)
                    angle_radians = (np.pi/180) * angle_degrees

                    fig, ax = plt.subplots(subplot_kw={'projection': 'polar'})
                    ax.plot(angle_radians, distance, color='r', linewidth=4.0)
                    
                    # (All your other plot formatting code goes here)
                    ax.set_xlabel('Distance (IR Value)', fontsize = 14.0)
                    ax.set_ylabel('Angle (degrees)', fontsize = 14.0)
                    ax.xaxis.set_label_coords(0.5, 0.15)
                    ax.tick_params(axis='both', which='major', labelsize=14)
                    ax.set_rlabel_position(-22.5)
                    ax.set_thetamax(180)
                    ax.set_xticks(np.arange(0,np.pi+.1,np.pi/4))
                    ax.grid(True)
                    ax.set_title("Polar Plot of CyBot IR Scan", size=14, y=1.0, pad=-24)
                    plt.show() # Display plot
                    cybot.write("z".encode())
                else:
                    print(f"Error: Expected 91 data points, but got {len(distance)}")

            except Exception as e:
                print(f"Error processing or plotting data: {e}")

        # Get the next command from the user
        send_message = input("Enter a message (enter 'm' to scan, 'quit' to exit):") + '\n'
        cybot.write(send_message.encode()) # Send next command
        cybot.flush()

print("Client exiting, and closing file descriptor, and/or network socket\n")
time.sleep(2) # Sleep for 2 seconds
cybot.close()         # Close file object associated with the socket or UART
cybot_socket.close()  # Close the socket (NOTE: comment out if using UART interface, only use for network socket option)
