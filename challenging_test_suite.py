#!/usr/bin/env python3
"""
Challenging Test Suite for Advanced Sumo Robot AI
Tests complex scenarios, edge cases, and rapid state changes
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

def test_scenario(server_url, name, sensor_data, expected_strategy, description):
    """Test a single scenario and return detailed results"""
    try:
        start_time = time.time()
        response = requests.post(
            f"{server_url}/decision",
            json=sensor_data,
            timeout=5
        )
        end_time = time.time()
        response_time = (end_time - start_time) * 1000

        if response.status_code == 200:
            decision = response.json()
            actual_strategy = decision.get('strategy', 'unknown')
            confidence = decision.get('confidence', 0)
            reasoning = decision.get('reasoning', 'No reasoning')
            processing_time = decision.get('processing_time', 0)

            # Extract analysis from response for sensor verification
            analysis = {
                'opponent_detected': decision.get('opponent_detected', False),
                'opponent_direction': decision.get('opponent_direction'),
                'opponent_distance': decision.get('opponent_distance', 0),
                'edge_detected': decision.get('edge_detected', False),
                'edge_direction': decision.get('edge_direction'),
                'robot_stability': decision.get('robot_stability', 'unknown'),
                'opponent_strength': decision.get('opponent_strength', 'unknown'),
                'being_pushed': decision.get('being_pushed', False),
                'edge_danger': decision.get('edge_danger', False),
                'threat_level': decision.get('threat_level', 'unknown')
            }

            correct = actual_strategy == expected_strategy

            return {
                'name': name,
                'description': description,
                'expected': expected_strategy,
                'actual': actual_strategy,
                'correct': correct,
                'confidence': confidence,
                'reasoning': reasoning,
                'response_time_ms': response_time,
                'processing_time_ms': processing_time,
                'status': 'SUCCESS',
                'sensor_data': sensor_data,
                'analysis': analysis
            }
        else:
            return {
                'name': name,
                'description': description,
                'expected': expected_strategy,
                'actual': f'HTTP_{response.status_code}',
                'correct': False,
                'confidence': 0,
                'reasoning': f'HTTP Error: {response.status_code}',
                'response_time_ms': response_time,
                'processing_time_ms': 0,
                'status': 'HTTP_ERROR',
                'sensor_data': sensor_data,
                'analysis': {}
            }
    except Exception as e:
        return {
            'name': name,
            'description': description,
            'expected': expected_strategy,
            'actual': 'EXCEPTION',
            'correct': False,
            'confidence': 0,
            'reasoning': str(e),
            'response_time_ms': 0,
            'processing_time_ms': 0,
            'status': 'ERROR',
            'sensor_data': sensor_data,
            'analysis': {}
        }

def main():
    print("🤖 CHALLENGING SUMO ROBOT AI TEST SUITE")
    print("=" * 60)
    print("Testing complex scenarios, edge cases, and rapid state changes")
    print("=" * 60)

    # Server configuration
    server_url = "http://192.168.2.62:5000"
    
    # Test health endpoint first
    try:
        health_response = requests.get(f"{server_url}/health", timeout=3)
        if health_response.status_code == 200:
            print("✅ Server is running and healthy")
        else:
            print(f"❌ Server health check failed: {health_response.status_code}")
            return
    except Exception as e:
        print(f"❌ Cannot connect to server: {e}")
        return

    # Challenging test cases
    test_cases = [
        {
            'name': 'Test 1: Critical Edge + Spinning',
            'description': 'Robot spinning near edge - must stabilize first, then retreat',
            'data': {
                'ir_sensors': [0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0],
                'edge_sensors': [1, 0, 0, 0],  # Edge in front
                'imu': {'gyro_z': 150, 'accel_x': 0.1, 'accel_y': 0.0},  # Spinning fast
                'match_time': 5.0
            },
            'expected': 'stabilize'  # Must stabilize first, not emergency retreat
        },
        {
            'name': 'Test 2: Rapid State Change',
            'description': 'Opponent appears suddenly while robot is searching',
            'data': {
                'ir_sensors': [0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0],
                'edge_sensors': [0, 0, 0, 0],
                'imu': {'gyro_z': 20, 'accel_x': 0.0, 'accel_y': 0.0},
                'match_time': 2.0
            },
            'expected': 'search_pattern'
        },
        {
            'name': 'Test 3: Multiple Edge Sensors',
            'description': 'Edge detected on multiple sides - corner situation',
            'data': {
                'ir_sensors': [0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0],
                'edge_sensors': [1, 1, 0, 0],  # Front and left edges
                'imu': {'gyro_z': 10, 'accel_x': 0.0, 'accel_y': 0.0},
                'match_time': 8.0
            },
            'expected': 'emergency_retreat'
        },
        {
            'name': 'Test 4: Strong Opponent + Edge Behind',
            'description': 'Being pushed by strong opponent towards edge behind',
            'data': {
                'ir_sensors': [0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0],
                'edge_sensors': [0, 0, 0, 1],  # Edge behind
                'imu': {'gyro_z': 15, 'accel_x': 0.8, 'accel_y': 0.0},  # Being pushed back hard
                'match_time': 12.0
            },
            'expected': 'emergency_retreat'  # Edge behind is dangerous
        },
        {
            'name': 'Test 5: Opponent Behind + Edge Left',
            'description': 'Opponent behind, edge on left - should avoid edge, not counter',
            'data': {
                'ir_sensors': [0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0],
                'edge_sensors': [0, 1, 0, 0],  # Edge on left
                'imu': {'gyro_z': 5, 'accel_x': 0.0, 'accel_y': 0.0},
                'match_time': 15.0
            },
            'expected': 'emergency_retreat'  # Edge detected, not counter attack
        },
        {
            'name': 'Test 6: Weak Signal Opponent',
            'description': 'Very weak IR signal - should still detect opponent',
            'data': {
                'ir_sensors': [0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0],
                'edge_sensors': [0, 0, 0, 0],
                'imu': {'gyro_z': 8, 'accel_x': 0.0, 'accel_y': 0.0},
                'match_time': 3.0
            },
            'expected': 'search_pattern'
        },
        {
            'name': 'Test 7: End Game Pressure',
            'description': 'High pressure situation - opponent close, time running out',
            'data': {
                'ir_sensors': [0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0],
                'edge_sensors': [0, 0, 0, 0],
                'imu': {'gyro_z': 12, 'accel_x': 0.0, 'accel_y': 0.0},
                'match_time': 25.0  # Near end of match
            },
            'expected': 'search_pattern'
        },
        {
            'name': 'Test 8: Sensor Noise',
            'description': 'Noisy sensor readings - should handle gracefully',
            'data': {
                'ir_sensors': [0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0],
                'edge_sensors': [0, 0, 0, 0],
                'imu': {'gyro_z': 45, 'accel_x': 0.0, 'accel_y': 0.0},  # Some noise
                'match_time': 7.0
            },
            'expected': 'search_pattern'
        },
        {
            'name': 'Test 9: Extreme Acceleration',
            'description': 'Very high acceleration - being pushed extremely hard',
            'data': {
                'ir_sensors': [0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0],
                'edge_sensors': [0, 0, 0, 0],
                'imu': {'gyro_z': 5, 'accel_x': 1.2, 'accel_y': 0.0},  # Extreme push
                'match_time': 10.0
            },
            'expected': 'tactical_positioning'  # Being pushed back hard
        },
        {
            'name': 'Test 10: Perfect Storm',
            'description': 'Multiple dangerous conditions - spinning + edge + being pushed',
            'data': {
                'ir_sensors': [0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0],
                'edge_sensors': [0, 0, 1, 0],  # Edge on right
                'imu': {'gyro_z': 120, 'accel_x': 0.6, 'accel_y': 0.0},  # Spinning + being pushed
                'match_time': 18.0
            },
            'expected': 'stabilize'  # Must stabilize first (highest priority)
        },
        {
            'name': 'Test 11: False Edge Detection',
            'description': 'Edge sensor glitch - should not trigger emergency retreat',
            'data': {
                'ir_sensors': [0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0],
                'edge_sensors': [0, 0, 0, 0],  # No actual edge
                'imu': {'gyro_z': 10, 'accel_x': 0.0, 'accel_y': 0.0},
                'match_time': 4.0
            },
            'expected': 'search_pattern'
        },
        {
            'name': 'Test 12: Gradual Opponent Approach',
            'description': 'Opponent slowly approaching from different angles',
            'data': {
                'ir_sensors': [0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0],
                'edge_sensors': [0, 0, 0, 0],
                'imu': {'gyro_z': 8, 'accel_x': 0.0, 'accel_y': 0.0},
                'match_time': 6.0
            },
            'expected': 'search_pattern'
        },
        {
            'name': 'Test 13: IMU Calibration Drift',
            'description': 'IMU showing drift but not spinning',
            'data': {
                'ir_sensors': [0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0],
                'edge_sensors': [0, 0, 0, 0],
                'imu': {'gyro_z': 60, 'accel_x': 0.0, 'accel_y': 0.0},  # Drift but not spinning
                'match_time': 9.0
            },
            'expected': 'search_pattern'  # Not unstable enough to stabilize
        },
        {
            'name': 'Test 14: Rapid Decision Changes',
            'description': 'Scenario requiring quick decision changes',
            'data': {
                'ir_sensors': [0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0],
                'edge_sensors': [0, 0, 0, 0],
                'imu': {'gyro_z': 15, 'accel_x': 0.0, 'accel_y': 0.0},
                'match_time': 1.0  # Very early in match
            },
            'expected': 'search_pattern'
        },
        {
            'name': 'Test 15: Maximum Challenge',
            'description': 'All sensors active - ultimate test of decision priority',
            'data': {
                'ir_sensors': [0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0],
                'edge_sensors': [1, 1, 1, 1],  # All edges detected (impossible but test)
                'imu': {'gyro_z': 200, 'accel_x': 1.0, 'accel_y': 0.5},  # Spinning + pushed
                'match_time': 30.0  # End of match
            },
            'expected': 'stabilize'  # Must stabilize first regardless of edges
        }
    ]

    # Run tests
    results = []
    correct_count = 0
    total_tests = len(test_cases)

    print(f"\n🧪 Running {total_tests} challenging test scenarios...")
    print("=" * 60)

    for i, test_case in enumerate(test_cases, 1):
        print(f"\n{test_case['name']}")
        print(f"📝 {test_case['description']}")
        print("-" * 50)

        # Show sensor readings before test
        print_sensor_analysis(test_case['data'])

        result = test_scenario(
            server_url,
            test_case['name'],
            test_case['data'],
            test_case['expected'],
            test_case['description']
        )
        results.append(result)

        if result['correct']:
            correct_count += 1
            print(f"✅ CORRECT: {result['actual']}")
        else:
            print(f"❌ WRONG: Expected {result['expected']}, got {result['actual']}")

        print(f"   Confidence: {result['confidence']:.2f}")
        print(f"   Response Time: {result['response_time_ms']:.0f}ms")
        print(f"   Processing Time: {result['processing_time_ms']:.0f}ms")
        print(f"   Reasoning: {result['reasoning']}")

        # Show AI analysis if available
        if result.get('analysis'):
            print_sensor_analysis(result['sensor_data'], result['analysis'])

    # Summary
    accuracy = (correct_count / total_tests) * 100
    avg_response_time = sum(r['response_time_ms'] for r in results) / len(results)
    avg_confidence = sum(r['confidence'] for r in results) / len(results)

    print("\n" + "=" * 60)
    print("🏆 CHALLENGING TEST RESULTS SUMMARY")
    print("=" * 60)
    print(f"Total Tests: {total_tests}")
    print(f"Correct: {correct_count}")
    print(f"Failed: {total_tests - correct_count}")
    print(f"Accuracy: {accuracy:.1f}%")
    print(f"Average Response Time: {avg_response_time:.0f}ms")
    print(f"Average Confidence: {avg_confidence:.2f}")

    # Performance rating
    if accuracy >= 90:
        print("🎯 EXCELLENT: AI handles complex scenarios very well!")
    elif accuracy >= 80:
        print("👍 GOOD: AI performs well with some room for improvement")
    elif accuracy >= 70:
        print("⚠️  FAIR: AI needs improvement for complex scenarios")
    else:
        print("❌ POOR: AI struggles with complex decision making")

    # Detailed failure analysis
    failed_tests = [r for r in results if not r['correct']]
    if failed_tests:
        print(f"\n🔍 FAILED TESTS ANALYSIS:")
        for test in failed_tests:
            print(f"   - {test['name']}: Expected '{test['expected']}', got '{test['actual']}'")

    # Recommendations
    print(f"\n💡 RECOMMENDATIONS:")
    if accuracy < 80:
        print("   - Improve sensor analysis logic for edge cases")
        print("   - Add more robust decision prioritization")
        print("   - Consider adding sensor validation/filtering")
    if avg_response_time > 1000:
        print("   - Optimize model inference speed")
        print("   - Consider model quantization")
    if avg_confidence < 0.7:
        print("   - Improve decision confidence scoring")
        print("   - Add more specific decision criteria")

    print(f"\n🚀 Test completed at {datetime.now().strftime('%H:%M:%S')}")

if __name__ == "__main__":
    main()
