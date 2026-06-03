#!/usr/bin/env python3
"""
Debug Server - Check what the AI server is receiving and processing
"""

import requests
import time
import json

def debug_server(server_url):
    """Debug what the server is receiving"""
    print("🔍 DEBUGGING AI SERVER")
    print("=" * 40)
    
    # Test with simple data
    test_data = {
        'ir_sensors': [1.0, 0.0, 0.0, 0.0, 0.0],  # Front only
        'edge_sensors': [0.2, 0.1, 0.3, 0.2],  # Safe
        'imu': {'gyro_z': 2.1, 'accel_x': 0.02, 'accel_y': 0.01},
        'match_time': 1.5
    }
    
    print(f"📤 Sending data: {json.dumps(test_data, indent=2)}")
    print()
    
    try:
        response = requests.post(f"{server_url}/decision", json=test_data, timeout=15)
        print(f"📥 Response status: {response.status_code}")
        print(f"📥 Response headers: {dict(response.headers)}")
        print(f"📥 Response text: {response.text}")
        
        if response.status_code == 200:
            result = response.json()
            print(f"📊 Parsed result: {json.dumps(result, indent=2)}")
        else:
            print(f"❌ Error response: {response.text}")
            
    except Exception as e:
        print(f"❌ Exception: {e}")

if __name__ == "__main__":
    debug_server("http://192.168.4.248:5000")


