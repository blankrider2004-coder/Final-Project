import time
import socket
import tkinter as tk
from tkinter import scrolledtext
import threading
import numpy as np
import matplotlib.pyplot as plt
from matplotlib.backends.backend_tkagg import FigureCanvasTkAgg
import math  

# --- Global Variables ---
global ax_polar, canvas_polar, ax_map, canvas_map
global robot_x, robot_y, robot_heading 
ROBOT_RADIUS = 17.0 # cm (Diameter is 34 cm)

# Robot State
robot_x = 0.0
robot_y = 0.0
robot_heading = 0.0

# Map Data
path_x = [0.0]
path_y = [0.0]
objects_x = []
objects_y = []
objects_w = [] # Store object widths
bumps_x = []
bumps_y = []
edges_x = []
edges_y = []

def main():
    global window
    window = tk.Tk()
    window.title("CyBot Controller & Mapper")
    window.geometry("1200x850") 

    # --- Layout ---
    left_frame = tk.Frame(window, width=300, padx=10, pady=10)
    left_frame.pack(side=tk.LEFT, fill=tk.Y, expand=False)

    right_frame = tk.Frame(window, padx=10, pady=10)
    right_frame.pack(side=tk.RIGHT, fill=tk.BOTH, expand=True)

    # ==========================
    # LEFT COLUMN: CONTROLS
    # ==========================
    global Last_command_Label, Server_Reply_Label
    tk.Label(left_frame, text="--- CONNECTION STATUS ---", font=("Arial", 10, "bold")).pack(pady=(0, 5))
    Last_command_Label = tk.Label(left_frame, text="Last Command: None")
    Last_command_Label.pack()
    Server_Reply_Label = tk.Label(left_frame, text="Server Reply: ...")
    Server_Reply_Label.pack(pady=(0, 15))

    # --- TELEMETRY ---
    global label_x, label_y, label_heading
    tk.Label(left_frame, text="--- TELEMETRY (Estimated) ---", font=("Arial", 10, "bold")).pack(pady=(10, 5))
    telemetry_frame = tk.Frame(left_frame, relief=tk.GROOVE, bd=2)
    telemetry_frame.pack(fill=tk.X, pady=5)
    
    label_x = tk.Label(telemetry_frame, text="X Pos: 0.00 cm", font=("Consolas", 10))
    label_x.pack(anchor="w", padx=5)
    label_y = tk.Label(telemetry_frame, text="Y Pos: 0.00 cm", font=("Consolas", 10))
    label_y.pack(anchor="w", padx=5)
    label_heading = tk.Label(telemetry_frame, text="Heading: 0°", font=("Consolas", 10))
    label_heading.pack(anchor="w", padx=5)
    
    tk.Button(telemetry_frame, text="Reset Origin", command=reset_odometry, bg="lightgray", font=("Arial", 8)).pack(pady=2)

    # --- MANUAL COMMAND ---
    tk.Label(left_frame, text="--- MANUAL COMMAND ---", font=("Arial", 10, "bold")).pack(pady=(10, 5))
    manual_frame = tk.Frame(left_frame)
    manual_frame.pack(pady=5)
    
    global manual_entry_box
    manual_entry_box = tk.Entry(manual_frame, width=15)
    manual_entry_box.pack(side=tk.LEFT, padx=5)
    manual_entry_box.bind("<Return>", send_manual_command_event)
    tk.Button(manual_frame, text="Send", command=send_manual_command).pack(side=tk.LEFT)

    # --- MOVEMENT BUTTONS ---
    tk.Label(left_frame, text="--- MOVEMENT ---", font=("Arial", 10, "bold")).pack(pady=(20, 5))
    movement_frame = tk.Frame(left_frame)
    movement_frame.pack()

    btn_width = 8
    tk.Button(movement_frame, text="W (Fwd)", width=btn_width, command=send_w).grid(row=0, column=1, pady=5)
    tk.Button(movement_frame, text="A (Left)", width=btn_width, command=send_a).grid(row=1, column=0, padx=5)
    tk.Button(movement_frame, text="S (Back)", width=btn_width, command=send_s).grid(row=1, column=1, padx=5)
    tk.Button(movement_frame, text="D (Right)", width=btn_width, command=send_d).grid(row=1, column=2, padx=5)
    tk.Button(movement_frame, text="F (180)", width=btn_width, command=send_f).grid(row=2, column=1, pady=5)

    # --- SENSORS ---
    tk.Label(left_frame, text="--- SENSORS ---", font=("Arial", 10, "bold")).pack(pady=(20, 5))
    scan_frame = tk.Frame(left_frame)
    scan_frame.pack()
    tk.Button(scan_frame, text="M (Scan)", width=12, bg="lightblue", command=send_m).pack(pady=5)
    tk.Button(scan_frame, text="H (Go Smallest)", width=12, command=send_h).pack(pady=5)
    tk.Button(scan_frame, text="Clear Objects", width=12, bg="lightcoral", command=reset_objects).pack(pady=5)
    
    # --- MUSIC ---
    tk.Label(left_frame, text="--- MUSIC ---", font=("Arial", 10, "bold")).pack(pady=(20, 5))
    music_frame = tk.Frame(left_frame)
    music_frame.pack()

    tk.Button(music_frame, text="C (Play Music)", width=12, bg="lightgreen", command=send_c).pack(pady=5)

    
    # ==========================
    # RIGHT COLUMN: PLOTS & LOGS
    # ==========================
    
    # --- 1. Polar Plot (IR Scan) ---
    polar_frame = tk.Frame(right_frame, bg="white", relief=tk.SUNKEN, bd=1)
    polar_frame.pack(side=tk.TOP, fill=tk.BOTH, expand=True, pady=(0, 5))

    global ax_polar, canvas_polar
    fig_polar, ax_polar = plt.subplots(figsize=(5, 3), subplot_kw={'projection': 'polar'})
    ax_polar.set_title("IR Sensor Scan", fontsize=10)
    ax_polar.set_rlabel_position(-22.5)
    ax_polar.grid(True)
    canvas_polar = FigureCanvasTkAgg(fig_polar, master=polar_frame)
    canvas_polar.draw()
    canvas_polar.get_tk_widget().pack(side=tk.TOP, fill=tk.BOTH, expand=True)

    # --- 2. Map Plot (2D Cartesian) ---
    map_frame = tk.Frame(right_frame, bg="white", relief=tk.SUNKEN, bd=1)
    map_frame.pack(side=tk.TOP, fill=tk.BOTH, expand=True, pady=(0, 5))

    global ax_map, canvas_map
    fig_map, ax_map = plt.subplots(figsize=(5, 3))
    ax_map.set_title("Robot Map & Trajectory", fontsize=10)
    ax_map.set_xlabel("X (cm)")
    ax_map.set_ylabel("Y (cm)")
    ax_map.grid(True)
    ax_map.axis('equal') # Keep aspect ratio
    canvas_map = FigureCanvasTkAgg(fig_map, master=map_frame)
    canvas_map.draw()
    canvas_map.get_tk_widget().pack(side=tk.TOP, fill=tk.BOTH, expand=True)

    # --- 3. Log Box ---
    log_frame = tk.Frame(right_frame)
    log_frame.pack(side=tk.BOTTOM, fill=tk.X, pady=(5, 0))
    tk.Label(log_frame, text="System Event Log:", anchor="w").pack(fill=tk.X)
    
    global log_box
    log_box = scrolledtext.ScrolledText(log_frame, height=8, state='disabled', font=("Consolas", 9))
    log_box.pack(fill=tk.X)

    global gui_send_message
    gui_send_message = "wait\n"

    client_thread = threading.Thread(target=socket_thread, daemon=True)
    client_thread.start()

    window.mainloop()

def log_event(message):
    log_box.config(state='normal')
    log_box.insert(tk.END, message + "\n")
    log_box.see(tk.END)
    log_box.config(state='disabled')
    
def reset_objects():
    global objects_x, objects_y, objects_w
    # Clear the lists storing object data
    objects_x = []
    objects_y = []
    objects_w = []
    
    # Refresh the map immediately
    update_map_view()
    log_event("Map: Objects Cleared")

def reset_odometry():
    global robot_x, robot_y, robot_heading, label_x, label_y, label_heading
    global path_x, path_y, objects_x, objects_y, objects_w, bumps_x, bumps_y, edges_x, edges_y
    
    robot_x = 0.0
    robot_y = 0.0
    robot_heading = 0.0
    
    # Reset Map Data
    path_x = [0.0]
    path_y = [0.0]
    objects_x = []
    objects_y = []
    objects_w = []
    bumps_x = []
    bumps_y = []
    edges_x = []
    edges_y = []
    
    label_x.config(text=f"X Pos: {robot_x:.2f} cm")
    label_y.config(text=f"Y Pos: {robot_y:.2f} cm")
    label_heading.config(text=f"Heading: {robot_heading:.0f}°")
    
    update_map_view()
    log_event("Telemetry & Map Reset")

def update_map_view():
    global ax_map, canvas_map, robot_x, robot_y, robot_heading
    global path_x, path_y, objects_x, objects_y, objects_w, bumps_x, bumps_y, edges_x, edges_y

    ax_map.clear()
    ax_map.set_title("Robot Map", fontsize=10)
    ax_map.grid(True)
    
    # 1. Plot Data
    ax_map.plot(path_x, path_y, 'b-', label='Path', linewidth=1.5)
    
    if objects_x:
        sizes = [w * 10 for w in objects_w]
        if len(sizes) != len(objects_x): sizes = 50 
        ax_map.scatter(objects_x, objects_y, c='red', s=sizes, label='Object', marker='o', alpha=0.7)
        
    if bumps_x:
        ax_map.scatter(bumps_x, bumps_y, c='darkred', s=50, label='Bump', marker='x')

    if edges_x:
        ax_map.scatter(edges_x, edges_y, c='orange', s=40, label='Edge', marker='s')

    # 2. Force Aspect Ratio & Get Limits
    ax_map.axis('equal') 
    
    # Get current map dimensions
    xlim = ax_map.get_xlim()
    ylim = ax_map.get_ylim()
    map_width = xlim[1] - xlim[0]
    map_height = ylim[1] - ylim[0]
    
    span = max(map_width, map_height)
    if span < 10.0: span = 10.0
    
    # --- DRAW ROBOT BODY (34cm Diameter) ---
    bot_circle = plt.Circle((robot_x, robot_y), ROBOT_RADIUS, color='blue', fill=False, linestyle='--')
    ax_map.add_patch(bot_circle)
    # ---------------------------------------

    # 3. Dynamic Triangle Sizing
    arrow_len = span * 0.05 
    
    rad = math.radians(robot_heading)
    dx = arrow_len * math.cos(rad)
    dy = arrow_len * math.sin(rad)
    
    ax_map.arrow(robot_x, robot_y, dx, dy, 
                 head_width=arrow_len * 0.6, 
                 head_length=arrow_len,
                 length_includes_head=True,
                 fc='k', ec='k')

    # Mark Origin
    ax_map.plot(0, 0, 'k+', markersize=10) 
    
    ax_map.legend(loc='upper right', fontsize='small')
    canvas_map.draw()

def parse_object_event(line):
    # Format: "EVENT: Obj <id>: W=<width>cm, <idx> D=<dist>cm A=<angle>"
    try:
        parts = line.split()
        
        # Extract Distance
        dist_str = next(s for s in parts if s.startswith("D="))
        dist = float(dist_str.replace("D=", "").replace("cm", ""))
        
        # Extract Width
        width_str = next(s for s in parts if s.startswith("W="))
        width = float(width_str.replace("W=", "").replace("cm", "").replace(",", ""))

        # Extract Angle (0-180 relative to robot, 90 is front)
        angle_str = next(s for s in parts if s.startswith("A="))
        angle_servo = float(angle_str.replace("A=", ""))
        
        # --- NEW GEOMETRY CALCULATION ---
        
        # 1. Calculate Sensor Position (Front Edge of Bot)
        # The sensor is 17cm from center, in direction of robot_heading
        bot_rad = math.radians(robot_heading)
        sensor_x = robot_x + ROBOT_RADIUS * math.cos(bot_rad)
        sensor_y = robot_y + ROBOT_RADIUS * math.sin(bot_rad)
        
        # 2. Calculate Object Position from Sensor
        # The servo angle determines direction relative to bot heading
        # Servo 90 = Straight ahead (matches bot heading)
        # Global Angle = RobotHeading + (ServoAngle - 90)
        global_angle_rad = math.radians(robot_heading + (angle_servo - 90))
        
        # Object is 'dist' cm away from the SENSOR, not the center
        obj_x = sensor_x + dist * math.cos(global_angle_rad)
        obj_y = sensor_y + dist * math.sin(global_angle_rad)
        
        # -------------------------------
        
        objects_x.append(obj_x)
        objects_y.append(obj_y)
        objects_w.append(width)
        
        window.after(0, update_map_view)
        
    except Exception as e:
        print(f"Error parsing object: {e}")

def update_odometry(command):
    global robot_x, robot_y, robot_heading, label_x, label_y, label_heading
    global Server_Reply_Label
    
    MOVE_DIST = 8.0 
    TURN_ANGLE = 45.0 
    
    parts = command.strip().split()
    cmd_type = parts[0]
    
    if cmd_type == 'w':
        try:
            status = int(parts[1])
        except:
            status = 0 
            
        if status == 0:
            # --- SUCCESS ---
            rad = math.radians(robot_heading)
            robot_x += MOVE_DIST * math.cos(rad)
            robot_y += MOVE_DIST * math.sin(rad)
            Server_Reply_Label.config(fg="black") 
        else:
            # --- COLLISION / EDGE DETECTED ---
            rad = math.radians(robot_heading)
            
            # --- UPDATE: Place marker at Robot Radius (17cm) ---
            # We can slightly offset Left/Right bumps for visual clarity
            bump_angle = rad
            if status == 1:   bump_angle += math.radians(30) # Left Bump
            elif status == 2: bump_angle -= math.radians(30) # Right Bump
            
            hx = robot_x + ROBOT_RADIUS * math.cos(bump_angle)
            hy = robot_y + ROBOT_RADIUS * math.sin(bump_angle)
            # ---------------------------------------------------
            
            warning_msg = ""
            if status == 1: 
                warning_msg = "Left Bump"
                bumps_x.append(hx); bumps_y.append(hy)
            elif status == 2: 
                warning_msg = "Right Bump"
                bumps_x.append(hx); bumps_y.append(hy)
            elif status == 3: 
                warning_msg = "Black Edge"
                edges_x.append(hx); edges_y.append(hy)
            elif status == 4:
                warning_msg = "White Edge"
                edges_x.append(hx); edges_y.append(hy)
            
            log_event(f"ALERT: {warning_msg} at ({hx:.1f}, {hy:.1f})")
            Server_Reply_Label.config(text=f"⚠️ {warning_msg} ⚠️", fg="red")
            
            window.after(0, update_map_view)
    
    elif cmd_type == 's':
        rad = math.radians(robot_heading)
        robot_x -= MOVE_DIST * math.cos(rad)
        robot_y -= MOVE_DIST * math.sin(rad)
        
    elif cmd_type == 'a':
        robot_heading += TURN_ANGLE
        
    elif cmd_type == 'd':
        robot_heading -= TURN_ANGLE
        
    elif cmd_type == 'f':
        robot_heading += 180.0

    
    robot_heading = robot_heading % 360

    path_x.append(robot_x)
    path_y.append(robot_y)
    window.after(0, update_map_view)

    label_x.config(text=f"X Pos: {robot_x:.2f} cm")
    label_y.config(text=f"Y Pos: {robot_y:.2f} cm")
    label_heading.config(text=f"Heading: {robot_heading:.0f}°")

# Commands
def send_w(): global gui_send_message; gui_send_message = "w\n"
def send_a(): global gui_send_message; gui_send_message = "a\n"
def send_s(): global gui_send_message; gui_send_message = "s\n"
def send_d(): global gui_send_message; gui_send_message = "d\n"
def send_f(): global gui_send_message; gui_send_message = "f\n"
def send_m(): global gui_send_message; gui_send_message = "m\n"
def send_h(): global gui_send_message; gui_send_message = "h\n"
def send_c(): 
    global gui_send_message
    gui_send_message = "c\n"
    log_event("Music command sent")    
def send_quit():
    global gui_send_message
    gui_send_message = "quit\n"
    time.sleep(1)
    window.destroy()

def send_manual_command():
    global gui_send_message, manual_entry_box
    cmd = manual_entry_box.get().strip()
    if cmd:
        gui_send_message = cmd + "\n"
        manual_entry_box.delete(0, tk.END)

def send_manual_command_event(event):
    send_manual_command()

def update_plot(distance_data):
    global ax_polar, canvas_polar
    ax_polar.clear()
    ax_polar.set_title("CyBot IR Scan", fontsize=10)
    ax_polar.set_rlabel_position(-22.5)
    ax_polar.set_thetamax(180)
    ax_polar.set_xticks(np.arange(0, np.pi+.1, np.pi/4))
    ax_polar.grid(True)
    angles_deg = np.linspace(0, 180, len(distance_data))
    angles_rad = (np.pi/180) * angles_deg
    ax_polar.plot(angles_rad, distance_data, color='r', linewidth=2.0)
    ax_polar.fill_between(angles_rad, distance_data, 0, color='red', alpha=0.1)
    ax_polar.set_ylim(0, 100)
    canvas_polar.draw()

def socket_thread():
    global gui_send_message, Last_command_Label, Server_Reply_Label
    
    HOST = "192.168.1.1" 
    PORT = 288
    
    try:
        s = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
        s.connect((HOST, PORT))
        cybot_file = s.makefile("rbw", buffering=0)
        Server_Reply_Label.config(text="Server Reply: Connected!", fg="green")
        log_event(f"Connected to {HOST}:{PORT}")
    except Exception as e:
        Server_Reply_Label.config(text=f"Connection Failed: {e}", fg="red")
        return

    send_msg = "wait\n"
    
    while send_msg != "quit\n":
        if gui_send_message != "wait\n":
            send_msg = gui_send_message
            gui_send_message = "wait\n"
            
            try:
                cybot_file.write(send_msg.encode())
                Last_command_Label.config(text=f"Last Command: {send_msg.strip()}")
                if send_msg == "quit\n": break
                
                # Reading Loop
                while True:
                    line = cybot_file.readline().decode().strip()
                    if not line: break 

                    if line.startswith("EVENT:"):
                        log_event(f"ALERT: {line[6:]}")
                        parse_object_event(line) # Parse for Map

                    elif line == "START_SCAN":
                        log_event("Starting Scan...")
                        distances = []
                        while True:
                            data = cybot_file.readline().decode().strip()
                            if data == "END_SCAN": break
                            try:
                                raw_val = float(data)
                                calc_dist = 9401158.61 * (raw_val ** -1.85896) + 6.75407
                                distances.append(calc_dist)
                            except: pass
                        
                        if len(distances) > 0:
                            log_event(f"Scan Complete: {len(distances)} points")
                            window.after(0, update_plot, distances)
                        pass

                    else:
                        if line != "c":
                            Server_Reply_Label.config(text=f"Server Reply: {line}")
                            window.after(0, update_odometry, line) 
                        break 
            
            except Exception as e:
                log_event(f"Socket Error: {e}")
                break
        
        time.sleep(0.05)
    s.close()

if __name__ == "__main__":
    main()