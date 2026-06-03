#!/usr/bin/env python3
"""
Comprehensive Test Suite for Digital IR Sensor Layout
Tests smart directional attacks, edge cases, and complex scenarios with digital sensors
"""

import requests
import time
import json
from datetime import datetime

def print_sensor_analysis(sensor_data, analysis=None):
    """Print detailed sensor analysis for verification"""
    print(f"   📊 SENSOR READINGS:")
    print(f"      IR Sensors: {sensor_data['ir_sensors']} (Digital: 1=opponent, 0=clear)")
    print(f"      Edge Sensors: {sensor_data['edge_sensors']} (Analog: >0.7=white/danger)")
    print(f"      IMU Gyro Z: {sensor_data['imu']['gyro_z']}")
    print(f"      IMU Accel X: {sensor_data['imu']['accel_x']}")
    print(f"      IMU Accel Y: {sensor_data['imu']['accel_y']}")

    if analysis:
        print(f"   🔍 AI ANALYSIS:")
        print(f"      Opponent detected: {analysis.get('opponent_detected', 'Unknown')}")
        print(f"      Opponent direction: {analysis.get('opponent_direction', 'None')}")
        print(f"      Opponent distance: {analysis.get('opponent_distance', 0):.2f}")
        print(f"      Edge detected: {analysis.get('edge_detected', 'Unknown')}")
        print(f"      Edge direction: {analysis.get('edge_direction', 'None')}")
        print(f"      Robot stability: {analysis.get('robot_stability', 'Unknown')}")
        print(f"      Opponent strength: {analysis.get('opponent_strength', 'unknown')}")
        print(f"      Being pushed: {analysis.get('being_pushed', False)}")
        print(f"      Edge danger: {analysis.get('edge_danger', False)}")
        print(f"      Threat level: {analysis.get('threat_level', 'Unknown')}")
    else:
        print(f"   🔍 EXPECTED SCENARIO:")
        # Analyze sensor data to show what we expect
        ir_detected = any(sensor_data['ir_sensors'])
        edge_detected = any(s > 0.7 for s in sensor_data['edge_sensors'])
        gyro_z = sensor_data['imu']['gyro_z']
        accel_x = sensor_data['imu']['accel_x']

        if edge_detected:
            print(f"      Expected: EMERGENCY_RETREAT (edge detected)")
        elif abs(gyro_z) > 100:
            print(f"      Expected: STABILIZE (robot spinning)")
        elif accel_x > 0.5:
            print(f"      Expected: TACTICAL_POSITIONING (being pushed back)")
        elif ir_detected:
            print(f"      Expected: AGGRESSIVE_ATTACK (opponent detected)")
        else:
            print(f"      Expected: SEARCH_PATTERN (no opponent)")

def test_ai_decision(server_url, test_data):
    """Test AI decision making with sensor data"""
    try:
        start_time = time.time()
        response = requests.post(f"{server_url}/decision", json=test_data, timeout=5)
        processing_time = (time.time() - start_time) * 1000
        
        if response.status_code == 200:
            result = response.json()
            return result, processing_time, None
        else:
            return None, processing_time, f"HTTP {response.status_code}: {response.text}"
    except requests.exceptions.RequestException as e:
        return None, 0, str(e)

def main():
    """Run comprehensive test suite"""
    server_url = "http://172.20.10.2:5000"
    
    print("🤖 ADVANCED SUMO ROBOT AI - COMPREHENSIVE DIGITAL SENSOR TEST")
    print("=" * 70)
    print(f"Server: {server_url}")
    print(f"Time: {datetime.now().strftime('%Y-%m-%d %H:%M:%S')}")
    print()
    
    # Comprehensive test cases for digital IR sensor layout
    test_cases = [
        # Basic Detection Tests
        {
            'name': 'Test 1: Front Opponent - Direct Attack',
            'description': 'Opponent directly in front - should attack forward',
            'data': {
                'ir_sensors': [1.0, 0.0, 0.0, 0.0, 0.0],  # Front only (digital as analog)
                'edge_sensors': [0.2, 0.1, 0.3, 0.2],  # Safe
                'imu': {'gyro_z': 2.1, 'accel_x': 0.02, 'accel_y': 0.01},
                'match_time': 1.5
            },
            'expected': 'aggressive_attack'
        },
        
        {
            'name': 'Test 2: Left Opponent - Turn Right',
            'description': 'Opponent on left side - should turn right to face',
            'data': {
                'ir_sensors': [0, 1, 0, 0, 0],  # Left only
                'edge_sensors': [0.2, 0.1, 0.3, 0.2],  # Safe
                'imu': {'gyro_z': 3.5, 'accel_x': 0.02, 'accel_y': 0.01},
                'match_time': 3.2
            },
            'expected': 'aggressive_attack'
        },
        
        {
            'name': 'Test 3: Right Opponent - Turn Left',
            'description': 'Opponent on right side - should turn left to face',
            'data': {
                'ir_sensors': [0, 0, 1, 0, 0],  # Right only
                'edge_sensors': [0.2, 0.1, 0.3, 0.2],  # Safe
                'imu': {'gyro_z': 4.2, 'accel_x': 0.02, 'accel_y': 0.01},
                'match_time': 5.8
            },
            'expected': 'aggressive_attack'
        },
        
        {
            'name': 'Test 4: Back Opponent - Counter Attack',
            'description': 'Opponent behind - should counter attack',
            'data': {
                'ir_sensors': [0, 0, 0, 1, 0],  # Back only
                'edge_sensors': [0.2, 0.1, 0.3, 0.2],  # Safe
                'imu': {'gyro_z': 1.8, 'accel_x': 0.02, 'accel_y': 0.01},
                'match_time': 8.1
            },
            'expected': 'counter_attack'
        },
        
        {
            'name': 'Test 5: Front Left Opponent - Slight Right Turn',
            'description': 'Opponent front left - should attack with slight right turn',
            'data': {
                'ir_sensors': [0, 0, 0, 0, 1],  # Front left only
                'edge_sensors': [0.2, 0.1, 0.3, 0.2],  # Safe
                'imu': {'gyro_z': 2.5, 'accel_x': 0.02, 'accel_y': 0.01},
                'match_time': 10.3
            },
            'expected': 'aggressive_attack'
        },
        
        # Multiple Sensor Tests
        {
            'name': 'Test 6: Multiple Sensors - Close Combat',
            'description': 'Multiple sensors detecting opponent - close combat',
            'data': {
                'ir_sensors': [1, 1, 0, 0, 0],  # Front + Left
                'edge_sensors': [0.2, 0.1, 0.3, 0.2],  # Safe
                'imu': {'gyro_z': 5.2, 'accel_x': 0.02, 'accel_y': 0.01},
                'match_time': 12.7
            },
            'expected': 'aggressive_attack'
        },
        
        {
            'name': 'Test 7: Multiple Sensors - Surrounded',
            'description': 'Opponent detected on multiple sides - tactical positioning',
            'data': {
                'ir_sensors': [1, 0, 1, 0, 0],  # Front + Right
                'edge_sensors': [0.2, 0.1, 0.3, 0.2],  # Safe
                'imu': {'gyro_z': 6.8, 'accel_x': 0.02, 'accel_y': 0.01},
                'match_time': 15.4
            },
            'expected': 'aggressive_attack'
        },
        
        # Being Pushed Tests
        {
            'name': 'Test 8: Being Pushed Back - Stronger Opponent',
            'description': 'Opponent detected and being pushed back - tactical positioning',
            'data': {
                'ir_sensors': [1, 0, 0, 0, 0],  # Front
                'edge_sensors': [0.2, 0.1, 0.3, 0.2],  # Safe
                'imu': {'gyro_z': 3.2, 'accel_x': 0.7, 'accel_y': 0.02},  # Being pushed
                'match_time': 18.9
            },
            'expected': 'tactical_positioning'
        },
        
        {
            'name': 'Test 9: Being Pushed Back - Left Turn',
            'description': 'Being pushed back with left opponent - turn left to get behind',
            'data': {
                'ir_sensors': [0, 1, 0, 0, 0],  # Left
                'edge_sensors': [0.2, 0.1, 0.3, 0.2],  # Safe
                'imu': {'gyro_z': 4.1, 'accel_x': 0.6, 'accel_y': 0.02},  # Being pushed
                'match_time': 21.6
            },
            'expected': 'tactical_positioning'
        },
        
        {
            'name': 'Test 10: Being Pushed Back - Right Turn',
            'description': 'Being pushed back with right opponent - turn right to get behind',
            'data': {
                'ir_sensors': [0, 0, 1, 0, 0],  # Right
                'edge_sensors': [0.2, 0.1, 0.3, 0.2],  # Safe
                'imu': {'gyro_z': 2.8, 'accel_x': 0.8, 'accel_y': 0.02},  # Being pushed
                'match_time': 24.3
            },
            'expected': 'tactical_positioning'
        },
        
        # Edge Detection Tests
        {
            'name': 'Test 11: Front Edge - Emergency Retreat',
            'description': 'Front edge detected (white line) - emergency retreat',
            'data': {
                'ir_sensors': [0, 0, 0, 0, 0],  # No opponent
                'edge_sensors': [0.9, 0.2, 0.3, 0.2],  # Front edge white
                'imu': {'gyro_z': 1.5, 'accel_x': 0.02, 'accel_y': 0.01},
                'match_time': 27.1
            },
            'expected': 'emergency_retreat'
        },
        
        {
            'name': 'Test 12: Back Edge - Emergency Retreat',
            'description': 'Back edge detected (white line) - emergency retreat',
            'data': {
                'ir_sensors': [0, 0, 0, 0, 0],  # No opponent
                'edge_sensors': [0.2, 0.9, 0.3, 0.2],  # Back edge white
                'imu': {'gyro_z': 2.3, 'accel_x': 0.02, 'accel_y': 0.01},
                'match_time': 29.8
            },
            'expected': 'emergency_retreat'
        },
        
        {
            'name': 'Test 13: Left Edge - Emergency Retreat',
            'description': 'Left edge detected (white line) - emergency retreat',
            'data': {
                'ir_sensors': [0, 0, 0, 0, 0],  # No opponent
                'edge_sensors': [0.2, 0.1, 0.9, 0.2],  # Left edge white
                'imu': {'gyro_z': 1.8, 'accel_x': 0.02, 'accel_y': 0.01},
                'match_time': 32.5
            },
            'expected': 'emergency_retreat'
        },
        
        {
            'name': 'Test 14: Right Edge - Emergency Retreat',
            'description': 'Right edge detected (white line) - emergency retreat',
            'data': {
                'ir_sensors': [0, 0, 0, 0, 0],  # No opponent
                'edge_sensors': [0.2, 0.1, 0.3, 0.9],  # Right edge white
                'imu': {'gyro_z': 2.7, 'accel_x': 0.02, 'accel_y': 0.01},
                'match_time': 35.2
            },
            'expected': 'emergency_retreat'
        },
        
        # Edge + Opponent Tests
        {
            'name': 'Test 15: Edge + Opponent Behind - Edge Avoidance',
            'description': 'Opponent behind and edge nearby - edge avoidance',
            'data': {
                'ir_sensors': [0, 0, 0, 1, 0],  # Back
                'edge_sensors': [0.2, 0.1, 0.8, 0.2],  # Left edge white
                'imu': {'gyro_z': 3.5, 'accel_x': 0.02, 'accel_y': 0.01},
                'match_time': 38.7
            },
            'expected': 'edge_avoidance'
        },
        
        {
            'name': 'Test 16: Edge + Opponent Front - Edge Avoidance',
            'description': 'Opponent front and edge nearby - edge avoidance',
            'data': {
                'ir_sensors': [1, 0, 0, 0, 0],  # Front
                'edge_sensors': [0.2, 0.1, 0.3, 0.8],  # Right edge white
                'imu': {'gyro_z': 4.2, 'accel_x': 0.02, 'accel_y': 0.01},
                'match_time': 41.3
            },
            'expected': 'edge_avoidance'
        },
        
        # Robot Stability Tests
        {
            'name': 'Test 17: Robot Spinning - Stabilize',
            'description': 'Robot spinning out of control - stabilize',
            'data': {
                'ir_sensors': [0, 0, 0, 0, 0],  # No opponent
                'edge_sensors': [0.2, 0.1, 0.3, 0.2],  # Safe
                'imu': {'gyro_z': 180.5, 'accel_x': 0.02, 'accel_y': 0.01},  # Spinning
                'match_time': 44.1
            },
            'expected': 'stabilize'
        },
        
        {
            'name': 'Test 18: Robot Spinning with Opponent - Stabilize',
            'description': 'Robot spinning with opponent detected - prioritize stability',
            'data': {
                'ir_sensors': [1, 0, 0, 0, 0],  # Front
                'edge_sensors': [0.2, 0.1, 0.3, 0.2],  # Safe
                'imu': {'gyro_z': 200.3, 'accel_x': 0.02, 'accel_y': 0.01},  # Spinning
                'match_time': 46.8
            },
            'expected': 'stabilize'
        },
        
        # No Opponent Tests
        {
            'name': 'Test 19: No Opponent - Search Pattern',
            'description': 'No opponent detected - search pattern',
            'data': {
                'ir_sensors': [0, 0, 0, 0, 0],  # No opponent
                'edge_sensors': [0.2, 0.1, 0.3, 0.2],  # Safe
                'imu': {'gyro_z': 2.1, 'accel_x': 0.02, 'accel_y': 0.01},
                'match_time': 49.5
            },
            'expected': 'search_pattern'
        },
        
        # Complex Scenarios
        {
            'name': 'Test 20: Complex - Multiple Opponents + Edge',
            'description': 'Multiple sensors + edge detection - complex scenario',
            'data': {
                'ir_sensors': [1, 1, 0, 0, 0],  # Front + Left
                'edge_sensors': [0.2, 0.1, 0.8, 0.2],  # Left edge white
                'imu': {'gyro_z': 5.2, 'accel_x': 0.02, 'accel_y': 0.01},
                'match_time': 52.3
            },
            'expected': 'edge_avoidance'
        },
        
        {
            'name': 'Test 21: Complex - Being Pushed + Edge',
            'description': 'Being pushed back with edge nearby - complex scenario',
            'data': {
                'ir_sensors': [1, 0, 0, 0, 0],  # Front
                'edge_sensors': [0.8, 0.1, 0.3, 0.2],  # Front edge white
                'imu': {'gyro_z': 3.8, 'accel_x': 0.6, 'accel_y': 0.02},  # Being pushed
                'match_time': 55.1
            },
            'expected': 'emergency_retreat'
        },
        
        {
            'name': 'Test 22: Complex - All Sensors Active',
            'description': 'All sensors detecting opponent - maximum complexity',
            'data': {
                'ir_sensors': [1, 1, 1, 1, 1],  # All sensors
                'edge_sensors': [0.2, 0.1, 0.3, 0.2],  # Safe
                'imu': {'gyro_z': 8.5, 'accel_x': 0.02, 'accel_y': 0.01},
                'match_time': 57.9
            },
            'expected': 'aggressive_attack'
        }
    ]
    
    # Run tests
    passed = 0
    failed = 0
    total_time = 0
    
    for i, test_case in enumerate(test_cases, 1):
        print(f"🧪 {test_case['name']}")
        print(f"   📝 {test_case['description']}")
        print_sensor_analysis(test_case['data'])
        
        # Test AI decision
        result, processing_time, error = test_ai_decision(server_url, test_case['data'])
        total_time += processing_time
        
        if error:
            print(f"   ❌ ERROR: {error}")
            failed += 1
        else:
            decision = result.get('strategy', 'unknown')
            confidence = result.get('confidence', 0)
            analysis = result.get('sensor_analysis', {})
            
            print_sensor_analysis(test_case['data'], analysis)
            print(f"   🤖 AI Decision: {decision} (Confidence: {confidence:.2f})")
            print(f"   ⏱️  Processing Time: {processing_time:.0f}ms")
            
            if decision == test_case['expected']:
                print(f"   ✅ PASSED")
                passed += 1
            else:
                print(f"   ❌ FAILED - Expected: {test_case['expected']}, Got: {decision}")
                failed += 1
        
        print()
    
    # Summary
    print("=" * 70)
    print("📊 COMPREHENSIVE TEST SUMMARY")
    print("=" * 70)
    print(f"✅ Passed: {passed}")
    print(f"❌ Failed: {failed}")
    print(f"📈 Success Rate: {(passed/(passed+failed)*100):.1f}%")
    print(f"⏱️  Average Processing Time: {(total_time/len(test_cases)):.0f}ms")
    print(f"🕒 Total Test Time: {(total_time/1000):.2f}s")
    
    if failed == 0:
        print("\n🎉 ALL TESTS PASSED! 🤖")
        print("🚀 Your sumo robot AI is ready for competition!")
    else:
        print(f"\n⚠️  {failed} tests failed. Check the AI logic and sensor configuration.")
        print("🔧 Consider adjusting sensor thresholds or decision logic.")

if __name__ == "__main__":
    main()
