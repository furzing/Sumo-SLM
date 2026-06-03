#!/usr/bin/env python3
"""
XMotion Robot Interface for SmolLM Sumo AI
Real-time sensor processing and strategy-based command generation
"""

import json
import time
import threading
from typing import Dict, List, Tuple, Optional
from dataclasses import dataclass
from enum import Enum
import numpy as np

class RobotStrategy(Enum):
    """Robot strategy commands"""
    AGGRESSIVE_ATTACK = "AGGRESSIVE_ATTACK"
    TACTICAL_POSITIONING = "TACTICAL_POSITIONING"
    EMERGENCY_RETREAT = "EMERGENCY_RETREAT"
    COUNTER_ATTACK = "COUNTER_ATTACK"
    EDGE_AVOIDANCE = "EDGE_AVOIDANCE"
    SEARCH_PATTERN = "SEARCH_PATTERN"
    DEFENSIVE_STANCE = "DEFENSIVE_STANCE"

@dataclass
class SensorData:
    """Sensor data structure for XMotion robot"""
    # IR Sensors (4) - Opponent detection
    ir_sensors: List[float]  # [front, left, right, back]
    
    # Edge Sensors (4) - Ring boundary detection
    edge_sensors: List[float]  # [front, left, right, back]
    
    # IMU Data
    gyro_z: float  # Angular velocity around Z-axis
    accel_x: float  # Acceleration in X direction
    accel_y: float  # Acceleration in Y direction
    
    # Match timing
    match_time: float  # Seconds elapsed in match
    
    # Additional sensor data
    battery_level: float = 100.0
    temperature: float = 25.0

@dataclass
class MotorCommand:
    """Motor command structure for XMotion robot"""
    left_motor: int    # -100 to 100
    right_motor: int   # -100 to 100
    duration: float    # Duration in seconds
    strategy: RobotStrategy
    reasoning: str

class XMotionRobotInterface:
    """XMotion Robot Interface for SmolLM Sumo AI"""
    
    def __init__(self):
        self.sensor_data = SensorData(
            ir_sensors=[0.0, 0.0, 0.0, 0.0],
            edge_sensors=[0.0, 0.0, 0.0, 0.0],
            gyro_z=0.0,
            accel_x=0.0,
            accel_y=0.0,
            match_time=0.0
        )
        self.current_strategy = RobotStrategy.SEARCH_PATTERN
        self.last_command = None
        self.running = False
        
        # Strategy thresholds
        self.OPPONENT_THRESHOLD = 0.7
        self.EDGE_DANGER_THRESHOLD = 0.8
        self.IMU_MOVEMENT_THRESHOLD = 5.0
        
    def update_sensors(self, sensor_data: SensorData):
        """Update sensor data from XMotion robot"""
        self.sensor_data = sensor_data
        
    def read_ir_sensors(self) -> List[float]:
        """Read IR sensors from XMotion robot hardware"""
        # This would interface with actual XMotion hardware
        # For simulation, return current sensor data
        return self.sensor_data.ir_sensors
    
    def read_edge_sensors(self) -> List[float]:
        """Read edge sensors from XMotion robot hardware"""
        # This would interface with actual XMotion hardware
        # For simulation, return current sensor data
        return self.sensor_data.edge_sensors
    
    def read_imu(self) -> Tuple[float, float, float]:
        """Read IMU data from XMotion robot hardware"""
        # This would interface with actual XMotion hardware
        # For simulation, return current sensor data
        return (self.sensor_data.gyro_z, self.sensor_data.accel_x, self.sensor_data.accel_y)
    
    def format_sensor_data_for_ai(self) -> str:
        """Format sensor data for SmolLM AI input"""
        ir_data = self.read_ir_sensors()
        edge_data = self.read_edge_sensors()
        gyro_z, accel_x, accel_y = self.read_imu()
        
        sensor_string = (
            f"IR: {ir_data}, "
            f"Edge: {edge_data}, "
            f"IMU: {{'gyro_z': {gyro_z}, 'accel_x': {accel_x}, 'accel_y': {accel_y}}}, "
            f"Time: {self.sensor_data.match_time:.1f}s"
        )
        
        return sensor_string
    
    def generate_motor_command(self, strategy: RobotStrategy, reasoning: str) -> MotorCommand:
        """Generate motor commands based on strategy"""
        
        if strategy == RobotStrategy.AGGRESSIVE_ATTACK:
            # Full power forward with slight adjustments
            left_motor = 100
            right_motor = 95
            duration = 0.5
            
        elif strategy == RobotStrategy.TACTICAL_POSITIONING:
            # Moderate forward with strategic positioning
            left_motor = 70
            right_motor = 65
            duration = 0.8
            
        elif strategy == RobotStrategy.EMERGENCY_RETREAT:
            # Quick backward retreat
            left_motor = -80
            right_motor = -80
            duration = 0.3
            
        elif strategy == RobotStrategy.COUNTER_ATTACK:
            # Defensive to offensive transition
            left_motor = 60
            right_motor = 70
            duration = 0.6
            
        elif strategy == RobotStrategy.EDGE_AVOIDANCE:
            # Move away from edge
            left_motor = -50
            right_motor = -60
            duration = 0.4
            
        elif strategy == RobotStrategy.SEARCH_PATTERN:
            # Search for opponent
            left_motor = 40
            right_motor = -40
            duration = 0.2
            
        elif strategy == RobotStrategy.DEFENSIVE_STANCE:
            # Hold position with slight movement
            left_motor = 20
            right_motor = 20
            duration = 0.1
            
        else:
            # Default: stop
            left_motor = 0
            right_motor = 0
            duration = 0.1
        
        return MotorCommand(
            left_motor=left_motor,
            right_motor=right_motor,
            duration=duration,
            strategy=strategy,
            reasoning=reasoning
        )
    
    def execute_motor_command(self, command: MotorCommand):
        """Execute motor command on XMotion robot"""
        print(f"🤖 Executing: {command.strategy.value}")
        print(f"   Motors: L={command.left_motor}, R={command.right_motor}")
        print(f"   Duration: {command.duration}s")
        print(f"   Reasoning: {command.reasoning}")
        
        # This would interface with actual XMotion motor control
        # For simulation, we just log the command
        self.last_command = command
        
    def get_sensor_summary(self) -> Dict:
        """Get current sensor data summary"""
        return {
            "ir_sensors": self.sensor_data.ir_sensors,
            "edge_sensors": self.sensor_data.edge_sensors,
            "imu": {
                "gyro_z": self.sensor_data.gyro_z,
                "accel_x": self.sensor_data.accel_x,
                "accel_y": self.sensor_data.accel_y
            },
            "match_time": self.sensor_data.match_time,
            "battery_level": self.sensor_data.battery_level,
            "temperature": self.sensor_data.temperature
        }

class XMotionAIController:
    """AI Controller for XMotion Robot using SmolLM"""
    
    def __init__(self, model_path: str = "./smol_sumo_expert_lora"):
        self.robot_interface = XMotionRobotInterface()
        self.model_path = model_path
        self.ai_model = None
        self.tokenizer = None
        self.running = False
        
    def load_ai_model(self):
        """Load the fine-tuned SmolLM model"""
        try:
            from transformers import AutoTokenizer, AutoModelForCausalLM, BitsAndBytesConfig
            from peft import PeftModel
            import torch
            
            print("🔄 Loading SmolLM-135M with LoRA adapters...")
            
            # Load tokenizer
            self.tokenizer = AutoTokenizer.from_pretrained(self.model_path)
            
            # Load base model with 4-bit quantization
            quantization_config = BitsAndBytesConfig(
                load_in_4bit=True,
                bnb_4bit_quant_type="nf4",
                bnb_4bit_compute_dtype=torch.float16,
                bnb_4bit_use_double_quant=True
            )
            
            base_model = AutoModelForCausalLM.from_pretrained(
                "HuggingFaceTB/SmolLM-135M",
                quantization_config=quantization_config,
                device_map="auto"
            )
            
            # Load LoRA adapters
            self.ai_model = PeftModel.from_pretrained(base_model, self.model_path)
            
            print("✅ SmolLM AI model loaded successfully!")
            return True
            
        except Exception as e:
            print(f"❌ Error loading AI model: {e}")
            return False
    
    def get_ai_decision(self, sensor_data: str) -> Tuple[RobotStrategy, str]:
        """Get AI decision based on sensor data"""
        try:
            # Create prompt for AI
            prompt = f"<|user|>\n{sensor_data}\n<|assistant|>\n"
            
            # Tokenize input
            inputs = self.tokenizer(prompt, return_tensors="pt")
            
            # Generate response
            with torch.no_grad():
                outputs = self.ai_model.generate(
                    **inputs,
                    max_length=inputs.input_ids.shape[1] + 50,
                    temperature=0.3,
                    do_sample=True,
                    top_p=0.9,
                    top_k=20,
                    pad_token_id=self.tokenizer.eos_token_id
                )
            
            # Decode response
            response = self.tokenizer.decode(outputs[0], skip_special_tokens=True)
            
            # Extract strategy and reasoning
            strategy, reasoning = self.parse_ai_response(response)
            
            return strategy, reasoning
            
        except Exception as e:
            print(f"❌ Error getting AI decision: {e}")
            return RobotStrategy.SEARCH_PATTERN, "Error in AI processing"
    
    def parse_ai_response(self, response: str) -> Tuple[RobotStrategy, str]:
        """Parse AI response to extract strategy and reasoning"""
        try:
            # Extract strategy from response
            strategy = RobotStrategy.SEARCH_PATTERN
            reasoning = "Default search pattern"
            
            if "AGGRESSIVE_ATTACK" in response:
                strategy = RobotStrategy.AGGRESSIVE_ATTACK
                reasoning = "Opponent detected, executing aggressive attack"
            elif "TACTICAL_POSITIONING" in response:
                strategy = RobotStrategy.TACTICAL_POSITIONING
                reasoning = "Strategic positioning for optimal engagement"
            elif "EMERGENCY_RETREAT" in response:
                strategy = RobotStrategy.EMERGENCY_RETREAT
                reasoning = "Edge danger detected, emergency retreat"
            elif "COUNTER_ATTACK" in response:
                strategy = RobotStrategy.COUNTER_ATTACK
                reasoning = "Defensive to offensive transition"
            elif "EDGE_AVOIDANCE" in response:
                strategy = RobotStrategy.EDGE_AVOIDANCE
                reasoning = "Avoiding ring boundary"
            elif "SEARCH_PATTERN" in response:
                strategy = RobotStrategy.SEARCH_PATTERN
                reasoning = "Searching for opponent"
            elif "DEFENSIVE_STANCE" in response:
                strategy = RobotStrategy.DEFENSIVE_STANCE
                reasoning = "Maintaining defensive position"
            
            return strategy, reasoning
            
        except Exception as e:
            print(f"❌ Error parsing AI response: {e}")
            return RobotStrategy.SEARCH_PATTERN, "Error parsing response"
    
    def run_ai_loop(self):
        """Main AI control loop"""
        print("🤖 Starting XMotion AI Control Loop...")
        self.running = True
        
        while self.running:
            try:
                # Get current sensor data
                sensor_data = self.robot_interface.format_sensor_data_for_ai()
                
                # Get AI decision
                strategy, reasoning = self.get_ai_decision(sensor_data)
                
                # Generate motor command
                command = self.robot_interface.generate_motor_command(strategy, reasoning)
                
                # Execute command
                self.robot_interface.execute_motor_command(command)
                
                # Update robot interface
                self.robot_interface.current_strategy = strategy
                
                # Wait for next cycle
                time.sleep(0.1)  # 10Hz control loop
                
            except KeyboardInterrupt:
                print("🛑 Stopping AI control loop...")
                self.running = False
                break
            except Exception as e:
                print(f"❌ Error in AI loop: {e}")
                time.sleep(0.1)
    
    def stop(self):
        """Stop the AI control loop"""
        self.running = False

def main():
    """Main function for XMotion Robot AI"""
    print("🥋 XMotion Sumo Robot AI Controller")
    print("=" * 50)
    
    # Create AI controller
    controller = XMotionAIController()
    
    # Load AI model
    if not controller.load_ai_model():
        print("❌ Failed to load AI model")
        return
    
    # Start AI control loop
    try:
        controller.run_ai_loop()
    except KeyboardInterrupt:
        print("🛑 Shutting down...")
        controller.stop()

if __name__ == "__main__":
    main()

