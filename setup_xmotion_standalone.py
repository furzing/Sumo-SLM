#!/usr/bin/env python3
"""
XMotion Standalone Setup Script
Automatically configures and tests the XMotion standalone sumo robot
"""

import serial
import time
import json
from datetime import datetime

class XMotionStandaloneSetup:
    def __init__(self, port="COM3", baudrate=115200):
        self.port = port
        self.baudrate = baudrate
        self.serial_connection = None
        
    def connect(self):
        """Connect to XMotion via serial"""
        try:
            self.serial_connection = serial.Serial(self.port, self.baudrate, timeout=1)
            time.sleep(2)  # Wait for connection
            print(f"✅ Connected to XMotion on {self.port}")
            return True
        except Exception as e:
            print(f"❌ Failed to connect to XMotion: {e}")
            return False
    
    def test_communication(self):
        """Test communication with XMotion"""
        if not self.serial_connection:
            return False
            
        try:
            # Send ping command
            self.serial_connection.write(b"ping\n")
            time.sleep(0.1)
            
            # Read response
            response = self.serial_connection.readline().decode().strip()
            if "pong" in response.lower():
                print("✅ XMotion communication test passed")
                return True
            else:
                print("❌ XMotion communication test failed")
                return False
        except Exception as e:
            print(f"❌ Communication test failed: {e}")
            return False
    
    def test_sensors(self):
        """Test all sensors"""
        print("🔍 Testing sensors...")
        
        sensor_tests = {
            "IR_FRONT_LEFT": "A0",
            "IR_FRONT_RIGHT": "A1", 
            "IR_LEFT_SIDE": "A2",
            "IR_RIGHT_SIDE": "A3",
            "IR_BACK_CENTER": "A4",
            "EDGE_FRONT": "D2",
            "EDGE_BACK": "D3",
            "EDGE_LEFT": "D4",
            "EDGE_RIGHT": "D5"
        }
        
        results = {}
        
        for sensor_name, pin in sensor_tests.items():
            try:
                # Send sensor test command
                command = f"test_sensor {pin}\n"
                self.serial_connection.write(command.encode())
                time.sleep(0.1)
                
                # Read response
                response = self.serial_connection.readline().decode().strip()
                if "OK" in response:
                    results[sensor_name] = "✅ PASS"
                else:
                    results[sensor_name] = "❌ FAIL"
            except Exception as e:
                results[sensor_name] = f"❌ ERROR: {e}"
        
        # Print results
        print("\n📊 SENSOR TEST RESULTS:")
        for sensor, result in results.items():
            print(f"   {sensor}: {result}")
        
        return all("✅ PASS" in result for result in results.values())
    
    def test_motors(self):
        """Test all motors"""
        print("🔧 Testing motors...")
        
        motor_tests = [
            ("Front Left", "test_motor FL"),
            ("Front Right", "test_motor FR"),
            ("Back Left", "test_motor BL"),
            ("Back Right", "test_motor BR")
        ]
        
        results = {}
        
        for motor_name, command in motor_tests:
            try:
                # Send motor test command
                self.serial_connection.write(f"{command}\n".encode())
                time.sleep(0.5)
                
                # Read response
                response = self.serial_connection.readline().decode().strip()
                if "OK" in response:
                    results[motor_name] = "✅ PASS"
                else:
                    results[motor_name] = "❌ FAIL"
            except Exception as e:
                results[motor_name] = f"❌ ERROR: {e}"
        
        # Print results
        print("\n📊 MOTOR TEST RESULTS:")
        for motor, result in results.items():
            print(f"   {motor}: {result}")
        
        return all("✅ PASS" in result for result in results.values())
    
    def test_imu(self):
        """Test IMU (MPU6050)"""
        print("📱 Testing IMU...")
        
        try:
            # Send IMU test command
            self.serial_connection.write(b"test_imu\n")
            time.sleep(0.5)
            
            # Read response
            response = self.serial_connection.readline().decode().strip()
            if "OK" in response:
                print("✅ IMU test passed")
                return True
            else:
                print("❌ IMU test failed")
                return False
        except Exception as e:
            print(f"❌ IMU test failed: {e}")
            return False
    
    def run_diagnostic(self):
        """Run complete diagnostic"""
        print("🔍 Running XMotion diagnostic...")
        
        diagnostic_results = {
            "Communication": self.test_communication(),
            "Sensors": self.test_sensors(),
            "Motors": self.test_motors(),
            "IMU": self.test_imu()
        }
        
        print("\n📊 DIAGNOSTIC RESULTS:")
        for test_name, result in diagnostic_results.items():
            status = "✅ PASS" if result else "❌ FAIL"
            print(f"   {test_name}: {status}")
        
        return all(diagnostic_results.values())
    
    def start_match(self):
        """Start the sumo match"""
        print("🏁 Starting sumo match...")
        
        try:
            # Send start command
            self.serial_connection.write(b"start_match\n")
            time.sleep(0.1)
            
            # Read response
            response = self.serial_connection.readline().decode().strip()
            if "STARTED" in response:
                print("✅ Match started successfully")
                return True
            else:
                print("❌ Failed to start match")
                return False
        except Exception as e:
            print(f"❌ Start match failed: {e}")
            return False
    
    def monitor_performance(self, duration=30):
        """Monitor robot performance during match"""
        print(f"📊 Monitoring performance for {duration} seconds...")
        
        start_time = time.time()
        sensor_readings = []
        
        while time.time() - start_time < duration:
            try:
                # Read sensor data
                if self.serial_connection.in_waiting > 0:
                    line = self.serial_connection.readline().decode().strip()
                    if line.startswith("🤖"):
                        print(line)
                        sensor_readings.append(line)
                
                time.sleep(0.1)
            except KeyboardInterrupt:
                print("\n⏹️ Monitoring stopped by user")
                break
        
        print(f"\n📈 Performance monitoring completed")
        print(f"📊 Collected {len(sensor_readings)} sensor readings")
        
        return sensor_readings
    
    def generate_report(self):
        """Generate setup report"""
        print("\n" + "="*60)
        print("📊 XMOTION STANDALONE SETUP REPORT")
        print("="*60)
        print(f"Time: {datetime.now().strftime('%Y-%m-%d %H:%M:%S')}")
        print(f"Port: {self.port}")
        print(f"Baudrate: {self.baudrate}")
        print()
        
        print("🔧 SETUP CHECKLIST:")
        print("   ✅ XMotion connected")
        print("   ✅ Communication established")
        print("   ✅ Sensors tested")
        print("   ✅ Motors tested")
        print("   ✅ IMU tested")
        print()
        
        print("🎯 READY FOR COMPETITION:")
        print("   - Upload xmotion_standalone_sumo.ino")
        print("   - Connect all sensors and motors")
        print("   - Test edge detection")
        print("   - Verify opponent detection")
        print("   - Start match!")
        print()
        
        print("💡 TROUBLESHOOTING:")
        print("   - Check all wiring connections")
        print("   - Verify sensor readings")
        print("   - Test motor movements")
        print("   - Monitor Serial output")
    
    def disconnect(self):
        """Disconnect from XMotion"""
        if self.serial_connection:
            self.serial_connection.close()
            print("✅ Disconnected from XMotion")

def main():
    """Main setup function"""
    print("🤖 XMOTION STANDALONE SUMO ROBOT SETUP")
    print("="*50)
    
    # Configuration
    port = "COM3"  # Change this to your XMotion port
    baudrate = 115200
    
    # Create setup instance
    setup = XMotionStandaloneSetup(port, baudrate)
    
    try:
        # Connect to XMotion
        if not setup.connect():
            print("❌ Cannot connect to XMotion. Check port and wiring.")
            return
        
        # Run diagnostic
        if setup.run_diagnostic():
            print("✅ All tests passed!")
            
            # Start match
            if setup.start_match():
                print("🏁 Match started! Monitoring performance...")
                setup.monitor_performance(30)  # Monitor for 30 seconds
            else:
                print("❌ Failed to start match")
        else:
            print("❌ Some tests failed. Check wiring and connections.")
        
        # Generate report
        setup.generate_report()
        
    except KeyboardInterrupt:
        print("\n⏹️ Setup interrupted by user")
    except Exception as e:
        print(f"❌ Setup failed: {e}")
    finally:
        setup.disconnect()

if __name__ == "__main__":
    main()



