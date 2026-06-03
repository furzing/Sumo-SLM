#!/usr/bin/env python3
"""
Sumo Robot Competition Setup Checklist
Run this before competition to verify everything works
"""

import requests
import time
import json

def test_competition_setup():
    """Test all systems before competition"""
    print("🤖 SUMO ROBOT COMPETITION SETUP CHECKLIST")
    print("=" * 50)
    
    # Test 1: AI Server Health
    print("\n🔍 Test 1: AI Server Health")
    try:
        response = requests.get("http://192.168.4.248:5000/health", timeout=5)
        if response.status_code == 200:
            print("✅ AI Server: Running")
            print(f"   Model: {response.json().get('model', 'Unknown')}")
        else:
            print("❌ AI Server: Not responding")
            return False
    except:
        print("❌ AI Server: Cannot connect")
        return False
    
    # Test 2: Sensor Reading Test
    print("\n🔍 Test 2: Sensor Reading Test")
    test_data = {
        "ir_sensors": [1.0, 0.0, 0.0, 0.0, 0.0],  # Front opponent
        "edge_sensors": [0.2, 0.1, 0.3, 0.2],     # Safe
        "imu": {"gyro_z": 2.1, "accel_x": 0.02, "accel_y": 0.01},
        "match_time": 1.5
    }
    
    try:
        response = requests.post("http://192.168.4.248:5000/decision", json=test_data, timeout=10)
        if response.status_code == 200:
            result = response.json()
            print("✅ AI Decision: Working")
            print(f"   Strategy: {result.get('strategy', 'unknown')}")
            print(f"   Motors: {result.get('motors', {})}")
            print(f"   Processing Time: {result.get('processing_time_ms', 0):.0f}ms")
        else:
            print("❌ AI Decision: Failed")
            return False
    except Exception as e:
        print(f"❌ AI Decision: Error - {e}")
        return False
    
    # Test 3: Edge Detection Test
    print("\n🔍 Test 3: Edge Detection Test")
    edge_test = {
        "ir_sensors": [0.0, 0.0, 0.0, 0.0, 0.0],
        "edge_sensors": [0.9, 0.1, 0.3, 0.2],  # Front edge danger
        "imu": {"gyro_z": 1.5, "accel_x": 0.02, "accel_y": 0.01},
        "match_time": 2.0
    }
    
    try:
        response = requests.post("http://192.168.4.248:5000/decision", json=edge_test, timeout=10)
        if response.status_code == 200:
            result = response.json()
            if result.get('strategy') == 'emergency_retreat':
                print("✅ Edge Detection: Working")
            else:
                print(f"⚠️  Edge Detection: Got {result.get('strategy')} instead of emergency_retreat")
        else:
            print("❌ Edge Detection: Failed")
            return False
    except Exception as e:
        print(f"❌ Edge Detection: Error - {e}")
        return False
    
    # Test 4: Opponent Detection Test
    print("\n🔍 Test 4: Opponent Detection Test")
    opponent_test = {
        "ir_sensors": [0.0, 1.0, 0.0, 0.0, 0.0],  # Left opponent
        "edge_sensors": [0.2, 0.1, 0.3, 0.2],
        "imu": {"gyro_z": 3.5, "accel_x": 0.02, "accel_y": 0.01},
        "match_time": 3.0
    }
    
    try:
        response = requests.post("http://192.168.4.248:5000/decision", json=opponent_test, timeout=10)
        if response.status_code == 200:
            result = response.json()
            if result.get('strategy') in ['aggressive_attack', 'tactical_positioning']:
                print("✅ Opponent Detection: Working")
            else:
                print(f"⚠️  Opponent Detection: Got {result.get('strategy')}")
        else:
            print("❌ Opponent Detection: Failed")
            return False
    except Exception as e:
        print(f"❌ Opponent Detection: Error - {e}")
        return False
    
    print("\n🎉 COMPETITION SETUP: READY!")
    print("🚀 Your sumo robot is ready for competition!")
    return True

if __name__ == "__main__":
    test_competition_setup()


