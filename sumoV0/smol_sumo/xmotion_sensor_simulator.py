#!/usr/bin/env python3
"""
XMotion Sensor Simulator for Testing SmolLM Sumo AI
Simulates realistic sensor data for testing and development
"""

import random
import time
import math
from typing import List, Tuple
from xmotion_robot_interface import SensorData, XMotionRobotInterface

class XMotionSensorSimulator:
    """Simulates XMotion robot sensors for testing"""
    
    def __init__(self):
        self.match_time = 0.0
        self.robot_position = [0.0, 0.0]  # [x, y] position
        self.robot_angle = 0.0  # Robot orientation
        self.opponent_position = [0.0, 0.0]  # Opponent position
        self.ring_radius = 100.0  # Sumo ring radius
        self.sensor_noise = 0.05  # Sensor noise level
        
    def update_match_time(self, dt: float):
        """Update match time"""
        self.match_time += dt
        
    def simulate_opponent_movement(self):
        """Simulate opponent movement around the ring"""
        # Opponent moves in a circular pattern
        angle = self.match_time * 0.1  # Slow rotation
        self.opponent_position = [
            self.ring_radius * 0.7 * math.cos(angle),
            self.ring_radius * 0.7 * math.sin(angle)
        ]
        
    def calculate_ir_sensors(self) -> List[float]:
        """Calculate IR sensor readings based on opponent position"""
        ir_sensors = [0.0, 0.0, 0.0, 0.0]  # [front, left, right, back]
        
        # Calculate distance to opponent
        dx = self.opponent_position[0] - self.robot_position[0]
        dy = self.opponent_position[1] - self.robot_position[1]
        distance = math.sqrt(dx*dx + dy*dy)
        
        if distance < 50:  # Opponent within detection range
            # Calculate angle to opponent relative to robot
            angle_to_opponent = math.atan2(dy, dx) - self.robot_angle
            
            # Normalize angle to [-pi, pi]
            while angle_to_opponent > math.pi:
                angle_to_opponent -= 2 * math.pi
            while angle_to_opponent < -math.pi:
                angle_to_opponent += 2 * math.pi
            
            # Calculate sensor readings based on angle
            if -math.pi/4 <= angle_to_opponent <= math.pi/4:
                ir_sensors[0] = 1.0 - distance/50  # Front sensor
            elif math.pi/4 < angle_to_opponent <= 3*math.pi/4:
                ir_sensors[1] = 1.0 - distance/50  # Left sensor
            elif -3*math.pi/4 <= angle_to_opponent < -math.pi/4:
                ir_sensors[2] = 1.0 - distance/50  # Right sensor
            else:
                ir_sensors[3] = 1.0 - distance/50  # Back sensor
        
        # Add sensor noise
        for i in range(len(ir_sensors)):
            ir_sensors[i] += random.gauss(0, self.sensor_noise)
            ir_sensors[i] = max(0, min(1, ir_sensors[i]))  # Clamp to [0,1]
        
        return ir_sensors
    
    def calculate_edge_sensors(self) -> List[float]:
        """Calculate edge sensor readings based on robot position"""
        edge_sensors = [0.0, 0.0, 0.0, 0.0]  # [front, left, right, back]
        
        # Calculate distance to ring edge
        distance_to_edge = self.ring_radius - math.sqrt(
            self.robot_position[0]**2 + self.robot_position[1]**2
        )
        
        if distance_to_edge < 20:  # Close to edge
            # Calculate edge danger based on robot orientation
            angle_to_center = math.atan2(-self.robot_position[1], -self.robot_position[0])
            relative_angle = angle_to_center - self.robot_angle
            
            # Normalize angle
            while relative_angle > math.pi:
                relative_angle -= 2 * math.pi
            while relative_angle < -math.pi:
                relative_angle += 2 * math.pi
            
            # Calculate edge sensor readings
            edge_danger = (20 - distance_to_edge) / 20
            
            if -math.pi/4 <= relative_angle <= math.pi/4:
                edge_sensors[0] = edge_danger  # Front edge
            elif math.pi/4 < relative_angle <= 3*math.pi/4:
                edge_sensors[1] = edge_danger  # Left edge
            elif -3*math.pi/4 <= relative_angle < -math.pi/4:
                edge_sensors[2] = edge_danger  # Right edge
            else:
                edge_sensors[3] = edge_danger  # Back edge
        
        # Add sensor noise
        for i in range(len(edge_sensors)):
            edge_sensors[i] += random.gauss(0, self.sensor_noise)
            edge_sensors[i] = max(0, min(1, edge_sensors[i]))  # Clamp to [0,1]
        
        return edge_sensors
    
    def calculate_imu_data(self) -> Tuple[float, float, float]:
        """Calculate IMU data based on robot movement"""
        # Simulate robot movement
        gyro_z = random.gauss(0, 2)  # Random rotation
        accel_x = random.gauss(0, 0.1)  # Random acceleration
        accel_y = random.gauss(0, 0.1)
        
        # Add some correlation with robot movement
        if self.robot_position[0] > 0:
            accel_x += 0.1
        if self.robot_position[1] > 0:
            accel_y += 0.1
        
        return gyro_z, accel_x, accel_y
    
    def simulate_robot_movement(self, left_motor: int, right_motor: int, dt: float):
        """Simulate robot movement based on motor commands"""
        # Convert motor commands to movement
        left_speed = left_motor / 100.0
        right_speed = right_motor / 100.0
        
        # Calculate linear and angular velocity
        linear_velocity = (left_speed + right_speed) / 2
        angular_velocity = (right_speed - left_speed) / 2
        
        # Update robot position and angle
        self.robot_angle += angular_velocity * dt
        self.robot_position[0] += linear_velocity * math.cos(self.robot_angle) * dt
        self.robot_position[1] += linear_velocity * math.sin(self.robot_angle) * dt
        
        # Keep robot within ring bounds
        distance_from_center = math.sqrt(
            self.robot_position[0]**2 + self.robot_position[1]**2
        )
        if distance_from_center > self.ring_radius:
            # Push robot back into ring
            scale = self.ring_radius / distance_from_center
            self.robot_position[0] *= scale
            self.robot_position[1] *= scale
    
    def generate_sensor_data(self) -> SensorData:
        """Generate complete sensor data"""
        # Update simulation
        self.update_match_time(0.1)
        self.simulate_opponent_movement()
        
        # Calculate sensor readings
        ir_sensors = self.calculate_ir_sensors()
        edge_sensors = self.calculate_edge_sensors()
        gyro_z, accel_x, accel_y = self.calculate_imu_data()
        
        return SensorData(
            ir_sensors=ir_sensors,
            edge_sensors=edge_sensors,
            gyro_z=gyro_z,
            accel_x=accel_x,
            accel_y=accel_y,
            match_time=self.match_time,
            battery_level=100.0 - self.match_time * 0.1,  # Battery drains over time
            temperature=25.0 + self.match_time * 0.01  # Temperature increases slightly
        )

class XMotionTestController:
    """Test controller for XMotion robot with sensor simulation"""
    
    def __init__(self):
        self.robot_interface = XMotionRobotInterface()
        self.sensor_simulator = XMotionSensorSimulator()
        self.running = False
        
    def run_test_loop(self, duration: float = 60.0):
        """Run test loop for specified duration"""
        print("🧪 Starting XMotion Sensor Test Loop...")
        print(f"⏱️  Test duration: {duration} seconds")
        
        self.running = True
        start_time = time.time()
        
        while self.running and (time.time() - start_time) < duration:
            try:
                # Generate sensor data
                sensor_data = self.sensor_simulator.generate_sensor_data()
                
                # Update robot interface
                self.robot_interface.update_sensors(sensor_data)
                
                # Print sensor summary
                print(f"\n📊 Sensor Data (t={sensor_data.match_time:.1f}s):")
                print(f"   IR: {sensor_data.ir_sensors}")
                print(f"   Edge: {sensor_data.edge_sensors}")
                print(f"   IMU: gyro_z={sensor_data.gyro_z:.2f}, accel_x={sensor_data.accel_x:.2f}, accel_y={sensor_data.accel_y:.2f}")
                print(f"   Battery: {sensor_data.battery_level:.1f}%, Temp: {sensor_data.temperature:.1f}°C")
                
                # Simulate motor command execution
                if self.robot_interface.last_command:
                    self.sensor_simulator.simulate_robot_movement(
                        self.robot_interface.last_command.left_motor,
                        self.robot_interface.last_command.right_motor,
                        0.1
                    )
                
                # Wait for next cycle
                time.sleep(0.1)
                
            except KeyboardInterrupt:
                print("🛑 Stopping test loop...")
                self.running = False
                break
            except Exception as e:
                print(f"❌ Error in test loop: {e}")
                time.sleep(0.1)
        
        print("✅ Test loop completed!")

def main():
    """Main function for sensor simulation testing"""
    print("🧪 XMotion Sensor Simulator")
    print("=" * 40)
    
    # Create test controller
    controller = XMotionTestController()
    
    # Run test loop
    try:
        controller.run_test_loop(duration=30.0)  # 30 second test
    except KeyboardInterrupt:
        print("🛑 Test interrupted")
        controller.running = False

if __name__ == "__main__":
    main()

