#!/usr/bin/env python3
"""
Test Arduino Interface for XMotion Sumo Robot AI
Tests communication between Python and Arduino
"""

import time
from arduino_interface import ArduinoInterface, ArduinoAIController

def test_arduino_connection():
    """Test Arduino connection"""
    print("🔌 Testing Arduino Connection")
    print("=" * 40)
    
    # Try different common ports
    ports = ["COM3", "COM4", "COM5", "/dev/ttyUSB0", "/dev/ttyACM0"]
    
    for port in ports:
        print(f"🔍 Trying port {port}...")
        arduino = ArduinoInterface(port)
        
        if arduino.connect():
            print(f"✅ Connected to Arduino on {port}")
            
            # Test communication
            print("📡 Testing communication...")
            time.sleep(2)
            
            # Get sensor data
            sensor_data = arduino.get_sensor_data()
            print(f"📊 Sensor Data:")
            print(f"   IR: {sensor_data.ir_sensors}")
            print(f"   Edge: {sensor_data.edge_sensors}")
            print(f"   IMU: gyro_z={sensor_data.gyro_z:.2f}, accel_x={sensor_data.accel_x:.2f}, accel_y={sensor_data.accel_y:.2f}")
            print(f"   Time: {sensor_data.match_time:.1f}s")
            
            # Test motor command
            print("🤖 Testing motor command...")
            arduino.send_motor_command(50, 50, 1000, "TEST")
            time.sleep(1)
            arduino.send_stop_command()
            
            # Disconnect
            arduino.disconnect()
            print("✅ Test completed successfully!")
            return port
        else:
            print(f"❌ Failed to connect on {port}")
    
    print("❌ No Arduino found on any port")
    return None

def test_ai_control():
    """Test AI control with Arduino"""
    print("\n🤖 Testing AI Control")
    print("=" * 40)
    
    # Find working port
    port = test_arduino_connection()
    if not port:
        print("❌ No Arduino found, skipping AI control test")
        return
    
    # Create AI controller
    controller = ArduinoAIController(port)
    
    try:
        # Start AI control
        if controller.start_ai_control():
            print("🤖 AI control started")
            print("⏱️  Running for 10 seconds...")
            
            # Run for 10 seconds
            start_time = time.time()
            while time.time() - start_time < 10:
                # Get sensor summary
                summary = controller.arduino.get_sensor_summary()
                print(f"📊 Sensors: IR={summary['ir_sensors']}, Edge={summary['edge_sensors']}")
                print(f"🧠 IMU: gyro_z={summary['imu']['gyro_z']:.2f}")
                
                time.sleep(1)
            
            # Stop AI control
            controller.stop_ai_control()
            print("✅ AI control test completed!")
        else:
            print("❌ Failed to start AI control")
    
    except KeyboardInterrupt:
        print("\n🛑 Test interrupted")
        controller.stop_ai_control()

def test_motor_commands():
    """Test motor commands"""
    print("\n🎯 Testing Motor Commands")
    print("=" * 40)
    
    # Find working port
    port = test_arduino_connection()
    if not port:
        print("❌ No Arduino found, skipping motor test")
        return
    
    arduino = ArduinoInterface(port)
    
    if arduino.connect():
        print("🤖 Testing motor commands...")
        
        # Test different motor commands
        commands = [
            (50, 50, 2000, "FORWARD"),
            (-50, -50, 2000, "BACKWARD"),
            (50, -50, 1000, "LEFT_TURN"),
            (-50, 50, 1000, "RIGHT_TURN"),
            (0, 0, 1000, "STOP")
        ]
        
        for left, right, duration, strategy in commands:
            print(f"🎯 Executing: {strategy} L:{left} R:{right}")
            arduino.send_motor_command(left, right, duration, strategy)
            time.sleep(duration / 1000.0 + 0.5)  # Wait for command to complete
        
        arduino.disconnect()
        print("✅ Motor command test completed!")
    else:
        print("❌ Failed to connect to Arduino")

def main():
    """Main test function"""
    print("🧪 Arduino Interface Test Suite")
    print("=" * 50)
    
    # Test 1: Connection
    port = test_arduino_connection()
    
    if port:
        # Test 2: Motor commands
        test_motor_commands()
        
        # Test 3: AI control
        test_ai_control()
        
        print("\n🎉 All tests completed!")
        print("🚀 Arduino interface is ready for XMotion robot!")
    else:
        print("\n❌ Arduino not found")
        print("🔧 Troubleshooting:")
        print("1. Check Arduino is connected")
        print("2. Install XMotion_Sumo_AI.ino on Arduino")
        print("3. Check COM port in Device Manager")
        print("4. Try different USB cable")

if __name__ == "__main__":
    main()

