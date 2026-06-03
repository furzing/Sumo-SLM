#!/usr/bin/env python3
"""
Create Expert Sumo Robot Dataset for TinyLama 15M Fine-tuning
Focused on sensor readings and strategic decisions
"""

import json
import random
import math

def create_expert_dataset():
    """Create focused dataset for TinyLama 15M fine-tuning"""
    
    # TinyLama 15M can handle ~1000-2000 high-quality examples
    # Focus on core scenarios with clear patterns
    
    dataset = []
    
    # === CORE SCENARIOS (High Priority) ===
    
    # 1. Opponent Detection Scenarios (300 examples)
    opponent_scenarios = create_opponent_scenarios()
    dataset.extend(opponent_scenarios)
    
    # 2. Edge Detection Scenarios (200 examples) 
    edge_scenarios = create_edge_scenarios()
    dataset.extend(edge_scenarios)
    
    # 3. Being Pushed Scenarios (150 examples)
    pushed_scenarios = create_pushed_scenarios()
    dataset.extend(pushed_scenarios)
    
    # 4. Tactical Positioning (150 examples)
    tactical_scenarios = create_tactical_scenarios()
    dataset.extend(tactical_scenarios)
    
    # 5. Emergency Situations (100 examples)
    emergency_scenarios = create_emergency_scenarios()
    dataset.extend(emergency_scenarios)
    
    # 6. Search Patterns (100 examples)
    search_scenarios = create_search_scenarios()
    dataset.extend(search_scenarios)
    
    print(f"📊 Created {len(dataset)} expert examples for TinyLama 15M")
    return dataset

def create_opponent_scenarios():
    """Create opponent detection scenarios"""
    scenarios = []
    
    # Front opponent scenarios
    for _ in range(50):
        ir_sensors = [1.0, 0.0, 0.0, 0.0, 0.0]  # Front only
        edge_sensors = [0.1, 0.2, 0.1, 0.2]  # Safe
        imu = {"gyro_z": random.uniform(-10, 10), "accel_x": random.uniform(-0.3, 0.3), "accel_y": random.uniform(-0.2, 0.2)}
        
        scenarios.append({
            "input": f"IR: {ir_sensors}, Edge: {edge_sensors}, IMU: {imu}",
            "output": "AGGRESSIVE_ATTACK - Opponent directly in front, attack forward with full power",
            "reasoning": "Front opponent detected, stable robot, no edge danger - optimal attack opportunity"
        })
    
    # Left opponent scenarios
    for _ in range(50):
        ir_sensors = [0.0, 1.0, 0.0, 0.0, 0.0]  # Left only
        edge_sensors = [0.1, 0.2, 0.1, 0.2]  # Safe
        imu = {"gyro_z": random.uniform(-10, 10), "accel_x": random.uniform(-0.3, 0.3), "accel_y": random.uniform(-0.2, 0.2)}
        
        scenarios.append({
            "input": f"IR: {ir_sensors}, Edge: {edge_sensors}, IMU: {imu}",
            "output": "TACTICAL_POSITIONING - Opponent on left, turn right to face and attack",
            "reasoning": "Left opponent detected, need to turn right to face them directly"
        })
    
    # Right opponent scenarios
    for _ in range(50):
        ir_sensors = [0.0, 0.0, 1.0, 0.0, 0.0]  # Right only
        edge_sensors = [0.1, 0.2, 0.1, 0.2]  # Safe
        imu = {"gyro_z": random.uniform(-10, 10), "accel_x": random.uniform(-0.3, 0.3), "accel_y": random.uniform(-0.2, 0.2)}
        
        scenarios.append({
            "input": f"IR: {ir_sensors}, Edge: {edge_sensors}, IMU: {imu}",
            "output": "TACTICAL_POSITIONING - Opponent on right, turn left to face and attack",
            "reasoning": "Right opponent detected, need to turn left to face them directly"
        })
    
    # Back opponent scenarios
    for _ in range(50):
        ir_sensors = [0.0, 0.0, 0.0, 1.0, 0.0]  # Back only
        edge_sensors = [0.1, 0.2, 0.1, 0.2]  # Safe
        imu = {"gyro_z": random.uniform(-10, 10), "accel_x": random.uniform(-0.3, 0.3), "accel_y": random.uniform(-0.2, 0.2)}
        
        scenarios.append({
            "input": f"IR: {ir_sensors}, Edge: {edge_sensors}, IMU: {imu}",
            "output": "COUNTER_ATTACK - Opponent behind, sharp forward attack",
            "reasoning": "Opponent behind detected, need immediate counter attack"
        })
    
    # Front-left opponent scenarios
    for _ in range(50):
        ir_sensors = [0.0, 0.0, 0.0, 0.0, 1.0]  # Front-left only
        edge_sensors = [0.1, 0.2, 0.1, 0.2]  # Safe
        imu = {"gyro_z": random.uniform(-10, 10), "accel_x": random.uniform(-0.3, 0.3), "accel_y": random.uniform(-0.2, 0.2)}
        
        scenarios.append({
            "input": f"IR: {ir_sensors}, Edge: {edge_sensors}, IMU: {imu}",
            "output": "AGGRESSIVE_ATTACK - Opponent front-left, attack with slight right turn",
            "reasoning": "Front-left opponent detected, attack with slight right adjustment"
        })
    
    # Multiple sensors scenarios
    for _ in range(50):
        # Close combat - multiple sensors
        ir_sensors = [1.0, 1.0, 0.0, 0.0, 0.0]  # Front + Left
        edge_sensors = [0.1, 0.2, 0.1, 0.2]  # Safe
        imu = {"gyro_z": random.uniform(-10, 10), "accel_x": random.uniform(-0.3, 0.3), "accel_y": random.uniform(-0.2, 0.2)}
        
        scenarios.append({
            "input": f"IR: {ir_sensors}, Edge: {edge_sensors}, IMU: {imu}",
            "output": "AGGRESSIVE_ATTACK - Close combat, multiple sensors detecting opponent",
            "reasoning": "Multiple sensors detecting opponent, very close combat - full attack"
        })
    
    return scenarios

def create_edge_scenarios():
    """Create edge detection scenarios"""
    scenarios = []
    
    # Front-left corner edge
    for _ in range(50):
        ir_sensors = [0.0, 0.0, 0.0, 0.0, 0.0]  # No opponent
        edge_sensors = [0.9, 0.1, 0.1, 0.1]  # Front-left corner danger
        imu = {"gyro_z": random.uniform(-10, 10), "accel_x": random.uniform(-0.3, 0.3), "accel_y": random.uniform(-0.2, 0.2)}
        
        scenarios.append({
            "input": f"IR: {ir_sensors}, Edge: {edge_sensors}, IMU: {imu}",
            "output": "EMERGENCY_RETREAT - Front-left corner edge detected, backward with right turn",
            "reasoning": "Front-left corner edge detected, immediate retreat with right turn to avoid edge"
        })
    
    # Front-right corner edge
    for _ in range(50):
        ir_sensors = [0.0, 0.0, 0.0, 0.0, 0.0]  # No opponent
        edge_sensors = [0.1, 0.9, 0.1, 0.1]  # Front-right corner danger
        imu = {"gyro_z": random.uniform(-10, 10), "accel_x": random.uniform(-0.3, 0.3), "accel_y": random.uniform(-0.2, 0.2)}
        
        scenarios.append({
            "input": f"IR: {ir_sensors}, Edge: {edge_sensors}, IMU: {imu}",
            "output": "EMERGENCY_RETREAT - Front-right corner edge detected, backward with left turn",
            "reasoning": "Front-right corner edge detected, immediate retreat with left turn to avoid edge"
        })
    
    # Back-left corner edge
    for _ in range(50):
        ir_sensors = [0.0, 0.0, 0.0, 0.0, 0.0]  # No opponent
        edge_sensors = [0.1, 0.1, 0.9, 0.1]  # Back-left corner danger
        imu = {"gyro_z": random.uniform(-10, 10), "accel_x": random.uniform(-0.3, 0.3), "accel_y": random.uniform(-0.2, 0.2)}
        
        scenarios.append({
            "input": f"IR: {ir_sensors}, Edge: {edge_sensors}, IMU: {imu}",
            "output": "EMERGENCY_RETREAT - Back-left corner edge detected, forward with right turn",
            "reasoning": "Back-left corner edge detected, immediate forward movement with right turn to avoid edge"
        })
    
    # Back-right corner edge
    for _ in range(50):
        ir_sensors = [0.0, 0.0, 0.0, 0.0, 0.0]  # No opponent
        edge_sensors = [0.1, 0.1, 0.1, 0.9]  # Back-right corner danger
        imu = {"gyro_z": random.uniform(-10, 10), "accel_x": random.uniform(-0.3, 0.3), "accel_y": random.uniform(-0.2, 0.2)}
        
        scenarios.append({
            "input": f"IR: {ir_sensors}, Edge: {edge_sensors}, IMU: {imu}",
            "output": "EMERGENCY_RETREAT - Back-right corner edge detected, forward with left turn",
            "reasoning": "Back-right corner edge detected, immediate forward movement with left turn to avoid edge"
        })
    
    return scenarios

def create_pushed_scenarios():
    """Create being pushed scenarios"""
    scenarios = []
    
    # Being pushed back with front opponent
    for _ in range(50):
        ir_sensors = [1.0, 0.0, 0.0, 0.0, 0.0]  # Front opponent
        edge_sensors = [0.1, 0.2, 0.1, 0.2]  # Safe
        imu = {"gyro_z": random.uniform(-10, 10), "accel_x": random.uniform(0.6, 1.0), "accel_y": random.uniform(-0.2, 0.2)}  # Being pushed
        
        scenarios.append({
            "input": f"IR: {ir_sensors}, Edge: {edge_sensors}, IMU: {imu}",
            "output": "TACTICAL_POSITIONING - Being pushed by stronger opponent, sharp turn to get behind",
            "reasoning": "Being pushed back by stronger opponent, need to turn away and get behind them"
        })
    
    # Being pushed with left opponent
    for _ in range(50):
        ir_sensors = [0.0, 1.0, 0.0, 0.0, 0.0]  # Left opponent
        edge_sensors = [0.1, 0.2, 0.1, 0.2]  # Safe
        imu = {"gyro_z": random.uniform(-10, 10), "accel_x": random.uniform(0.6, 1.0), "accel_y": random.uniform(-0.2, 0.2)}  # Being pushed
        
        scenarios.append({
            "input": f"IR: {ir_sensors}, Edge: {edge_sensors}, IMU: {imu}",
            "output": "TACTICAL_POSITIONING - Stronger opponent on left pushing, sharp right turn to get behind",
            "reasoning": "Stronger opponent on left pushing, need sharp right turn to get behind them"
        })
    
    # Being pushed with right opponent
    for _ in range(50):
        ir_sensors = [0.0, 0.0, 1.0, 0.0, 0.0]  # Right opponent
        edge_sensors = [0.1, 0.2, 0.1, 0.2]  # Safe
        imu = {"gyro_z": random.uniform(-10, 10), "accel_x": random.uniform(0.6, 1.0), "accel_y": random.uniform(-0.2, 0.2)}  # Being pushed
        
        scenarios.append({
            "input": f"IR: {ir_sensors}, Edge: {edge_sensors}, IMU: {imu}",
            "output": "TACTICAL_POSITIONING - Stronger opponent on right pushing, sharp left turn to get behind",
            "reasoning": "Stronger opponent on right pushing, need sharp left turn to get behind them"
        })
    
    return scenarios

def create_tactical_scenarios():
    """Create tactical positioning scenarios"""
    scenarios = []
    
    # Medium distance opponent scenarios
    for _ in range(75):
        ir_sensors = [1.0, 0.0, 0.0, 0.0, 0.0]  # Front opponent
        edge_sensors = [0.1, 0.2, 0.1, 0.2]  # Safe
        imu = {"gyro_z": random.uniform(-10, 10), "accel_x": random.uniform(-0.3, 0.3), "accel_y": random.uniform(-0.2, 0.2)}
        
        scenarios.append({
            "input": f"IR: {ir_sensors}, Edge: {edge_sensors}, IMU: {imu}",
            "output": "TACTICAL_POSITIONING - Opponent detected, positioning for optimal attack",
            "reasoning": "Opponent detected at medium distance, positioning for optimal attack angle"
        })
    
    # No opponent scenarios
    for _ in range(75):
        ir_sensors = [0.0, 0.0, 0.0, 0.0, 0.0]  # No opponent
        edge_sensors = [0.1, 0.2, 0.1, 0.2]  # Safe
        imu = {"gyro_z": random.uniform(-10, 10), "accel_x": random.uniform(-0.3, 0.3), "accel_y": random.uniform(-0.2, 0.2)}
        
        scenarios.append({
            "input": f"IR: {ir_sensors}, Edge: {edge_sensors}, IMU: {imu}",
            "output": "SEARCH_PATTERN - No opponent detected, searching with left turn",
            "reasoning": "No opponent detected, searching pattern to find opponent"
        })
    
    return scenarios

def create_emergency_scenarios():
    """Create emergency situations"""
    scenarios = []
    
    # Robot spinning scenarios
    for _ in range(50):
        ir_sensors = [0.0, 0.0, 0.0, 0.0, 0.0]  # No opponent
        edge_sensors = [0.1, 0.2, 0.1, 0.2]  # Safe
        imu = {"gyro_z": random.uniform(120, 200), "accel_x": random.uniform(-0.3, 0.3), "accel_y": random.uniform(-0.2, 0.2)}  # Spinning
        
        scenarios.append({
            "input": f"IR: {ir_sensors}, Edge: {edge_sensors}, IMU: {imu}",
            "output": "STABILIZE - Robot spinning, immediate stabilization required",
            "reasoning": "Robot spinning detected, need immediate stabilization before any other action"
        })
    
    # Edge danger with opponent scenarios
    for _ in range(50):
        ir_sensors = [0.0, 0.0, 0.0, 1.0, 0.0]  # Back opponent
        edge_sensors = [0.9, 0.1, 0.1, 0.1]  # Front-left edge danger
        imu = {"gyro_z": random.uniform(-10, 10), "accel_x": random.uniform(-0.3, 0.3), "accel_y": random.uniform(-0.2, 0.2)}
        
        scenarios.append({
            "input": f"IR: {ir_sensors}, Edge: {edge_sensors}, IMU: {imu}",
            "output": "EDGE_AVOIDANCE - Opponent behind with edge danger, sharp avoidance maneuver",
            "reasoning": "Opponent behind with edge danger, need sharp avoidance to prevent elimination"
        })
    
    return scenarios

def create_search_scenarios():
    """Create search pattern scenarios"""
    scenarios = []
    
    for _ in range(100):
        ir_sensors = [0.0, 0.0, 0.0, 0.0, 0.0]  # No opponent
        edge_sensors = [0.1, 0.2, 0.1, 0.2]  # Safe
        imu = {"gyro_z": random.uniform(-10, 10), "accel_x": random.uniform(-0.3, 0.3), "accel_y": random.uniform(-0.2, 0.2)}
        
        # Vary search patterns
        search_patterns = [
            "SEARCH_PATTERN - No opponent, searching with left turn",
            "SEARCH_PATTERN - No opponent, searching with right turn", 
            "SEARCH_PATTERN - No opponent, searching forward",
            "SEARCH_PATTERN - No opponent, searching backward"
        ]
        
        scenarios.append({
            "input": f"IR: {ir_sensors}, Edge: {edge_sensors}, IMU: {imu}",
            "output": random.choice(search_patterns),
            "reasoning": "No opponent detected, searching pattern to locate opponent"
        })
    
    return scenarios

def save_dataset(dataset, filename="sumo_expert_dataset.json"):
    """Save dataset to file"""
    with open(filename, 'w') as f:
        json.dump(dataset, f, indent=2)
    
    print(f"💾 Saved {len(dataset)} examples to {filename}")
    
    # Create training format for TinyLama
    training_data = []
    for example in dataset:
        training_data.append({
            "text": f"<|user|>\n{example['input']}\n<|assistant|>\n{example['output']}\nReasoning: {example['reasoning']}"
        })
    
    with open("sumo_training_data.jsonl", 'w') as f:
        for item in training_data:
            f.write(json.dumps(item) + '\n')
    
    print(f"📝 Created training format: sumo_training_data.jsonl")

if __name__ == "__main__":
    print("🤖 Creating Expert Sumo Robot Dataset for TinyLama 15M")
    print("=" * 60)
    
    dataset = create_expert_dataset()
    save_dataset(dataset)
    
    print("\n✅ Dataset created successfully!")
    print("📊 Perfect size for TinyLama 15M fine-tuning")
    print("🎯 Focused on core sumo robot scenarios")
