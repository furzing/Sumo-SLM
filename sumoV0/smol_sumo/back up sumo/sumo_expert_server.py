#!/usr/bin/env python3
"""
Sumo Expert AI Server with Fine-tuned TinyLama
Uses the fine-tuned model for expert sumo robot decisions
"""

from flask import Flask, request, jsonify
from transformers import AutoTokenizer, AutoModelForCausalLM
import torch
import json
import time
import math
from datetime import datetime
import logging
import os

# Configure logging
logging.basicConfig(level=logging.INFO)
logger = logging.getLogger(__name__)

app = Flask(__name__)

class SumoExpertAI:
    def __init__(self, model_path="./sumo_expert_model"):
        self.model_path = model_path
        self.tokenizer = None
        self.model = None
        self.load_expert_model()
        
        # Sumo competition context
        self.competition_rules = self._load_competition_rules()
        self.sensor_config = self._load_sensor_config()
        
    def load_expert_model(self):
        """Load the fine-tuned sumo expert model"""
        if os.path.exists(self.model_path):
            logger.info(f"Loading fine-tuned sumo expert model from {self.model_path}")
            self.tokenizer = AutoTokenizer.from_pretrained(self.model_path)
            self.model = AutoModelForCausalLM.from_pretrained(self.model_path)
            logger.info("✅ Sumo Expert Model loaded successfully!")
        else:
            logger.error(f"❌ Fine-tuned model not found at {self.model_path}")
            logger.info("Please run fine_tune_sumo_expert.py first to create the expert model")
            raise FileNotFoundError("Fine-tuned model not found")
        
        if self.tokenizer.pad_token is None:
            self.tokenizer.pad_token = self.tokenizer.eos_token
            
        logger.info(f"🧠 Expert Model Parameters: {self.model.num_parameters():,}")
        
    def _load_competition_rules(self):
        """Load sumo competition rules"""
        return {
            "ring_diameter": 154,  # cm
            "robot_max_size": 20,  # cm
            "match_duration": 180,  # seconds
            "edge_detection": {
                "safety_margin": 5,  # cm from edge
                "emergency_retreat": True,
                "max_retreat_speed": 200
            }
        }
    
    def _load_sensor_config(self):
        """Load sensor configuration for corner-based edge sensors"""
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
            }
        }
    
    def process_expert_sensors(self, sensor_data):
        """Process sensor data with expert AI model"""
        
        # Analyze sensor data
        analysis = self._analyze_sensor_data(sensor_data)
        
        # Create expert prompt
        prompt = self._create_expert_prompt(analysis, sensor_data)
        
        # Generate expert response
        inputs = self.tokenizer(prompt, return_tensors="pt", truncation=True, max_length=512)
        
        with torch.no_grad():
            outputs = self.model.generate(
                **inputs,
                max_length=inputs.input_ids.shape[1] + 30,  # Shorter for expert model
                temperature=0.2,  # Lower temperature for more consistent expert responses
                do_sample=True,
                top_p=0.8,  # More focused sampling
                top_k=30,   # Smaller vocabulary for precision
                repetition_penalty=1.1,
                pad_token_id=self.tokenizer.eos_token_id,
                eos_token_id=self.tokenizer.eos_token_id
            )
        
        # Decode expert response
        response = self.tokenizer.decode(outputs[0], skip_special_tokens=True)
        
        # Parse expert decision
        decision = self._parse_expert_decision(response, analysis, sensor_data)
        
        return decision
    
    def _analyze_sensor_data(self, sensor_data):
        """Analyze sensor data for expert insights"""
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
        
        # Analyze IR sensors (digital: 1.0 = opponent, 0.0 = clear)
        ir_readings = sensor_data.get('ir_sensors', [0] * 5)
        max_ir = max(ir_readings)
        
        if max_ir > 0.0:
            analysis["opponent_detected"] = True
            max_index = ir_readings.index(max_ir)
            analysis["opponent_direction"] = self.sensor_config["ir_sensors"]["positions"][max_index]["name"]
            analysis["opponent_distance"] = max_ir
            analysis["opponent_angle"] = self.sensor_config["ir_sensors"]["positions"][max_index]["angle"]
            
            if max_ir == 1.0:
                analysis["threat_level"] = "high"
            else:
                analysis["threat_level"] = "low"
        
        # Analyze edge sensors (analog: >0.7 = white/danger)
        edge_readings = sensor_data.get('edge_sensors', [0] * 4)
        if any(reading > 0.7 for reading in edge_readings):
            analysis["edge_detected"] = True
            edge_index = edge_readings.index(max(edge_readings))
            edge_name = self.sensor_config["edge_sensors"]["positions"][edge_index]["name"]
            edge_direction_map = {
                "front_left_corner": "front_left",
                "front_right_corner": "front_right", 
                "back_left_corner": "back_left",
                "back_right_corner": "back_right"
            }
            analysis["edge_direction"] = edge_direction_map.get(edge_name, edge_name)
        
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
        
        # Analyze opponent strength
        if accel_x > 0.5:
            analysis["opponent_strength"] = "stronger"
            analysis["being_pushed"] = True
        else:
            analysis["opponent_strength"] = "normal"
            analysis["being_pushed"] = False
        
        # Determine strategic opportunity
        if analysis["robot_stability"] == "unstable":
            analysis["strategic_opportunity"] = "stabilize"
        elif analysis["edge_detected"]:
            analysis["strategic_opportunity"] = "emergency_retreat"
        elif analysis["opponent_detected"]:
            if analysis["opponent_direction"] in ["back"]:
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
    
    def _create_expert_prompt(self, analysis, sensor_data):
        """Create expert prompt for fine-tuned model"""
        
        # Build sensor status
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
        
        prompt = f"""<|user|>
IR: {sensor_data.get('ir_sensors', [0]*5)}, Edge: {sensor_data.get('edge_sensors', [0]*4)}, IMU: {imu_data}
<|assistant|>"""
        
        return prompt
    
    def _parse_expert_decision(self, response, analysis, sensor_data):
        """Parse expert model response into motor commands"""
        
        # Extract strategy from response
        strategy = "unknown"
        if "AGGRESSIVE_ATTACK" in response:
            strategy = "aggressive_attack"
        elif "TACTICAL_POSITIONING" in response:
            strategy = "tactical_positioning"
        elif "COUNTER_ATTACK" in response:
            strategy = "counter_attack"
        elif "EMERGENCY_RETREAT" in response:
            strategy = "emergency_retreat"
        elif "SEARCH_PATTERN" in response:
            strategy = "search_pattern"
        elif "STABILIZE" in response:
            strategy = "stabilize"
        elif "EDGE_AVOIDANCE" in response:
            strategy = "edge_avoidance"
        
        # Calculate motor commands based on strategy and analysis
        motors = self._calculate_expert_motors(strategy, analysis)
        
        decision = {
            "strategy": strategy,
            "motors": motors,
            "confidence": 0.95,  # High confidence for expert model
            "reasoning": f"Expert AI decision: {strategy}",
            "priority": "expert_decision",
            "timestamp": datetime.now().isoformat(),
            "model": "sumo_expert_tinylama",
            "processing_time": time.time(),
            "sensor_analysis": analysis,
            "competition_phase": self._determine_competition_phase(sensor_data)
        }
        
        return decision
    
    def _calculate_expert_motors(self, strategy, analysis):
        """Calculate expert motor commands"""
        
        if strategy == "aggressive_attack":
            return {"left": 255, "right": 255}
        elif strategy == "tactical_positioning":
            return {"left": 200, "right": 200}
        elif strategy == "counter_attack":
            return {"left": 255, "right": 255}
        elif strategy == "emergency_retreat":
            edge_direction = analysis.get("edge_direction")
            if edge_direction == "front_left":
                return {"left": -200, "right": -255}
            elif edge_direction == "front_right":
                return {"left": -255, "right": -200}
            elif edge_direction == "back_left":
                return {"left": 255, "right": 200}
            elif edge_direction == "back_right":
                return {"left": 200, "right": 255}
            else:
                return {"left": -255, "right": -255}
        elif strategy == "search_pattern":
            return {"left": 150, "right": -150}
        elif strategy == "stabilize":
            return {"left": 0, "right": 0}
        elif strategy == "edge_avoidance":
            edge_direction = analysis.get("edge_direction")
            if edge_direction == "front_left":
                return {"left": -200, "right": -255}
            elif edge_direction == "front_right":
                return {"left": -255, "right": -200}
            elif edge_direction == "back_left":
                return {"left": 255, "right": 200}
            elif edge_direction == "back_right":
                return {"left": 200, "right": 255}
            else:
                return {"left": 0, "right": 0}
        else:
            return {"left": 0, "right": 0}
    
    def _determine_competition_phase(self, sensor_data):
        """Determine competition phase"""
        match_time = sensor_data.get('match_time', 0)
        
        if match_time < 30:
            return "opening"
        elif match_time < 120:
            return "mid_game"
        elif match_time < 180:
            return "end_game"
        else:
            return "overtime"

# Initialize Expert AI system
try:
    ai_system = SumoExpertAI()
    logger.info("🎯 Sumo Expert AI System Ready!")
except FileNotFoundError:
    logger.error("❌ Expert model not found. Please run fine_tune_sumo_expert.py first.")
    exit(1)

@app.route('/health', methods=['GET'])
def health_check():
    """Health check endpoint"""
    return jsonify({
        "status": "healthy",
        "model": "sumo_expert_tinylama",
        "sensors": "5 IR + 4 Edge + IMU",
        "motors": "4 motors - 2 pairs",
        "expertise": "Fine-tuned for sumo robot",
        "timestamp": datetime.now().isoformat()
    })

@app.route('/decision', methods=['POST'])
def get_expert_decision():
    """Main endpoint for expert robot decisions"""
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
        
        # Process with expert AI
        start_time = time.time()
        decision = ai_system.process_expert_sensors(sensor_data)
        processing_time = time.time() - start_time
        
        # Add processing time to response
        decision["processing_time_ms"] = round(processing_time * 1000, 2)
        
        logger.info(f"🧠 Expert decision: {decision['strategy']} in {processing_time:.3f}s")
        
        return jsonify(decision)
        
    except Exception as e:
        logger.error(f"Error processing expert decision: {str(e)}")
        return jsonify({"error": "Internal server error"}), 500

@app.route('/config', methods=['GET'])
def get_config():
    """Get robot configuration"""
    return jsonify({
        "sensor_config": ai_system.sensor_config,
        "competition_rules": ai_system.competition_rules,
        "expertise": "Fine-tuned for sumo robot competition"
    })

if __name__ == '__main__':
    logger.info("🚀 Starting Sumo Expert AI Server...")
    logger.info("🧠 Model: Fine-tuned TinyLama 15M")
    logger.info("🎯 Expertise: Sumo Robot Competition")
    logger.info("📊 Parameters: 15M (optimized for sumo)")
    
    # Run server
    app.run(host='0.0.0.0', port=5000, debug=False)
