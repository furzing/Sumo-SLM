#!/usr/bin/env python3
"""
Arduino Interface for XMotion Sumo Robot AI
Handles communication between Arduino and AI server
"""

import serial
import time
import json
import threading
from typing import Dict, List, Tuple, Optional
from xmotion_robot_interface import SensorData, XMotionRobotInterface

class ArduinoInterface:
    """Interface for Arduino-based XMotion robot"""
    
    def __init__(self, port: str = "COM3", baudrate: int = 115200):
        self.port = port
        self.baudrate = baudrate
        self.serial_connection = None
        self.connected = False
        self.running = False
        
        # Sensor data
        self.sensor_data = SensorData(
            ir_sensors=[0.0, 0.0, 0.0, 0.0],
            edge_sensors=[0.0, 0.0, 0.0, 0.0],
            gyro_z=0.0,
            accel_x=0.0,
            accel_y=0.0,
            match_time=0.0
        )
        
        # Communication thread
        self.comm_thread = None
        
    def connect(self) -> bool:
        """Connect to Arduino"""
        try:
            self.serial_connection = serial.Serial(
                port=self.port,
                baudrate=self.baudrate,
                timeout=1
            )
            
            # Wait for connection
            time.sleep(2)
            
            # Test connection
            self.serial_connection.write(b"STATUS\n")
            response = self.serial_connection.readline().decode().strip()
            
            if "STATUS:" in response:
                self.connected = True
                print(f"✅ Connected to Arduino on {self.port}")
                return True
            else:
                print(f"❌ Failed to connect to Arduino on {self.port}")
                return False
                
        except Exception as e:
            print(f"❌ Error connecting to Arduino: {e}")
            return False
    
    def disconnect(self):
        """Disconnect from Arduino"""
        if self.serial_connection and self.serial_connection.is_open:
            self.serial_connection.close()
        self.connected = False
        print("🔌 Disconnected from Arduino")
    
    def start_communication(self):
        """Start communication thread"""
        if not self.connected:
            print("❌ Not connected to Arduino")
            return False
        
        self.running = True
        self.comm_thread = threading.Thread(target=self._communication_loop)
        self.comm_thread.daemon = True
        self.comm_thread.start()
        
        print("📡 Communication started")
        return True
    
    def stop_communication(self):
        """Stop communication thread"""
        self.running = False
        if self.comm_thread:
            self.comm_thread.join()
        print("📡 Communication stopped")
    
    def _communication_loop(self):
        """Main communication loop"""
        while self.running and self.connected:
            try:
                # Read sensor data from Arduino
                if self.serial_connection.in_waiting > 0:
                    line = self.serial_connection.readline().decode().strip()
                    self._process_arduino_data(line)
                
                time.sleep(0.01)  # 100Hz loop
                
            except Exception as e:
                print(f"❌ Communication error: {e}")
                time.sleep(0.1)
    
    def _process_arduino_data(self, data: str):
        """Process data from Arduino"""
        if data.startswith("SENSORS:"):
            # Parse sensor data
            values = data[8:].split(',')  # Remove "SENSORS:" prefix
            
            if len(values) >= 12:
                # Update sensor data
                self.sensor_data.ir_sensors = [float(values[i]) for i in range(4)]
                self.sensor_data.edge_sensors = [float(values[i]) for i in range(4, 8)]
                self.sensor_data.gyro_z = float(values[8])
                self.sensor_data.accel_x = float(values[9])
                self.sensor_data.accel_y = float(values[10])
                self.sensor_data.match_time = float(values[11])
        
        elif data.startswith("STATUS:"):
            # Parse status data
            print(f"📊 Arduino Status: {data}")
        
        elif "Executing:" in data:
            # Motor command execution
            print(f"🤖 {data}")
        
        elif "Motors stopped" in data:
            print("🛑 Motors stopped")
    
    def send_motor_command(self, left_motor: int, right_motor: int, duration: int, strategy: str):
        """Send motor command to Arduino"""
        if not self.connected:
            print("❌ Not connected to Arduino")
            return False
        
        try:
            command = f"MOTOR:{left_motor},{right_motor},{duration},{strategy}\n"
            self.serial_connection.write(command.encode())
            print(f"📤 Sent command: {strategy} L:{left_motor} R:{right_motor}")
            return True
        except Exception as e:
            print(f"❌ Error sending command: {e}")
            return False
    
    def send_stop_command(self):
        """Send stop command to Arduino"""
        if not self.connected:
            return False
        
        try:
            self.serial_connection.write(b"STOP\n")
            print("🛑 Sent stop command")
            return True
        except Exception as e:
            print(f"❌ Error sending stop command: {e}")
            return False
    
    def get_sensor_data(self) -> SensorData:
        """Get current sensor data"""
        return self.sensor_data
    
    def get_sensor_summary(self) -> Dict:
        """Get sensor data summary"""
        return {
            "ir_sensors": self.sensor_data.ir_sensors,
            "edge_sensors": self.sensor_data.edge_sensors,
            "imu": {
                "gyro_z": self.sensor_data.gyro_z,
                "accel_x": self.sensor_data.accel_x,
                "accel_y": self.sensor_data.accel_y
            },
            "match_time": self.sensor_data.match_time,
            "connected": self.connected
        }

class ArduinoAIController:
    """AI Controller for Arduino-based XMotion robot"""
    
    def __init__(self, arduino_port: str = "COM3"):
        self.arduino = ArduinoInterface(arduino_port)
        self.robot_interface = XMotionRobotInterface()
        self.running = False
        
    def start_ai_control(self):
        """Start AI control with Arduino"""
        # Connect to Arduino
        if not self.arduino.connect():
            return False
        
        # Start communication
        if not self.arduino.start_communication():
            return False
        
        # Start AI control loop
        self.running = True
        ai_thread = threading.Thread(target=self._ai_control_loop)
        ai_thread.daemon = True
        ai_thread.start()
        
        print("🤖 AI control started with Arduino")
        return True
    
    def stop_ai_control(self):
        """Stop AI control"""
        self.running = False
        self.arduino.stop_communication()
        self.arduino.disconnect()
        print("🛑 AI control stopped")
    
    def _ai_control_loop(self):
        """Main AI control loop"""
        while self.running:
            try:
                # Get sensor data from Arduino
                sensor_data = self.arduino.get_sensor_data()
                
                # Update robot interface
                self.robot_interface.update_sensors(sensor_data)
                
                # Simulate AI decision (replace with actual AI model)
                strategy, reasoning = self._simulate_ai_decision(sensor_data)
                
                # Generate motor command
                command = self.robot_interface.generate_motor_command(strategy, reasoning)
                
                # Send command to Arduino
                self.arduino.send_motor_command(
                    command.left_motor,
                    command.right_motor,
                    int(command.duration * 1000),  # Convert to milliseconds
                    command.strategy.value
                )
                
                # Wait for next cycle
                time.sleep(0.1)  # 10Hz control loop
                
            except Exception as e:
                print(f"❌ Error in AI control loop: {e}")
                time.sleep(0.1)
    
    def _simulate_ai_decision(self, sensor_data: SensorData) -> Tuple:
        """Simulate AI decision based on sensor data"""
        # Analyze sensor data
        ir_max = max(sensor_data.ir_sensors)
        edge_max = max(sensor_data.edge_sensors)
        imu_movement = abs(sensor_data.gyro_z) + abs(sensor_data.accel_x) + abs(sensor_data.accel_y)
        
        # Decision logic (simplified AI simulation)
        if edge_max > 0.8:
            return self.robot_interface.RobotStrategy.EMERGENCY_RETREAT, "Edge danger detected"
        elif ir_max > 0.7:
            return self.robot_interface.RobotStrategy.AGGRESSIVE_ATTACK, "Opponent detected"
        elif imu_movement > 5.0:
            return self.robot_interface.RobotStrategy.COUNTER_ATTACK, "Being pushed"
        elif sensor_data.match_time > 120:
            return self.robot_interface.RobotStrategy.TACTICAL_POSITIONING, "Late match"
        elif ir_max > 0.3:
            return self.robot_interface.RobotStrategy.TACTICAL_POSITIONING, "Opponent nearby"
        else:
            return self.robot_interface.RobotStrategy.SEARCH_PATTERN, "Searching for opponent"

def main():
    """Main function for Arduino AI control"""
    print("🥋 XMotion Arduino AI Controller")
    print("=" * 40)
    
    # Create AI controller
    controller = ArduinoAIController("COM3")  # Adjust port as needed
    
    try:
        # Start AI control
        if controller.start_ai_control():
            print("🤖 AI control running...")
            print("Press Ctrl+C to stop")
            
            # Keep running until interrupted
            while True:
                time.sleep(1)
        else:
            print("❌ Failed to start AI control")
    
    except KeyboardInterrupt:
        print("\n🛑 Stopping AI control...")
        controller.stop_ai_control()

if __name__ == "__main__":
    main()

