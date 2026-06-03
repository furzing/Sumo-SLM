#!/usr/bin/env python3
"""
Advanced Sumo Robot AI Server with TinyLama
Handles 8 IR sensors, 4 edge sensors, 4 motors, and IMU
Implements smart sumo competition strategies
"""

from flask import Flask, request, jsonify
from transformers import AutoTokenizer, AutoModelForCausalLM
import torch
import json
import time
import math
from datetime import datetime
import logging

# Configure logging
logging.basicConfig(level=logging.INFO)
logger = logging.getLogger(__name__)

app = Flask(__name__)

class AdvancedSumoAI:
    def __init__(self, model_name="nickypro/tinyllama-15M"):
        self.model_name = model_name
        self.tokenizer = None
        self.model = None
        self.load_model()
        
        # Sumo competition context
        self.competition_rules = self._load_competition_rules()
        self.sensor_config = self._load_sensor_config()
        self.strategies = self._load_strategies()
        
    def load_model(self):
        """Load TinyLama model for cloud inference"""
        logger.info(f"Loading TinyLama model: {self.model_name}")
        self.tokenizer = AutoTokenizer.from_pretrained(self.model_name)
        self.model = AutoModelForCausalLM.from_pretrained(self.model_name)
        
        if self.tokenizer.pad_token is None:
            self.tokenizer.pad_token = self.tokenizer.eos_token
            
        logger.info(f"Model loaded successfully: {self.model.num_parameters():,} parameters")
        
    def _load_competition_rules(self):
        """Load sumo competition rules and constraints"""
        return {
            "ring_diameter": 154,  # cm
            "robot_max_size": 20,  # cm
            "match_duration": 180,  # seconds
            "forbidden_actions": [
                "grabbing_opponent",
                "damaging_opponent", 
                "leaving_ring"
            ],
            "scoring": {
                "win_conditions": [
                    "opponent_out_of_ring",
                    "opponent_immobilized",
                    "opponent_disqualified"
                ],
                "penalties": [
                    "leaving_ring",
                    "illegal_contact",
                    "stalling"
                ]
            },
            "edge_detection": {
                "safety_margin": 5,  # cm from edge
                "emergency_retreat": True,
                "max_retreat_speed": 200
            }
        }
    
    def _load_sensor_config(self):
        """Load sensor configuration for 5 IR + 4 edge + IMU"""
        return {
            "ir_sensors": {
                "count": 5,
                "positions": [
                    {"name": "front", "angle": 0, "range": 50},
                    {"name": "left", "angle": 90, "range": 40},
                    {"name": "right", "angle": -90, "range": 40},
                    {"name": "back", "angle": 180, "range": 40},
                    {"name": "front_left", "angle": 45, "range": 45}
                ]
            },
            "edge_sensors": {
                "count": 4,
                "positions": [
                    {"name": "front_left_corner", "position": "front_left"},
                    {"name": "front_right_corner", "position": "front_right"},
                    {"name": "back_left_corner", "position": "back_left"},
                    {"name": "back_right_corner", "position": "back_right"}
                ]
            },
            "imu": {
                "gyro_range": 2000,  # dps
                "accel_range": 16,   # g
                "magnetometer": True
            }
        }
    
    def _load_strategies(self):
        """Load advanced sumo strategies"""
        return {
            "aggressive": {
                "description": "Aggressive attack strategy",
                "priorities": ["find_opponent", "attack_forward", "push_out"],
                "motor_speeds": {"max": 255, "attack": 255, "turn": 200}
            },
            "defensive": {
                "description": "Defensive positioning strategy", 
                "priorities": ["maintain_center", "avoid_edges", "counter_attack"],
                "motor_speeds": {"max": 200, "defend": 150, "retreat": 180}
            },
            "tactical": {
                "description": "Tactical positioning and feints",
                "priorities": ["positioning", "feints", "timing"],
                "motor_speeds": {"max": 220, "tactical": 180, "quick": 200}
            },
            "edge_guard": {
                "description": "Guard ring edges",
                "priorities": ["edge_detection", "prevent_exit", "push_opponent_out"],
                "motor_speeds": {"max": 255, "emergency": 255, "guard": 200}
            }
        }
    
    def process_advanced_sensors(self, sensor_data):
        """Process complex sensor array and generate strategic decision"""
        
        # Analyze sensor data
        analysis = self._analyze_sensor_data(sensor_data)
        
        # Create strategic prompt
        prompt = self._create_strategic_prompt(analysis, sensor_data)
        
        # Generate response using TinyLama
        inputs = self.tokenizer(prompt, return_tensors="pt", truncation=True, max_length=1024)
        
        with torch.no_grad():
            outputs = self.model.generate(
                **inputs,
                max_length=inputs.input_ids.shape[1] + 50,  # Shorter response for precision
                temperature=0.3,  # Lower temperature for more consistent responses
                do_sample=True,
                top_p=0.9,  # Nucleus sampling for better quality
                top_k=50,   # Limit vocabulary for precision
                repetition_penalty=1.1,  # Reduce repetition
                pad_token_id=self.tokenizer.eos_token_id,
                eos_token_id=self.tokenizer.eos_token_id
            )
        
        # Decode response
        response = self.tokenizer.decode(outputs[0], skip_special_tokens=True)
        
        # Debug: Log the raw LLM response
        logger.info(f"Raw LLM Response: {response}")
        
        # Parse strategic decision
        decision = self._parse_strategic_decision(response, analysis, sensor_data)
        
        return decision
    
    def _analyze_sensor_data(self, sensor_data):
        """Analyze complex sensor data for strategic insights"""
        analysis = {
            "opponent_detected": False,
            "opponent_direction": None,
            "opponent_distance": 0,
            "opponent_angle": 0,
            "edge_detected": False,
            "edge_direction": None,
            "robot_orientation": 0,
            "robot_stability": "stable",
            "threat_level": "low",
            "strategic_opportunity": None
        }
        
        # Analyze IR sensors for opponent detection (digital: 1.0 = opponent, 0.0 = clear)
        ir_readings = sensor_data.get('ir_sensors', [0] * 5)
        max_ir = max(ir_readings)
        
        if max_ir > 0.0:  # Digital threshold - any 1.0 means opponent detected
            analysis["opponent_detected"] = True
            max_index = ir_readings.index(max_ir)
            analysis["opponent_direction"] = self.sensor_config["ir_sensors"]["positions"][max_index]["name"]
            analysis["opponent_distance"] = max_ir
            analysis["opponent_angle"] = self.sensor_config["ir_sensors"]["positions"][max_index]["angle"]
            
            # Determine threat level (digital sensors)
            if max_ir == 1.0:
                analysis["threat_level"] = "high"  # Digital sensor detected opponent
            else:
                analysis["threat_level"] = "low"
        
        # Analyze edge sensors (analog: >0.7 = white/danger, <0.7 = black/safe)
        edge_readings = sensor_data.get('edge_sensors', [0] * 4)
        logger.info(f"Edge sensor analysis: readings={edge_readings}")
        if any(reading > 0.7 for reading in edge_readings):
            analysis["edge_detected"] = True
            edge_index = edge_readings.index(max(edge_readings))
            edge_name = self.sensor_config["edge_sensors"]["positions"][edge_index]["name"]
            # Map edge sensor names to direction names (corner-based)
            edge_direction_map = {
                "front_left_corner": "front_left",
                "front_right_corner": "front_right", 
                "back_left_corner": "back_left",
                "back_right_corner": "back_right"
            }
            analysis["edge_direction"] = edge_direction_map.get(edge_name, edge_name)
            logger.info(f"Edge detected: {analysis['edge_direction']}")
        else:
            analysis["edge_detected"] = False
            analysis["edge_direction"] = None
            logger.info("No edge detected")
        
        # Analyze IMU data
        imu_data = sensor_data.get('imu', {})
        gyro_z = imu_data.get('gyro_z', 0)
        accel_x = imu_data.get('accel_x', 0)
        analysis["robot_orientation"] = gyro_z
        
        # Determine stability
        if abs(gyro_z) > 100:
            analysis["robot_stability"] = "unstable"
        elif abs(gyro_z) > 50:
            analysis["robot_stability"] = "shaking"
        else:
            analysis["robot_stability"] = "stable"
        
        # Analyze opponent strength (being pushed back)
        if accel_x > 0.5:
            analysis["opponent_strength"] = "stronger"
            analysis["being_pushed"] = True
        else:
            analysis["opponent_strength"] = "normal"
            analysis["being_pushed"] = False
        
        # Analyze edge danger (opponent behind + edge nearby)
        analysis["edge_danger"] = False
        if analysis["opponent_detected"] and analysis["edge_detected"]:
            opponent_direction = analysis["opponent_direction"]
            edge_direction = analysis["edge_direction"]
            
            # Check if opponent is behind and edge is nearby
            if opponent_direction in ["back", "back_left", "back_right"]:
                analysis["edge_danger"] = True
                analysis["strategic_opportunity"] = "edge_avoidance"
            else:
                analysis["strategic_opportunity"] = "emergency_retreat"
        elif analysis["edge_detected"]:
            analysis["strategic_opportunity"] = "emergency_retreat"
        elif analysis["opponent_detected"]:
            # Opponent detected, no edge
            if analysis["opponent_direction"] in ["back", "back_left", "back_right"]:
                analysis["strategic_opportunity"] = "counter_attack"
            elif analysis["being_pushed"]:
                analysis["strategic_opportunity"] = "tactical_positioning"
            elif analysis["threat_level"] == "high":
                analysis["strategic_opportunity"] = "aggressive_attack"
            else:
                analysis["strategic_opportunity"] = "tactical_positioning"
        else:
            analysis["strategic_opportunity"] = "search_pattern"
        
        return analysis
    
    def _create_strategic_prompt(self, analysis, sensor_data):
        """Create advanced strategic prompt for TinyLama"""
        
        # Build sensor status description
        ir_status = []
        for i, reading in enumerate(sensor_data.get('ir_sensors', [])):
            if reading > 0.1:
                sensor_name = self.sensor_config["ir_sensors"]["positions"][i]["name"]
                ir_status.append(f"{sensor_name}: {reading:.2f}")
        
        edge_status = []
        for i, reading in enumerate(sensor_data.get('edge_sensors', [])):
            if reading > 0.1:
                sensor_name = self.sensor_config["edge_sensors"]["positions"][i]["name"]
                edge_status.append(f"{sensor_name}: {reading:.2f}")
        
        imu_data = sensor_data.get('imu', {})
        
        prompt = f"""You are an expert sumo robot AI strategist. Analyze the situation and choose the optimal strategy.

COMPETITION RULES:
- Ring: 154cm diameter, Robot: 20cm max
- Win by pushing opponent out of ring
- NEVER leave the ring yourself
- Match duration: 3 minutes

CURRENT SENSOR DATA:
IR Sensors (opponent detection): {', '.join(ir_status) if ir_status else 'No opponent detected'}
Edge Sensors (ring boundaries): {', '.join(edge_status) if edge_status else 'Safe from edges'}
IMU Gyro Z: {imu_data.get('gyro_z', 0)} (spinning if >100)
Match Time: {sensor_data.get('match_time', 0)}s

SITUATION ANALYSIS:
- Opponent detected: {analysis['opponent_detected']}
- Opponent direction: {analysis['opponent_direction'] or 'None'}
- Opponent distance: {analysis['opponent_distance']:.2f} (0.8+ = close, 0.3-0.7 = medium, <0.3 = far)
- Edge detected: {analysis['edge_detected']}
- Edge direction: {analysis['edge_direction'] or 'None'}
- Robot stability: {analysis['robot_stability']}
- Threat level: {analysis['threat_level']}

DECISION MATRIX (choose ONE strategy):
1. EMERGENCY_RETREAT - ONLY if edge detected (immediate danger)
2. STABILIZE - ONLY if robot spinning (gyro >100)
3. AGGRESSIVE_ATTACK - if opponent close (distance >0.7) and stable
4. TACTICAL_POSITIONING - if opponent medium distance (0.3-0.7) and stable
5. COUNTER_ATTACK - if opponent behind and stable
6. SPIN_ATTACK - if multiple opponents detected
7. EDGE_GUARD - if near edge with opponent
8. SEARCH_PATTERN - if no opponent detected

MOTOR COMMANDS (front_left, front_right, back_left, back_right):
- Forward: (255, 255, 255, 255)
- Backward: (-255, -255, -255, -255)
- Turn Left: (150, -150, 150, -150)
- Turn Right: (-150, 150, -150, 150)
- Spin Left: (200, -200, -200, 200)
- Spin Right: (-200, 200, 200, -200)
- Stop: (0, 0, 0, 0)

CRITICAL: Choose the strategy that matches the current situation exactly. Be precise and decisive.

STRATEGY:"""
        
        return prompt
    
    def _parse_strategic_decision(self, response, analysis, sensor_data):
        """Parse TinyLama response into motor commands using sensor-based logic"""
        
        # Use sensor analysis as primary decision maker
        logger.info(f"Sensor-based decision: edge_detected={analysis['edge_detected']}, opponent_detected={analysis['opponent_detected']}, stability={analysis['robot_stability']}")
        logger.info(f"Strategic opportunity: {analysis.get('strategic_opportunity', 'unknown')}")
        
        # Priority-based decision logic using sensor analysis
        # CRITICAL: Stability takes priority over everything else
        if analysis["robot_stability"] == "unstable":
            # Robot spinning - stabilize FIRST (highest priority)
            decision = {
                "strategy": "stabilize",
                "motors": {"left": 0, "right": 0},  # 4 motors - 2 pairs
                "confidence": 0.9,
                "reasoning": "robot unstable, stabilizing first",
                "priority": "stability"
            }
            logger.info("Decision: STABILIZE (robot spinning - highest priority)")
            
        elif analysis.get("edge_danger", False):
            # Edge danger - opponent behind + edge (higher priority than simple edge detection)
            decision = self._calculate_edge_avoidance(analysis)
            logger.info("Decision: EDGE_AVOIDANCE (opponent behind + edge)")
            
        elif analysis["edge_detected"] and analysis["edge_direction"]:
            # Edge detected - emergency retreat (only if stable)
            decision = self._calculate_emergency_retreat(analysis)
            logger.info("Decision: EMERGENCY_RETREAT (edge detected)")
            
        elif analysis["opponent_detected"] and analysis["opponent_direction"] in ["back_center"]:
            # Opponent behind - sharp counter attack
            decision = self._calculate_counter_attack(analysis)
            logger.info("Decision: COUNTER_ATTACK (opponent behind)")
            
        elif analysis.get("being_pushed", False) or analysis.get("opponent_strength") == "stronger":
            # Being pushed back - smart positioning against stronger opponent
            decision = self._calculate_smart_positioning(analysis)
            logger.info("Decision: TACTICAL_POSITIONING (smart positioning against stronger opponent)")
            
        elif analysis["opponent_detected"] and analysis["threat_level"] == "high":
            # Close opponent - smart directional attack
            decision = self._calculate_smart_attack(analysis)
            logger.info("Decision: SMART_ATTACK (close opponent with directional adjustment)")
            
        elif analysis["opponent_detected"]:
            # Medium distance opponent - tactical positioning
            decision = self._calculate_tactical_positioning(analysis)
            logger.info("Decision: TACTICAL_POSITIONING (medium distance opponent)")
            
        else:
            # No opponent - search pattern
            decision = {
                "strategy": "search_pattern",
                "motors": {"left": 150, "right": -150},  # 4 motors - 2 pairs
                "confidence": 0.8,
                "reasoning": "searching for opponent",
                "priority": "find_opponent"
            }
            logger.info("Decision: SEARCH_PATTERN (no opponent)")
        
        # Add metadata
        decision.update({
            "timestamp": datetime.now().isoformat(),
            "model": self.model_name,
            "processing_time": time.time(),
            "sensor_analysis": analysis,
            "competition_phase": self._determine_competition_phase(sensor_data)
        })
        
        return decision
    
    def _fallback_decision_from_analysis(self, analysis, sensor_data):
        """Fallback decision based on sensor analysis when LLM response is unclear"""
        
        logger.info(f"Fallback analysis: edge_detected={analysis['edge_detected']}, opponent_detected={analysis['opponent_detected']}, stability={analysis['robot_stability']}")
        
        # Priority 1: Edge detection
        if analysis["edge_detected"]:
            logger.info("Fallback: Edge detected, emergency retreat")
            return {
                "strategy": "emergency_retreat",
                "motors": self._calculate_emergency_retreat(analysis)["motors"],
                "confidence": 0.9,
                "reasoning": "fallback: edge detected, emergency retreat",
                "priority": "avoid_elimination"
            }
        
        # Priority 2: Robot stability
        if analysis["robot_stability"] == "unstable":
            return {
                "strategy": "stabilize",
                "motors": {"left": 0, "right": 0},  # 4 motors - 2 pairs
                "confidence": 0.8,
                "reasoning": "fallback: robot unstable, stabilizing",
                "priority": "stability"
            }
        
        # Priority 3: Opponent detection
        if analysis["opponent_detected"]:
            if analysis["threat_level"] == "high":
                return {
                    "strategy": "aggressive_attack",
                    "motors": {"left": 255, "right": 255},  # 4 motors - 2 pairs
                    "confidence": 0.8,
                    "reasoning": "fallback: high threat opponent, attacking",
                    "priority": "push_opponent_out"
                }
            else:
                return {
                    "strategy": "tactical_positioning",
                    "motors": self._calculate_tactical_positioning(analysis)["motors"],
                    "confidence": 0.7,
                    "reasoning": "fallback: opponent detected, positioning",
                    "priority": "optimal_positioning"
                }
        
        # Priority 4: No opponent
        return {
            "strategy": "search_pattern",
            "motors": {"left": 150, "right": -150},  # 4 motors - 2 pairs,
            "confidence": 0.6,
            "reasoning": "fallback: no opponent, searching",
            "priority": "find_opponent"
        }
    
    def _calculate_tactical_positioning(self, analysis):
        """Calculate tactical positioning based on opponent location"""
        opponent_angle = analysis.get("opponent_angle", 0)
        
        # Position robot to face opponent optimally
        if -45 <= opponent_angle <= 45:  # Opponent in front
            return {
                "strategy": "tactical_positioning",
                "motors": {"left": 200, "right": 200},  # 4 motors - 2 pairs
                "confidence": 0.8,
                "reasoning": "positioning for front attack",
                "priority": "optimal_positioning"
            }
        elif 45 < opponent_angle <= 135:  # Opponent on left
            return {
                "strategy": "tactical_positioning",
                "motors": {"left": 150, "right": -150},  # 4 motors - 2 pairs,
                "confidence": 0.8,
                "reasoning": "turning to face left opponent",
                "priority": "optimal_positioning"
            }
        elif -135 <= opponent_angle < -45:  # Opponent on right
            return {
                "strategy": "tactical_positioning",
                "motors": {"left": -150, "right": 150},  # 4 motors - 2 pairs,
                "confidence": 0.8,
                "reasoning": "turning to face right opponent",
                "priority": "optimal_positioning"
            }
        else:  # Opponent behind
            return {
                "strategy": "tactical_positioning",
                "motors": {"left": -200, "right": -200},  # 4 motors - 2 pairs,
                "confidence": 0.7,
                "reasoning": "repositioning for rear opponent",
                "priority": "optimal_positioning"
            }
    
    def _calculate_edge_guard_motors(self, analysis):
        """Calculate motor commands for edge guarding"""
        edge_direction = analysis.get("edge_direction")
        
        if edge_direction == "front_edge":
            return {"front_left": -200, "front_right": -200, "back_left": 150, "back_right": 150}
        elif edge_direction == "back_edge":
            return {"front_left": 150, "front_right": 150, "back_left": -200, "back_right": -200}
        elif edge_direction == "left_edge":
            return {"front_left": -200, "front_right": 150, "back_left": -200, "back_right": 150}
        elif edge_direction == "right_edge":
            return {"front_left": 150, "front_right": -200, "back_left": 150, "back_right": -200}
        else:
            return {"front_left": 100, "front_right": 100, "back_left": 100, "back_right": 100}
    
    def _calculate_emergency_retreat(self, analysis):
        """Calculate emergency retreat from corner edges"""
        edge_direction = analysis.get("edge_direction")
        
        if edge_direction == "front_left":
            # Front-left corner - backward with right turn
            return {
                "strategy": "emergency_retreat",
                "motors": {"left": -200, "right": -255},  # 4 motors - 2 pairs
                "confidence": 0.9,
                "reasoning": "emergency retreat from front-left corner",
                "priority": "avoid_elimination"
            }
        elif edge_direction == "front_right":
            # Front-right corner - backward with left turn
            return {
                "strategy": "emergency_retreat",
                "motors": {"left": -255, "right": -200},  # 4 motors - 2 pairs
                "confidence": 0.9,
                "reasoning": "emergency retreat from front-right corner",
                "priority": "avoid_elimination"
            }
        elif edge_direction == "back_left":
            # Back-left corner - forward with right turn
            return {
                "strategy": "emergency_retreat",
                "motors": {"left": 255, "right": 200},  # 4 motors - 2 pairs
                "confidence": 0.9,
                "reasoning": "emergency retreat from back-left corner",
                "priority": "avoid_elimination"
            }
        elif edge_direction == "back_right":
            # Back-right corner - forward with left turn
            return {
                "strategy": "emergency_retreat",
                "motors": {"left": 200, "right": 255},  # 4 motors - 2 pairs
                "confidence": 0.9,
                "reasoning": "emergency retreat from back-right corner",
                "priority": "avoid_elimination"
            }
        else:
            return {
                "strategy": "emergency_retreat",
                "motors": {"left": 0, "right": 0},  # 4 motors - 2 pairs
                "confidence": 0.5,
                "reasoning": "stopping for safety",
                "priority": "safety"
            }
    
    def _calculate_counter_attack(self, analysis):
        """Calculate sharp counter attack when opponent is behind"""
        opponent_direction = analysis.get("opponent_direction")
        being_pushed = analysis.get("being_pushed", False)
        
        # Sharp counter attack with tactical positioning
        if opponent_direction == "back_center":
            # Opponent directly behind - sharp forward attack
            return {
                "strategy": "counter_attack",
                "motors": {"left": 255, "right": 255},  # 4 motors - 2 pairs,
                "confidence": 0.9,
                "reasoning": "sharp counter attack - opponent directly behind",
                "priority": "defend_and_counter"
            }
        elif opponent_direction == "left_side":
            # Opponent on left side - turn right while attacking
            return {
                "strategy": "counter_attack",
                "motors": {"left": 255, "right": 200},  # 4 motors - 2 pairs,
                "confidence": 0.8,
                "reasoning": "sharp counter attack with right turn - opponent on left",
                "priority": "defend_and_counter"
            }
        elif opponent_direction == "right_side":
            # Opponent on right side - turn left while attacking
            return {
                "strategy": "counter_attack",
                "motors": {"left": 200, "right": 255},  # 4 motors - 2 pairs,
                "confidence": 0.8,
                "reasoning": "sharp counter attack with left turn - opponent on right",
                "priority": "defend_and_counter"
            }
        else:
            # Default sharp counter attack
            return {
                "strategy": "counter_attack",
                "motors": {"left": 240, "right": 240},  # 4 motors - 2 pairs,
                "confidence": 0.7,
                "reasoning": "sharp counter attack - opponent behind",
                "priority": "defend_and_counter"
            }

    def _calculate_edge_avoidance(self, analysis):
        """Calculate sharp edge avoidance when opponent is behind and edge is nearby"""
        edge_direction = analysis.get("edge_direction")
        opponent_direction = analysis.get("opponent_direction")
        being_pushed = analysis.get("being_pushed", False)

        # Sharp turns based on corner edge direction and push status
        if edge_direction == "front_left":
            # Front-left corner - sharp backward with right turn
            return {
                "strategy": "edge_avoidance",
                "motors": {"left": -200, "right": -255},  # 4 motors - 2 pairs
                "confidence": 0.9,
                "reasoning": "sharp retreat from front-left corner, turning right",
                "priority": "avoid_edge"
            }
        elif edge_direction == "front_right":
            # Front-right corner - sharp backward with left turn
            return {
                "strategy": "edge_avoidance",
                "motors": {"left": -255, "right": -200},  # 4 motors - 2 pairs
                "confidence": 0.9,
                "reasoning": "sharp retreat from front-right corner, turning left",
                "priority": "avoid_edge"
            }
        elif edge_direction == "back_left":
            # Back-left corner - sharp forward with right turn
            return {
                "strategy": "edge_avoidance",
                "motors": {"left": 255, "right": 200},  # 4 motors - 2 pairs
                "confidence": 0.9,
                "reasoning": "sharp forward from back-left corner, turning right",
                "priority": "avoid_edge"
            }
        elif edge_direction == "back_right":
            # Back-right corner - sharp forward with left turn
            return {
                "strategy": "edge_avoidance",
                "motors": {"left": 200, "right": 255},  # 4 motors - 2 pairs
                "confidence": 0.9,
                "reasoning": "sharp forward from back-right corner, turning left",
                "priority": "avoid_edge"
            }
        else:
            # Default - stop for safety
            return {
                "strategy": "edge_avoidance",
                "motors": {"left": 0, "right": 0},  # 4 motors - 2 pairs
                "confidence": 0.5,
                "reasoning": "stopping for safety - edge detected",
                "priority": "safety"
            }

    def _calculate_smart_attack(self, analysis):
        """Calculate smart directional attack based on opponent position"""
        opponent_direction = analysis.get("opponent_direction")
        ir_readings = analysis.get("ir_sensors", [0] * 5)
        
        # Get the strongest IR reading to determine exact position
        max_ir = max(ir_readings)
        max_index = ir_readings.index(max_ir)
        
        if max_index == 0:  # front_center_left
            # Opponent slightly left - attack with slight right turn
            return {
                "strategy": "aggressive_attack",
                "motors": {"left": 255, "right": 240},  # 4 motors - 2 pairs,
                "confidence": 0.9,
                "reasoning": "smart attack with slight right turn - opponent front left",
                "priority": "push_opponent_out"
            }
        elif max_index == 1:  # front_center_right
            # Opponent slightly right - attack with slight left turn
            return {
                "strategy": "aggressive_attack",
                "motors": {"left": 240, "right": 255},  # 4 motors - 2 pairs,
                "confidence": 0.9,
                "reasoning": "smart attack with slight left turn - opponent front right",
                "priority": "push_opponent_out"
            }
        elif max_index == 2:  # left_side
            # Opponent on left - sharp right turn while attacking
            return {
                "strategy": "aggressive_attack",
                "motors": {"left": 255, "right": 200},  # 4 motors - 2 pairs,
                "confidence": 0.9,
                "reasoning": "smart attack with right turn - opponent on left",
                "priority": "push_opponent_out"
            }
        elif max_index == 3:  # right_side
            # Opponent on right - sharp left turn while attacking
            return {
                "strategy": "aggressive_attack",
                "motors": {"left": 200, "right": 255},  # 4 motors - 2 pairs,
                "confidence": 0.9,
                "reasoning": "smart attack with left turn - opponent on right",
                "priority": "push_opponent_out"
            }
        else:
            # Default aggressive attack
            return {
                "strategy": "aggressive_attack",
                "motors": {"left": 255, "right": 255},  # 4 motors - 2 pairs
                "confidence": 0.9,
                "reasoning": "aggressive attack on close opponent",
                "priority": "push_opponent_out"
            }

    def _calculate_smart_positioning(self, analysis):
        """Calculate smart positioning against stronger opponents"""
        opponent_direction = analysis.get("opponent_direction")
        opponent_angle = analysis.get("opponent_angle", 0)
        being_pushed = analysis.get("being_pushed", False)
        
        # Smart positioning to get behind stronger opponent
        if being_pushed:
            # Being pushed - turn away and get behind opponent
            if -45 <= opponent_angle <= 45:  # Opponent in front
                return {
                    "strategy": "tactical_positioning",
                    "motors": {"left": -180, "right": 180},  # 4 motors - 2 pairs,
                    "confidence": 0.8,
                    "reasoning": "being pushed by stronger opponent - sharp turn to get behind",
                    "priority": "avoid_head_to_head"
                }
            elif 45 < opponent_angle <= 135:  # Opponent on left
                return {
                    "strategy": "tactical_positioning",
                    "motors": {"left": 200, "right": -200},  # 4 motors - 2 pairs,
                    "confidence": 0.8,
                    "reasoning": "stronger opponent on left - sharp right turn to get behind",
                    "priority": "avoid_head_to_head"
                }
            elif -135 <= opponent_angle < -45:  # Opponent on right
                return {
                    "strategy": "tactical_positioning",
                    "motors": {"left": -200, "right": 200},  # 4 motors - 2 pairs,
                    "confidence": 0.8,
                    "reasoning": "stronger opponent on right - sharp left turn to get behind",
                    "priority": "avoid_head_to_head"
                }
            else:  # Opponent behind
                return {
                    "strategy": "tactical_positioning",
                    "motors": {"left": 200, "right": -200},  # 4 motors - 2 pairs,
                    "confidence": 0.8,
                    "reasoning": "stronger opponent behind - sharp turn to face them",
                    "priority": "avoid_head_to_head"
                }
        else:
            # Not being pushed - normal tactical positioning
            return self._calculate_tactical_positioning(analysis)

    def _determine_competition_phase(self, sensor_data):
        """Determine current phase of the competition"""
        match_time = sensor_data.get('match_time', 0)
        
        if match_time < 30:
            return "opening"
        elif match_time < 120:
            return "mid_game"
        elif match_time < 180:
            return "end_game"
        else:
            return "overtime"

# Initialize AI system
ai_system = AdvancedSumoAI()

@app.route('/health', methods=['GET'])
def health_check():
    """Health check endpoint"""
    return jsonify({
        "status": "healthy",
        "model": ai_system.model_name,
        "sensors": "8 IR + 4 Edge + IMU",
        "motors": 4,
        "timestamp": datetime.now().isoformat()
    })

@app.route('/decision', methods=['POST'])
def get_decision():
    """Main endpoint for getting strategic robot decisions"""
    try:
        # Get sensor data from request
        sensor_data = request.get_json()
        
        if not sensor_data:
            return jsonify({"error": "No sensor data provided"}), 400
        
        # Validate required fields
        required_fields = ['ir_sensors', 'edge_sensors', 'imu']
        for field in required_fields:
            if field not in sensor_data:
                return jsonify({"error": f"Missing required field: {field}"}), 400
        
        # Process with advanced TinyLama
        start_time = time.time()
        decision = ai_system.process_advanced_sensors(sensor_data)
        processing_time = time.time() - start_time
        
        # Add processing time to response
        decision["processing_time_ms"] = round(processing_time * 1000, 2)
        
        logger.info(f"Strategic decision: {decision['strategy']} in {processing_time:.3f}s")
        
        return jsonify(decision)
        
    except Exception as e:
        logger.error(f"Error processing decision: {str(e)}")
        return jsonify({"error": "Internal server error"}), 500

@app.route('/config', methods=['GET'])
def get_config():
    """Get robot configuration"""
    return jsonify({
        "sensor_config": ai_system.sensor_config,
        "competition_rules": ai_system.competition_rules,
        "strategies": ai_system.strategies
    })

@app.route('/test', methods=['POST'])
def test_decision():
    """Test endpoint with sample data"""
    sample_data = {
        "ir_sensors": [0.8, 0.2, 0.1, 0.0, 0.0, 0.0, 0.0, 0.0],  # Opponent detected front-left
        "edge_sensors": [0.0, 0.0, 0.0, 0.0],  # No edges detected
        "imu": {"gyro_z": 15, "accel_x": 0.1, "accel_y": 0.2},
        "match_time": 45
    }
    
    decision = ai_system.process_advanced_sensors(sample_data)
    return jsonify(decision)

if __name__ == '__main__':
    logger.info("Starting Advanced Sumo Robot AI Server...")
    logger.info(f"Model: {ai_system.model_name}")
    logger.info(f"Parameters: {ai_system.model.num_parameters():,}")
    logger.info("Sensors: 8 IR + 4 Edge + IMU")
    logger.info("Motors: 4 (front_left, front_right, back_left, back_right)")
    
    # Run server
    app.run(host='0.0.0.0', port=5000, debug=False)
