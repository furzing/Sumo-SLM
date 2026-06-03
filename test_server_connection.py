#!/usr/bin/env python3
"""
Test Server Connection
Simple test to check if the AI server is running and responding
"""

import requests
import time
import json

def test_server_connection(server_url):
    """Test basic server connection"""
    try:
        # Test health endpoint
        print(f"🔍 Testing server health at {server_url}/health...")
        response = requests.get(f"{server_url}/health", timeout=5)
        if response.status_code == 200:
            print("✅ Server is running!")
            print(f"   Response: {response.json()}")
        else:
            print(f"❌ Health check failed: {response.status_code}")
            return False
    except requests.exceptions.RequestException as e:
        print(f"❌ Connection failed: {e}")
        return False
    
    # Test decision endpoint with simple data
    print(f"\n🔍 Testing decision endpoint...")
    test_data = {
        'ir_sensors': [1.0, 0.0, 0.0, 0.0, 0.0],  # Front only
        'edge_sensors': [0.2, 0.1, 0.3, 0.2],  # Safe
        'imu': {'gyro_z': 2.1, 'accel_x': 0.02, 'accel_y': 0.01},
        'match_time': 1.5
    }
    
    try:
        start_time = time.time()
        response = requests.post(f"{server_url}/decision", json=test_data, timeout=10)
        processing_time = (time.time() - start_time) * 1000
        
        if response.status_code == 200:
            result = response.json()
            print("✅ Decision endpoint working!")
            print(f"   Decision: {result.get('strategy', 'unknown')}")
            print(f"   Confidence: {result.get('confidence', 0):.2f}")
            print(f"   Processing Time: {processing_time:.0f}ms")
            return True
        else:
            print(f"❌ Decision endpoint failed: {response.status_code}")
            print(f"   Response: {response.text}")
            return False
    except requests.exceptions.RequestException as e:
        print(f"❌ Decision request failed: {e}")
        return False

def main():
    """Test server connection"""
    server_url = "http://192.168.4.248:5000"
    
    print("🤖 SUMO ROBOT AI SERVER CONNECTION TEST")
    print("=" * 50)
    print(f"Server: {server_url}")
    print()
    
    if test_server_connection(server_url):
        print("\n🎉 Server is working correctly!")
        print("🚀 Ready to run comprehensive tests!")
    else:
        print("\n⚠️ Server connection failed!")
        print("🔧 Check if the server is running:")
        print("   python advanced_sumo_ai_server.py")

if __name__ == "__main__":
    main()


