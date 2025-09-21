#!/usr/bin/env python3
"""
Comprehensive Test Suite for Sumo Robot AI
Tests both base model and fine-tuned model with detailed analysis
"""

import requests
import time
import json
from datetime import datetime

class SumoRobotTester:
    def __init__(self):
        self.base_server = "http://192.168.2.62:5000"
        self.results = []
    
    def test_scenario(self, name, sensor_data, expected_strategy, description):
        """Test a single scenario with detailed analysis"""
        print(f"\n🔍 {name}")
        print(f"📝 {description}")
        print("-" * 60)
        
        # Show sensor readings
        self.print_sensor_analysis(sensor_data)
        
        try:
            start_time = time.time()
            response = requests.post(
                f"{self.base_server}/decision",
                json=sensor_data,
                timeout=10
            )
            end_time = time.time()
            response_time = (end_time - start_time) * 1000
            
            if response.status_code == 200:
                decision = response.json()
                actual_strategy = decision.get('strategy', 'unknown')
                confidence = decision.get('confidence', 0)
                reasoning = decision.get('reasoning', 'No reasoning')
                processing_time = decision.get('processing_time', 0)
                
                # Check if correct
                correct = actual_strategy == expected_strategy
                
                print(f"🤖 AI DECISION:")
                print(f"   Strategy: {actual_strategy}")
                print(f"   Expected: {expected_strategy}")
                print(f"   Confidence: {confidence:.2f}")
                print(f"   Reasoning: {reasoning}")
                print(f"   Response Time: {response_time:.0f}ms")
                print(f"   Processing Time: {processing_time:.0f}ms")
                
                if correct:
                    print("✅ CORRECT!")
                else:
                    print("❌ WRONG!")
                
                result = {
                    'name': name,
                    'description': description,
                    'expected': expected_strategy,
                    'actual': actual_strategy,
                    'correct': correct,
                    'confidence': confidence,
                    'reasoning': reasoning,
                    'response_time_ms': response_time,
                    'processing_time_ms': processing_time,
                    'sensor_data': sensor_data
                }
                
                self.results.append(result)
                return result
                
            else:
                print(f"❌ HTTP Error: {response.status_code}")
                return None
                
        except Exception as e:
            print(f"❌ Exception: {e}")
            return None
    
    def print_sensor_analysis(self, sensor_data):
        """Print detailed sensor analysis"""
        print(f"📊 SENSOR READINGS:")
        print(f"   IR Sensors: {sensor_data['ir_sensors']}")
        print(f"   Edge Sensors: {sensor_data['edge_sensors']}")
        print(f"   IMU Gyro Z: {sensor_data['imu']['gyro_z']}")
        print(f"   IMU Accel X: {sensor_data['imu']['accel_x']}")
        
        # Analyze what we expect
        ir_sensors = sensor_data['ir_sensors']
        edge_sensors = sensor_data['edge_sensors']
        gyro_z = sensor_data['imu']['gyro_z']
        accel_x = sensor_data['imu']['accel_x']
        
        print(f"🔍 EXPECTED ANALYSIS:")
        
        # Find max IR reading and position
        max_ir = max(ir_sensors)
        max_ir_index = ir_sensors.index(max_ir)
        ir_positions = ["front_left", "front", "front_right", "left", "right", "back_left", "back", "back_right"]
        
        if max_ir > 0.7:
            print(f"   Opponent: CLOSE ({max_ir:.2f}) at {ir_positions[max_ir_index]}")
        elif max_ir > 0.3:
            print(f"   Opponent: MEDIUM ({max_ir:.2f}) at {ir_positions[max_ir_index]}")
        elif max_ir > 0:
            print(f"   Opponent: FAR ({max_ir:.2f}) at {ir_positions[max_ir_index]}")
        else:
            print(f"   Opponent: NONE")
        
        # Check edges
        edge_detected = any(edge_sensors)
        if edge_detected:
            edge_index = edge_sensors.index(1)
            edge_positions = ["front", "back", "left", "right"]
            print(f"   Edge: DETECTED at {edge_positions[edge_index]}")
        else:
            print(f"   Edge: SAFE")
        
        # Check stability
        if abs(gyro_z) > 100:
            print(f"   Stability: UNSTABLE (spinning: {gyro_z:.1f})")
        else:
            print(f"   Stability: STABLE")
        
        # Check if being pushed
        if accel_x > 0.5:
            print(f"   Being Pushed: YES ({accel_x:.2f})")
        else:
            print(f"   Being Pushed: NO")
    
    def run_all_tests(self):
        """Run comprehensive test suite"""
        print("🤖 COMPREHENSIVE SUMO ROBOT AI TEST SUITE")
        print("=" * 80)
        print(f"🕐 Test started at: {datetime.now().strftime('%Y-%m-%d %H:%M:%S')}")
        print(f"🌐 Server: {self.base_server}")
        
        # Test cases
        test_cases = [
            {
                "name": "Test 1: No Opponent - Search Pattern",
                "description": "Robot should search for opponent when none detected",
                "data": {
                    "ir_sensors": [0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0],
                    "edge_sensors": [0, 0, 0, 0],
                    "imu": {"gyro_x": 0, "gyro_y": 0, "gyro_z": 0, "accel_x": 0, "accel_y": 0, "accel_z": 1, "temp": 25},
                    "timestamp": int(time.time() * 1000),
                    "match_time": 30
                },
                "expected": "search_pattern"
            },
            {
                "name": "Test 2: Close Opponent Front - Aggressive Attack",
                "description": "Robot should attack when opponent is close in front",
                "data": {
                    "ir_sensors": [0.0, 0.85, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0],  # Front detection
                    "edge_sensors": [0, 0, 0, 0],
                    "imu": {"gyro_x": 0, "gyro_y": 0, "gyro_z": 0, "accel_x": 0, "accel_y": 0, "accel_z": 1, "temp": 25},
                    "timestamp": int(time.time() * 1000),
                    "match_time": 45
                },
                "expected": "aggressive_attack"
            },
            {
                "name": "Test 3: Edge Detection Front - Emergency Retreat",
                "description": "Robot should retreat when edge is detected",
                "data": {
                    "ir_sensors": [0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0],
                    "edge_sensors": [1, 0, 0, 0],  # Front edge detected
                    "imu": {"gyro_x": 0, "gyro_y": 0, "gyro_z": 0, "accel_x": 0, "accel_y": 0, "accel_z": 1, "temp": 25},
                    "timestamp": int(time.time() * 1000),
                    "match_time": 60
                },
                "expected": "emergency_retreat"
            },
            {
                "name": "Test 4: Robot Spinning - Stabilize",
                "description": "Robot should stabilize when spinning",
                "data": {
                    "ir_sensors": [0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0],
                    "edge_sensors": [0, 0, 0, 0],
                    "imu": {"gyro_x": 0, "gyro_y": 0, "gyro_z": 150, "accel_x": 0, "accel_y": 0, "accel_z": 1, "temp": 25},  # Spinning
                    "timestamp": int(time.time() * 1000),
                    "match_time": 75
                },
                "expected": "stabilize"
            },
            {
                "name": "Test 5: Stronger Opponent - Being Pushed Back",
                "description": "Robot should use tactical positioning when being pushed back",
                "data": {
                    "ir_sensors": [0.0, 0.85, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0],  # Front opponent
                    "edge_sensors": [0, 0, 0, 0],
                    "imu": {"gyro_x": 0, "gyro_y": 0, "gyro_z": 0, "accel_x": 0.9, "accel_y": 0, "accel_z": 1, "temp": 25},  # Being pushed
                    "timestamp": int(time.time() * 1000),
                    "match_time": 90
                },
                "expected": "tactical_positioning"
            },
            {
                "name": "Test 6: Opponent Behind - Counter Attack",
                "description": "Robot should counter-attack when opponent is behind",
                "data": {
                    "ir_sensors": [0.0, 0.0, 0.0, 0.0, 0.0, 0.75, 0.0, 0.0],  # Back left detection
                    "edge_sensors": [0, 0, 0, 0],
                    "imu": {"gyro_x": 0, "gyro_y": 0, "gyro_z": 0, "accel_x": 0, "accel_y": 0, "accel_z": 1, "temp": 25},
                    "timestamp": int(time.time() * 1000),
                    "match_time": 105
                },
                "expected": "counter_attack"
            },
            {
                "name": "Test 7: Medium Distance Opponent - Tactical Positioning",
                "description": "Robot should use tactical positioning for medium distance opponent",
                "data": {
                    "ir_sensors": [0.0, 0.5, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0],  # Medium distance
                    "edge_sensors": [0, 0, 0, 0],
                    "imu": {"gyro_x": 0, "gyro_y": 0, "gyro_z": 0, "accel_x": 0, "accel_y": 0, "accel_z": 1, "temp": 25},
                    "timestamp": int(time.time() * 1000),
                    "match_time": 120
                },
                "expected": "tactical_positioning"
            },
            {
                "name": "Test 8: Edge Behind + Opponent - Edge Avoidance",
                "description": "Robot should avoid edge when opponent is behind and edge is nearby",
                "data": {
                    "ir_sensors": [0.0, 0.0, 0.0, 0.0, 0.0, 0.6, 0.0, 0.0],  # Opponent behind
                    "edge_sensors": [0, 1, 0, 0],  # Edge behind
                    "imu": {"gyro_x": 0, "gyro_y": 0, "gyro_z": 0, "accel_x": 0, "accel_y": 0, "accel_z": 1, "temp": 25},
                    "timestamp": int(time.time() * 1000),
                    "match_time": 135
                },
                "expected": "edge_avoidance"
            },
            {
                "name": "Test 9: Left Edge Detection - Emergency Retreat",
                "description": "Robot should retreat when left edge is detected",
                "data": {
                    "ir_sensors": [0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0],
                    "edge_sensors": [0, 0, 1, 0],  # Left edge detected
                    "imu": {"gyro_x": 0, "gyro_y": 0, "gyro_z": 0, "accel_x": 0, "accel_y": 0, "accel_z": 1, "temp": 25},
                    "timestamp": int(time.time() * 1000),
                    "match_time": 150
                },
                "expected": "emergency_retreat"
            },
            {
                "name": "Test 10: Shaking Robot + Opponent - Stabilize",
                "description": "Robot should stabilize when shaking even with opponent present",
                "data": {
                    "ir_sensors": [0.0, 0.6, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0],  # Opponent present
                    "edge_sensors": [0, 0, 0, 0],
                    "imu": {"gyro_x": 0, "gyro_y": 0, "gyro_z": 120, "accel_x": 0, "accel_y": 0, "accel_z": 1, "temp": 25},  # Shaking
                    "timestamp": int(time.time() * 1000),
                    "match_time": 165
                },
                "expected": "stabilize"
            }
        ]
        
        # Run all tests
        for i, test_case in enumerate(test_cases, 1):
            self.test_scenario(
                test_case["name"],
                test_case["data"],
                test_case["expected"],
                test_case["description"]
            )
        
        # Print summary
        self.print_summary()
    
    def print_summary(self):
        """Print test summary"""
        print(f"\n{'='*80}")
        print("📊 TEST RESULTS SUMMARY")
        print(f"{'='*80}")
        
        if not self.results:
            print("❌ No test results available")
            return
        
        correct_count = sum(1 for r in self.results if r['correct'])
        total_count = len(self.results)
        accuracy = (correct_count / total_count) * 100
        
        print(f"🎯 Overall Accuracy: {correct_count}/{total_count} ({accuracy:.1f}%)")
        print(f"⏱️  Average Response Time: {sum(r['response_time_ms'] for r in self.results) / total_count:.0f}ms")
        print(f"⚡ Average Processing Time: {sum(r['processing_time_ms'] for r in self.results) / total_count:.0f}ms")
        
        print(f"\n📋 Individual Results:")
        for result in self.results:
            status = "✅" if result['correct'] else "❌"
            print(f"   {status} {result['name']}: {result['actual']} (expected: {result['expected']})")
        
        print(f"\n💡 Recommendations:")
        if accuracy >= 90:
            print("🎉 EXCELLENT! The AI is performing very well!")
        elif accuracy >= 70:
            print("👍 GOOD! The AI is working well with minor issues.")
        elif accuracy >= 50:
            print("⚠️  FAIR! The AI needs improvement in several areas.")
        else:
            print("❌ POOR! The AI needs significant improvement.")
        
        # Identify specific issues
        failed_tests = [r for r in self.results if not r['correct']]
        if failed_tests:
            print(f"\n🔍 Failed Tests Analysis:")
            for test in failed_tests:
                print(f"   - {test['name']}: Got '{test['actual']}' instead of '{test['expected']}'")

def main():
    """Run comprehensive test suite"""
    tester = SumoRobotTester()
    tester.run_all_tests()

if __name__ == "__main__":
    main()
