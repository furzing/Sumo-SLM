#!/usr/bin/env python3
"""
Comprehensive Test Suite for 5 IR Sensor Layout
Tests smart directional attacks, edge cases, and complex scenarios
"""

import requests
import time
import json
from datetime import datetime

def print_sensor_analysis(sensor_data, analysis=None):
    """Print detailed sensor analysis for verification"""
    print(f"   📊 SENSOR READINGS:")
    print(f"      IR Sensors: {sensor_data['ir_sensors']}")
    print(f"      Edge Sensors: {sensor_data['edge_sensors']}")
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
        ir_max = max(sensor_data['ir_sensors'])
        edge_detected = any(sensor_data['edge_sensors'])
        gyro_z = sensor_data['imu']['gyro_z']
        accel_x = sensor_data['imu']['accel_x']

        if edge_detected:
            print(f"      Expected: EMERGENCY_RETREAT (edge detected)")
        elif abs(gyro_z) > 100:
            print(f"      Expected: STABILIZE (robot spinning)")
        elif accel_x > 0.5:
            print(f"      Expected: TACTICAL_POSITIONING (being pushed back)")
        elif ir_max > 0.8:
            print(f"      Expected: AGGRESSIVE_ATTACK (close opponent)")
        elif ir_max > 0.3:
            print(f"      Expected: TACTICAL_POSITIONING (opponent detected)")
        else:
            print(f"      Expected: SEARCH_PATTERN (no opponent)")

def test_ai_decision(server_url, test_data):
    """Test AI decision making with sensor data"""
    try:
        start_time = time.time()
        response = requests.post(f"{server_url}/decision", json=test_data, timeout=5)
        processing_time = int((time.time() - start_time) * 1000)
        
        if response.status_code == 200:
            result = response.json()
            return result, processing_time, None
        else:
            return None, processing_time, f"HTTP {response.status_code}: {response.text}"
    except requests.exceptions.RequestException as e:
        return None, 0, str(e)

def main():
    """Run comprehensive test suite"""
    server_url = "http://192.168.4.248:5000"
    
    print("🤖 ADVANCED SUMO ROBOT AI - COMPREHENSIVE 5 IR SENSOR TEST SUITE")
    print("=" * 70)
    print(f"Server: {server_url}")
    print(f"Time: {datetime.now().strftime('%Y-%m-%d %H:%M:%S')}")
    print()
    
    # Comprehensive test cases for 5 IR sensor layout
    test_cases = [
        # === SMART DIRECTIONAL ATTACKS ===
        {
            'name': 'Test 1: Smart Attack - Front Center Both Sensors',
            'description': 'Both front center sensors detect opponent - should attack straight',
            'data': {
                'ir_sensors': [0.45, 0.42, 0.01, 0.03, 0.02],  # Both front center
                'edge_sensors': [0, 0, 0, 0],  # No edge
                'imu': {'gyro_z': 5.2, 'accel_x': 0.02, 'accel_y': 0.01},
                'match_time': 2.1
            },
            'expected': 'aggressive_attack'
        },
        
        {
            'name': 'Test 2: Smart Attack - Front Center Left Only',
            'description': 'Left front center sensor detects opponent - should attack with slight right turn',
            'data': {
                'ir_sensors': [0.38, 0.15, 0.01, 0.03, 0.02],  # Front center left only
                'edge_sensors': [0, 0, 0, 0],  # No edge
                'imu': {'gyro_z': 8.5, 'accel_x': 0.02, 'accel_y': 0.01},
                'match_time': 4.3
            },
            'expected': 'aggressive_attack'
        },
        
        {
            'name': 'Test 3: Smart Attack - Front Center Right Only',
            'description': 'Right front center sensor detects opponent - should attack with slight left turn',
            'data': {
                'ir_sensors': [0.15, 0.38, 0.01, 0.03, 0.02],  # Front center right only
                'edge_sensors': [0, 0, 0, 0],  # No edge
                'imu': {'gyro_z': 6.2, 'accel_x': 0.02, 'accel_y': 0.01},
                'match_time': 6.7
            },
            'expected': 'aggressive_attack'
        },
        
        {
            'name': 'Test 4: Smart Attack - Left Side',
            'description': 'Opponent on left side - should attack with sharp right turn',
            'data': {
                'ir_sensors': [0.02, 0.01, 0.35, 0.03, 0.02],  # Left side
                'edge_sensors': [0, 0, 0, 0],  # No edge
                'imu': {'gyro_z': 12.3, 'accel_x': 0.02, 'accel_y': 0.01},
                'match_time': 8.9
            },
            'expected': 'aggressive_attack'
        },
        
        {
            'name': 'Test 5: Smart Attack - Right Side',
            'description': 'Opponent on right side - should attack with sharp left turn',
            'data': {
                'ir_sensors': [0.02, 0.01, 0.03, 0.35, 0.02],  # Right side
                'edge_sensors': [0, 0, 0, 0],  # No edge
                'imu': {'gyro_z': 9.8, 'accel_x': 0.02, 'accel_y': 0.01},
                'match_time': 11.2
            },
            'expected': 'aggressive_attack'
        },
        
        # === COUNTER ATTACKS ===
        {
            'name': 'Test 6: Counter Attack - Behind',
            'description': 'Opponent detected behind - should do sharp counter attack',
            'data': {
                'ir_sensors': [0.02, 0.01, 0.03, 0.02, 0.38],  # Back center
                'edge_sensors': [0, 0, 0, 0],  # No edge
                'imu': {'gyro_z': 7.4, 'accel_x': 0.02, 'accel_y': 0.01},
                'match_time': 13.5
            },
            'expected': 'counter_attack'
        },
        
        # === EDGE DETECTION ===
        {
            'name': 'Test 7: Edge Detection - Front',
            'description': 'Front edge detected - should emergency retreat',
            'data': {
                'ir_sensors': [0.02, 0.01, 0.03, 0.02, 0.01],  # No opponent
                'edge_sensors': [1, 0, 0, 0],  # Front edge
                'imu': {'gyro_z': 4.1, 'accel_x': 0.02, 'accel_y': 0.01},
                'match_time': 15.8
            },
            'expected': 'emergency_retreat'
        },
        
        {
            'name': 'Test 8: Edge Detection - Left',
            'description': 'Left edge detected - should emergency retreat with right turn',
            'data': {
                'ir_sensors': [0.02, 0.01, 0.03, 0.02, 0.01],  # No opponent
                'edge_sensors': [0, 0, 1, 0],  # Left edge
                'imu': {'gyro_z': 6.7, 'accel_x': 0.02, 'accel_y': 0.01},
                'match_time': 18.1
            },
            'expected': 'emergency_retreat'
        },
        
        {
            'name': 'Test 9: Edge Detection - Right',
            'description': 'Right edge detected - should emergency retreat with left turn',
            'data': {
                'ir_sensors': [0.02, 0.01, 0.03, 0.02, 0.01],  # No opponent
                'edge_sensors': [0, 0, 0, 1],  # Right edge
                'imu': {'gyro_z': 5.3, 'accel_x': 0.02, 'accel_y': 0.01},
                'match_time': 20.4
            },
            'expected': 'emergency_retreat'
        },
        
        {
            'name': 'Test 10: Edge Detection - Back',
            'description': 'Back edge detected - should emergency retreat forward',
            'data': {
                'ir_sensors': [0.02, 0.01, 0.03, 0.02, 0.01],  # No opponent
                'edge_sensors': [0, 1, 0, 0],  # Back edge
                'imu': {'gyro_z': 7.8, 'accel_x': 0.02, 'accel_y': 0.01},
                'match_time': 22.7
            },
            'expected': 'emergency_retreat'
        },
        
        # === BEING PUSHED SCENARIOS ===
        {
            'name': 'Test 11: Being Pushed - Front',
            'description': 'Being pushed by stronger opponent from front - should use smart positioning',
            'data': {
                'ir_sensors': [0.45, 0.42, 0.01, 0.03, 0.02],  # Opponent front
                'edge_sensors': [0, 0, 0, 0],  # No edge
                'imu': {'gyro_z': 8.9, 'accel_x': 0.75, 'accel_y': 0.05},  # Being pushed back
                'match_time': 24.1
            },
            'expected': 'tactical_positioning'
        },
        
        {
            'name': 'Test 12: Being Pushed - Left',
            'description': 'Being pushed by stronger opponent from left - should turn right',
            'data': {
                'ir_sensors': [0.02, 0.01, 0.35, 0.03, 0.02],  # Opponent left
                'edge_sensors': [0, 0, 0, 0],  # No edge
                'imu': {'gyro_z': 11.2, 'accel_x': 0.65, 'accel_y': 0.03},  # Being pushed back
                'match_time': 26.4
            },
            'expected': 'tactical_positioning'
        },
        
        {
            'name': 'Test 13: Being Pushed - Right',
            'description': 'Being pushed by stronger opponent from right - should turn left',
            'data': {
                'ir_sensors': [0.02, 0.01, 0.03, 0.35, 0.02],  # Opponent right
                'edge_sensors': [0, 0, 0, 0],  # No edge
                'imu': {'gyro_z': 9.6, 'accel_x': 0.58, 'accel_y': 0.04},  # Being pushed back
                'match_time': 28.7
            },
            'expected': 'tactical_positioning'
        },
        
        # === EDGE DANGER SCENARIOS ===
        {
            'name': 'Test 14: Edge Danger - Opponent Behind + Left Edge',
            'description': 'Opponent behind with left edge - should do sharp edge avoidance',
            'data': {
                'ir_sensors': [0.02, 0.01, 0.03, 0.02, 0.35],  # Opponent behind
                'edge_sensors': [0, 0, 1, 0],  # Left edge
                'imu': {'gyro_z': 6.2, 'accel_x': 0.15, 'accel_y': 0.02},
                'match_time': 31.0
            },
            'expected': 'edge_avoidance'
        },
        
        {
            'name': 'Test 15: Edge Danger - Opponent Behind + Right Edge',
            'description': 'Opponent behind with right edge - should do sharp edge avoidance',
            'data': {
                'ir_sensors': [0.02, 0.01, 0.03, 0.02, 0.35],  # Opponent behind
                'edge_sensors': [0, 0, 0, 1],  # Right edge
                'imu': {'gyro_z': 7.8, 'accel_x': 0.18, 'accel_y': 0.03},
                'match_time': 33.3
            },
            'expected': 'edge_avoidance'
        },
        
        # === ROBOT STABILITY ===
        {
            'name': 'Test 16: Robot Spinning',
            'description': 'Robot spinning out of control - should stabilize first',
            'data': {
                'ir_sensors': [0.02, 0.01, 0.03, 0.02, 0.01],  # No opponent
                'edge_sensors': [0, 0, 0, 0],  # No edge
                'imu': {'gyro_z': 150.5, 'accel_x': 0.02, 'accel_y': 0.01},  # Spinning
                'match_time': 35.6
            },
            'expected': 'stabilize'
        },
        
        {
            'name': 'Test 17: Robot Shaking',
            'description': 'Robot shaking - should stabilize',
            'data': {
                'ir_sensors': [0.02, 0.01, 0.03, 0.02, 0.01],  # No opponent
                'edge_sensors': [0, 0, 0, 0],  # No edge
                'imu': {'gyro_z': 75.3, 'accel_x': 0.02, 'accel_y': 0.01},  # Shaking
                'match_time': 37.9
            },
            'expected': 'stabilize'
        },
        
        # === COMPLEX SCENARIOS ===
        {
            'name': 'Test 18: Complex - Opponent Front + Being Pushed',
            'description': 'Opponent in front but being pushed back - should use smart positioning',
            'data': {
                'ir_sensors': [0.42, 0.38, 0.01, 0.03, 0.02],  # Opponent front
                'edge_sensors': [0, 0, 0, 0],  # No edge
                'imu': {'gyro_z': 10.5, 'accel_x': 0.82, 'accel_y': 0.06},  # Being pushed back
                'match_time': 40.2
            },
            'expected': 'tactical_positioning'
        },
        
        {
            'name': 'Test 19: Complex - Opponent Left + Right Edge',
            'description': 'Opponent on left with right edge - should turn left to avoid edge',
            'data': {
                'ir_sensors': [0.02, 0.01, 0.35, 0.03, 0.02],  # Opponent left
                'edge_sensors': [0, 0, 0, 1],  # Right edge
                'imu': {'gyro_z': 8.7, 'accel_x': 0.02, 'accel_y': 0.01},
                'match_time': 42.5
            },
            'expected': 'emergency_retreat'
        },
        
        {
            'name': 'Test 20: Complex - Opponent Right + Left Edge',
            'description': 'Opponent on right with left edge - should turn right to avoid edge',
            'data': {
                'ir_sensors': [0.02, 0.01, 0.03, 0.35, 0.02],  # Opponent right
                'edge_sensors': [0, 0, 1, 0],  # Left edge
                'imu': {'gyro_z': 9.1, 'accel_x': 0.02, 'accel_y': 0.01},
                'match_time': 44.8
            },
            'expected': 'emergency_retreat'
        },
        
        # === SEARCH PATTERN ===
        {
            'name': 'Test 21: No Opponent - Search Pattern',
            'description': 'No opponent detected - should search for opponent',
            'data': {
                'ir_sensors': [0.02, 0.01, 0.03, 0.02, 0.01],  # No opponent
                'edge_sensors': [0, 0, 0, 0],  # No edge
                'imu': {'gyro_z': 5.4, 'accel_x': 0.02, 'accel_y': 0.01},
                'match_time': 47.1
            },
            'expected': 'search_pattern'
        },
        
        # === ULTIMATE CHALLENGE ===
        {
            'name': 'Test 22: Ultimate Challenge - Opponent Behind + Front Edge + Being Pushed',
            'description': 'Most complex scenario - opponent behind, front edge, being pushed',
            'data': {
                'ir_sensors': [0.02, 0.01, 0.03, 0.02, 0.35],  # Opponent behind
                'edge_sensors': [1, 0, 0, 0],  # Front edge
                'imu': {'gyro_z': 12.8, 'accel_x': 0.95, 'accel_y': 0.08},  # Being pushed back
                'match_time': 49.4
            },
            'expected': 'edge_avoidance'
        }
    ]
    
    # Run tests
    passed = 0
    failed = 0
    total_time = 0
    
    for i, test in enumerate(test_cases, 1):
        print(f"🧪 {test['name']}")
        print(f"   📝 {test['description']}")
        
        # Print sensor analysis
        print_sensor_analysis(test['data'])
        
        # Test AI decision
        result, processing_time, error = test_ai_decision(server_url, test['data'])
        total_time += processing_time
        
        if error:
            print(f"   ❌ ERROR: {error}")
            failed += 1
        else:
            strategy = result.get('strategy', 'unknown')
            confidence = result.get('confidence', 0)
            reasoning = result.get('reasoning', 'No reasoning provided')
            
            print(f"   🤖 AI DECISION: {strategy} (confidence: {confidence:.2f})")
            print(f"   💭 REASONING: {reasoning}")
            
            if strategy == test['expected']:
                print(f"   ✅ PASSED ({processing_time}ms)")
                passed += 1
            else:
                print(f"   ❌ FAILED - Expected: {test['expected']}, Got: {strategy} ({processing_time}ms)")
                failed += 1
        
        print()
    
    # Summary
    print("=" * 70)
    print("📊 COMPREHENSIVE TEST RESULTS SUMMARY")
    print("=" * 70)
    print(f"✅ Passed: {passed}")
    print(f"❌ Failed: {failed}")
    print(f"📈 Success Rate: {(passed/(passed+failed)*100):.1f}%")
    print(f"⏱️  Total Processing Time: {total_time}ms")
    print(f"⚡ Average Response Time: {total_time/len(test_cases):.1f}ms")
    
    if failed > 0:
        print(f"\n🔍 FAILED TESTS ANALYSIS:")
        print("   - Check sensor analysis logic")
        print("   - Verify decision prioritization")
        print("   - Review edge case handling")
        print("   - Test smart directional attacks")
    
    print(f"\n💡 RECOMMENDATIONS:")
    print("   - Test with real hardware")
    print("   - Calibrate sensor thresholds")
    print("   - Fine-tune motor speeds")
    print("   - Test edge avoidance scenarios")
    print("   - Verify smart attack directions")

if __name__ == "__main__":
    main()



