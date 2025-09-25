from collections import deque
import tkinter as tk
from tkinter import ttk, messagebox
import socket
import json
import threading
import matplotlib.pyplot as plt
from matplotlib.backends.backend_tkagg import FigureCanvasTkAgg
from matplotlib.figure import Figure
import matplotlib.animation as animation
plt.style.use('seaborn-v0_8-darkgrid')  # Modern style using seaborn-darkgrid
# plt.style.use('seaborn-v0_8-dark')
# print(plt.style.available)

class ClientGUI:
    def __init__(self, master):
        self.master = master
        master.title("Payload Controller and Telemetry")
        master.geometry("800x500")  # Set window size
        master.resizable(False, False)  # Make window fixed in size

        # Styling
        self.style = ttk.Style()
        self.style.configure('TButton', font=('Arial', 10), padding=5)
        self.style.configure('TLabel', font=('Arial', 10), padding=5)
        self.style.configure('TEntry', font=('Arial', 10), padding=5)

        # Main Frame
        self.main_frame = ttk.Frame(master, padding="10 10 10 10")
        self.main_frame.grid(row=0, column=0, sticky=(tk.W, tk.E, tk.N, tk.S))
        
        # Configuration parameters
        self.server_ip = '192.168.4.1'  # Change to your ESP32's IP address
        self.port = 23
        self.connection = None

        # Connect Button
        self.connect_btn = ttk.Button(self.main_frame, text="Connect", command=self.connect_to_server)
        self.connect_btn.grid(row=0, column=0, padx=5, pady=5, columnspan=2, sticky=(tk.W, tk.E))

        # Kill Switch Button
        self.kill_switch_state = False
        self.kill_switch_btn = ttk.Button(self.main_frame, text="OFF", command=self.toggle_kill_switch, state=tk.DISABLED)
        self.kill_switch_btn.grid(row=1, column=0, padx=5, pady=5, sticky=tk.W)

        # PID Input Frame
        self.pid_frame = ttk.LabelFrame(self.main_frame, text="PID Controls", padding="10 10 10 10")
        self.pid_frame.grid(row=2, column=0, columnspan=2, padx=5, pady=5, sticky=(tk.W, tk.E))
        self.pid_frame.columnconfigure(0, weight=1)
        self.pid_frame.columnconfigure(1, weight=3)

        # PID Input Fields
        self.p_value = tk.StringVar()
        self.i_value = tk.StringVar()
        self.d_value = tk.StringVar()

        ttk.Label(self.pid_frame, text="P:").grid(row=0, column=0, sticky=tk.W)
        ttk.Entry(self.pid_frame, textvariable=self.p_value, state=tk.DISABLED).grid(row=0, column=1, sticky=(tk.W, tk.E))

        ttk.Label(self.pid_frame, text="I:").grid(row=1, column=0, sticky=tk.W)
        ttk.Entry(self.pid_frame, textvariable=self.i_value, state=tk.DISABLED).grid(row=1, column=1, sticky=(tk.W, tk.E))

        ttk.Label(self.pid_frame, text="D:").grid(row=2, column=0, sticky=tk.W)
        ttk.Entry(self.pid_frame, textvariable=self.d_value, state=tk.DISABLED).grid(row=2, column=1, sticky=(tk.W, tk.E))

        # Send PID Button
        self.send_pid_btn = ttk.Button(self.main_frame, text="Send PID", command=self.send_pid, state=tk.DISABLED)
        self.send_pid_btn.grid(row=3, column=0, columnspan=2, padx=5, pady=5, sticky=(tk.W, tk.E))

        # Telemetry Frame
        self.telemetry_frame = ttk.LabelFrame(self.main_frame, text="Telemetry", padding="10 10 10 10")
        self.telemetry_frame.grid(row=4, column=0, columnspan=2, padx=5, pady=5, sticky=(tk.W, tk.E))
        self.telemetry_frame.columnconfigure(0, weight=1)

        # Telemetry Labels
        self.sensor_status_label = ttk.Label(self.telemetry_frame, text="Sensor Status: Operational")
        self.sensor_status_label.grid(row=0, column=0, sticky=tk.W)

        self.height_label = ttk.Label(self.telemetry_frame, text="Height: N/A")
        self.height_label.grid(row=1, column=0, sticky=tk.W)

        self.orientation_label = ttk.Label(self.telemetry_frame, text="Orientation: (N/A, N/A)")
        self.orientation_label.grid(row=2, column=0, sticky=tk.W)
        
        # Target Frame
        self.target_frame = ttk.LabelFrame(self.main_frame, text="Target", padding="5 5 5 5")
        self.target_frame.grid(row=6, column=0, columnspan=2, padx=5, pady=5, sticky=(tk.W, tk.E))
        self.target_frame.columnconfigure(0, weight=1)

        # Target Label
        self.target_label = ttk.Label(self.target_frame, text="Orientation: Unset")
        self.target_label.grid(row=0, column=0, sticky=tk.W)

        # Graph Frame
        self.graph_frame = ttk.Frame(master, padding="5 5 5 5")
        self.graph_frame.grid(row=0, column=1, sticky=(tk.W, tk.E, tk.N, tk.S))
        master.grid_columnconfigure(1, weight=2)
        
        self.fig = Figure(figsize=(5, 4), dpi=100)
        self.ax = self.fig.add_subplot(111)
        
        
        self.canvas = FigureCanvasTkAgg(self.fig, master=self.graph_frame)  # A tk.DrawingArea.
        self.canvas.draw()
        self.canvas.get_tk_widget().pack(side=tk.TOP, fill=tk.BOTH, expand=True)
        
        self.ani = animation.FuncAnimation(self.fig, self.animate, interval=250)

        self.yaw = deque(maxlen=100)  
        self.pitch = deque(maxlen=100)


    def connect_to_server(self):
        try:
            self.connection = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
            self.connection.connect((self.server_ip, self.port))
            messagebox.showinfo("Connection", "Successfully connected to the server.")
            self.enable_controls()
            self.start_receiving_thread()
        except Exception as e:
            messagebox.showerror("Connection Failed", str(e))
            if self.connection:
                self.connection.close()
            self.connection = None

    def enable_controls(self):
        self.connect_btn.config(state=tk.DISABLED)
        self.kill_switch_btn.config(state=tk.NORMAL)
        self.send_pid_btn.config(state=tk.NORMAL)
        for child in self.pid_frame.winfo_children(): 
            if isinstance(child, ttk.Entry):
                child.config(state=tk.NORMAL)

    def toggle_kill_switch(self):
        self.kill_switch_state = not self.kill_switch_state
        self.kill_switch_btn.config(text="OFF" if self.kill_switch_state else "ON")
        self.send_message({"type": "kill_switch", "value": 1 if self.kill_switch_state else 0})
        
        if self.yaw:  # Check if deque is not empty
            current_yaw = self.yaw[-1]
            current_pitch = self.pitch[-1]

            if not self.kill_switch_state:
                self.target_label.config(text=f"Orientation: ({current_yaw}, {current_pitch})")
            else:
                # self.yaw.clear()
                # self.pitch.clear()
                self.target_label.config(text=f"Orientation: Unset")
        else:
            # Handle the case when the deque is empty
            print("Yaw deque is empty.")


    def send_pid(self):
        data = {
            "type": "pid",
            "p": float(self.p_value.get()),
            "i": float(self.i_value.get()),
            "d": float(self.d_value.get())
        }
        self.send_message(data)

    def send_message(self, data):
        if self.connection:
            json_data = json.dumps(data)
            self.connection.sendall(json_data.encode() + b'\r')

    def start_receiving_thread(self):
        self.receiving_thread = threading.Thread(target=self.receive_data, daemon=True)
        self.receiving_thread.start()

    def receive_data(self):
        buffer = ""
        while True:
            try:
                data = self.connection.recv(1024).decode()
                if data:
                    buffer += data
                    if "\n" in buffer:  # Check if the delimiter is in the buffer
                        # Split the buffer at the first newline to get the first complete message
                        message, buffer = buffer.split("\n", 1)
                        telemetry_data = json.loads(message)  # Parse the first complete message
                        self.update_telemetry(telemetry_data)
                else:
                    print("No data received.")
            except json.JSONDecodeError as e:
                print(f"JSON decode error: {e}")
                # Optional: Clear the buffer if the data is consistently malformed
                buffer = ""  # Consider resetting buffer only under specific conditions
                continue
            except Exception as e:
                print(f"Error receiving data: {e}")
                break


    def update_telemetry(self, telemetry_data):
        self.height_label.config(text=f"Height: 'N/A'")
        # sensor_status = 'Active' if telemetry_data.get('sensorStatus', False) else 'Inactive'
        # self.sensor_status_label.config(text=f"Sensor Status: {sensor_status}")
        yaw_value = telemetry_data.get('Y')
        pitch_value = telemetry_data.get('P')
        # print(yaw_value)
        # print(pitch_value)
        self.orientation_label.config(text=f"Orientation: {(yaw_value, pitch_value)}")

        # self.yaw.pop(0)
        # self.pitch.pop(0)

        if yaw_value is not None:
            self.yaw.append(yaw_value)  # Append new yaw value to the list
        if pitch_value is not None:
            self.pitch.append(pitch_value)  # Append new pitch value to the list

    def animate(self, i):
            # Update yaw and pitch with real values here
            self.ax.clear()
            self.ax.plot(self.yaw, label='Yaw')
            self.ax.plot(self.pitch, label='Pitch')
            self.ax.legend(loc='upper right')

    def on_closing(self):
        if self.connection:
            self.connection.close()
        self.master.destroy()

def main():
    root = tk.Tk()
    gui = ClientGUI(root)
    root.protocol("WM_DELETE_WINDOW", gui.on_closing)
    root.mainloop()

main()