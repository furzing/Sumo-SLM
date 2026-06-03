#!/usr/bin/env python3
"""
Test Suite for Digital IR Sensor Layout
Tests the new sensor configuration with digital IR sensors and analog edge sensors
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
    server_url = "http://192.168.4.72:5000"
    
    print("🤖 ADVANCED SUMO ROBOT AI - DIGITAL SENSOR TEST SUITE")
    print("=" * 60)
    print(f"Server: {server_url}")
    print(f"Time: {datetime.now().strftime('%Y-%m-%d %H:%M:%S')}")
    print()
    
    # Test cases for digital IR sensor layout
    test_cases = [
        # Test 1: Front Detection
        {
            'name': 'Test 1: Front Detection',
            'description': 'Opponent detected by front sensor - should attack aggressively',
            'data': {
                'ir_sensors': [1, 0, 0, 0, 0],  # Front sensor only
                'edge_sensors': [0.2, 0.1, 0.3, 0.2],  # No edge (black ring)
                'imu': {'gyro_z': 5.2, 'accel_x': 0.02, 'accel_y': 0.01},
                'match_time': 2.1
            },
            'expected': 'aggressive_attack'
        },
        
        # Test 2: Left Detection
        {
            'name': 'Test 2: Left Detection',
            'description': 'Opponent detected by left sensor - should turn right to face opponent',
            'data': {
                'ir_sensors': [0, 1, 0, 0, 0],  # Left sensor only
                'edge_sensors': [0.2, 0.1, 0.3, 0.2],  # No edge (black ring)
                'imu': {'gyro_z': -2.1, 'accel_x': 0.01, 'accel_y': 0.03},
                'match_time': 5.3
            },
            'expected': 'aggressive_attack'
        },
        
        # Test 3: Right Detection
        {
            'name': 'Test 3: Right Detection',
            'description': 'Opponent detected by right sensor - should turn left to face opponent',
            'data': {
                'ir_sensors': [0, 0, 1, 0, 0],  # Right sensor only
                'edge_sensors': [0.2, 0.1, 0.3, 0.2],  # No edge (black ring)
                'imu': {'gyro_z': 6.2, 'accel_x': 0.02, 'accel_y': 0.01},
                'match_time': 6.7
            },
            'expected': 'aggressive_attack'
        },
        
        # Test 4: Back Detection
        {
            'name': 'Test 4: Back Detection',
            'description': 'Opponent detected behind - should counter attack',
            'data': {
                'ir_sensors': [0, 0, 0, 1, 0],  # Back sensor only
                'edge_sensors': [0.2, 0.1, 0.3, 0.2],  # No edge (black ring)
                'imu': {'gyro_z': 12.3, 'accel_x': 0.02, 'accel_y': 0.01},
                'match_time': 8.9
            },
            'expected': 'counter_attack'
        },
        
        # Test 5: Front Left Detection
        {
            'name': 'Test 5: Front Left Detection',
            'description': 'Opponent detected by front left sensor - should attack with slight right turn',
            'data': {
                'ir_sensors': [0, 0, 0, 0, 1],  # Front left sensor only
                'edge_sensors': [0.2, 0.1, 0.3, 0.2],  # No edge (black ring)
                'imu': {'gyro_z': 9.8, 'accel_x': 0.02, 'accel_y': 0.01},
                'match_time': 11.2
            },
            'expected': 'aggressive_attack'
        },
        
        # Test 6: Multiple Sensors (Close Opponent)
        {
            'name': 'Test 6: Multiple Sensors - Close Opponent',
            'description': 'Multiple sensors detecting opponent - should attack aggressively',
            'data': {
                'ir_sensors': [1, 1, 0, 0, 0],  # Front and left sensors
                'edge_sensors': [0.2, 0.1, 0.3, 0.2],  # No edge (black ring)
                'imu': {'gyro_z': 3.5, 'accel_x': 0.02, 'accel_y': 0.01},
                'match_time': 15.4
            },
            'expected': 'aggressive_attack'
        },
        
        # Test 7: Being Pushed Back
        {
            'name': 'Test 7: Being Pushed Back',
            'description': 'Opponent detected and being pushed back - should use tactical positioning',
            'data': {
                'ir_sensors': [1, 0, 0, 0, 0],  # Front sensor
                'edge_sensors': [0.2, 0.1, 0.3, 0.2],  # No edge (black ring)
                'imu': {'gyro_z': 4.2, 'accel_x': 0.8, 'accel_y': 0.02},  # Being pushed back
                'match_time': 18.7
            },
            'expected': 'tactical_positioning'
        },
        
        # Test 8: Edge Detection - Front
        {
            'name': 'Test 8: Edge Detection - Front',
            'description': 'Front edge detected (white line) - should emergency retreat',
            'data': {
                'ir_sensors': [0, 0, 0, 0, 0],  # No opponent
                'edge_sensors': [0.85, 0.2, 0.3, 0.2],  # Front edge white
                'imu': {'gyro_z': 2.1, 'accel_x': 0.02, 'accel_y': 0.01},
                'match_time': 22.1
            },
            'expected': 'emergency_retreat'
        },
        
        # Test 9: Edge Detection - Left
        {
            'name': 'Test 9: Edge Detection - Left',
            'description': 'Left edge detected (white line) - should emergency retreat',
            'data': {
                'ir_sensors': [0, 0, 0, 0, 0],  # No opponent
                'edge_sensors': [0.2, 0.1, 0.9, 0.2],  # Left edge white
                'imu': {'gyro_z': 1.5, 'accel_x': 0.02, 'accel_y': 0.01},
                'match_time': 25.3
            },
            'expected': 'emergency_retreat'
        },
        
        # Test 10: Robot Spinning
        {
            'name': 'Test 10: Robot Spinning',
            'description': 'Robot spinning out of control - should stabilize',
            'data': {
                'ir_sensors': [0, 0, 0, 0, 0],  # No opponent
                'edge_sensors': [0.2, 0.1, 0.3, 0.2],  # No edge (black ring)
                'imu': {'gyro_z': 150.5, 'accel_x': 0.02, 'accel_y': 0.01},  # Spinning
                'match_time': 28.9
            },
            'expected': 'stabilize'
        },
        
        # Test 11: No Opponent
        {
            'name': 'Test 11: No Opponent',
            'description': 'No opponent detected - should search pattern',
            'data': {
                'ir_sensors': [0, 0, 0, 0, 0],  # No opponent
                'edge_sensors': [0.2, 0.1, 0.3, 0.2],  # No edge (black ring)
                'imu': {'gyro_z': 2.1, 'accel_x': 0.02, 'accel_y': 0.01},
                'match_time': 32.1
            },
            'expected': 'search_pattern'
        },
        
        # Test 12: Edge + Opponent Behind
        {
            'name': 'Test 12: Edge + Opponent Behind',
            'description': 'Opponent behind and edge nearby - should edge avoidance',
            'data': {
                'ir_sensors': [0, 0, 0, 1, 0],  # Back sensor
                'edge_sensors': [0.2, 0.1, 0.8, 0.2],  # Left edge white
                'imu': {'gyro_z': 5.2, 'accel_x': 0.02, 'accel_y': 0.01},
                'match_time': 35.7
            },
            'expected': 'edge_avoidance'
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
    print("=" * 60)
    print("📊 TEST SUMMARY")
    print("=" * 60)
    print(f"✅ Passed: {passed}")
    print(f"❌ Failed: {failed}")
    print(f"📈 Success Rate: {(passed/(passed+failed)*100):.1f}%")
    print(f"⏱️  Average Processing Time: {(total_time/len(test_cases)):.0f}ms")
    print(f"🕒 Total Test Time: {(total_time/1000):.2f}s")
    
    if failed == 0:
        print("\n🎉 ALL TESTS PASSED! 🤖")
    else:
        print(f"\n⚠️  {failed} tests failed. Check the AI logic and sensor configuration.")

if __name__ == "__main__":
    main()
