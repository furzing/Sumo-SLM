#!/usr/bin/env python3
"""
Cloud-based TinyLama Server for Sumo Robot
Deploys TinyLama model on cloud and serves decisions to ESP32
"""

from flask import Flask, request, jsonify
from transformers import AutoTokenizer, AutoModelForCausalLM
import torch
import json
import time
from datetime import datetime
import logging

# Configure logging
logging.basicConfig(level=logging.INFO)
logger = logging.getLogger(__name__)

app = Flask(__name__)

class SumoRobotAI:
    def __init__(self, model_name="nickypro/tinyllama-15M"):
        self.model_name = model_name
        self.tokenizer = None
        self.model = None
        self.load_model()
        
        # Sumo robot context and prompts
        self.context = self._load_sumo_context()
        
    def load_model(self):
        """Load TinyLama model for cloud inference"""
        logger.info(f"Loading TinyLama model: {self.model_name}")
        self.tokenizer = AutoTokenizer.from_pretrained(self.model_name)
        self.model = AutoModelForCausalLM.from_pretrained(self.model_name)
        
        if self.tokenizer.pad_token is None:
            self.tokenizer.pad_token = self.tokenizer.eos_token
            
        logger.info(f"Model loaded successfully: {self.model.num_parameters():,} parameters")
        
    def _load_sumo_context(self):
        """Load sumo robot specific context and rules"""
        return {
            "robot_type": "sumo_robot",
            "sensors": ["left", "right", "front", "back", "gyro"],
            "actions": ["attack", "defend", "search", "retreat", "spin_left", "spin_right"],
            "motor_range": {"min": -255, "max": 255},
            "rules": {
                "opponent_detected_front": "attack_forward",
                "opponent_detected_left": "turn_left", 
                "opponent_detected_right": "turn_right",
                "opponent_detected_behind": "retreat",
                "no_opponent": "search_pattern",
                "near_edge": "retreat_center",
                "spinning": "stabilize"
            }
        }
    
    def process_sensor_data(self, sensor_data):
        """Process sensor data and generate decision using TinyLama"""
        
        # Create a structured prompt for the model
        prompt = self._create_decision_prompt(sensor_data)
        
        # Generate response using TinyLama
        inputs = self.tokenizer(prompt, return_tensors="pt", truncation=True, max_length=512)
        
        with torch.no_grad():
            outputs = self.model.generate(
                **inputs,
                max_length=inputs.input_ids.shape[1] + 50,
                temperature=0.7,
                do_sample=True,
                pad_token_id=self.tokenizer.eos_token_id,
                eos_token_id=self.tokenizer.eos_token_id
            )
        
        # Decode response
        response = self.tokenizer.decode(outputs[0], skip_special_tokens=True)
        
        # Extract decision from response
        decision = self._parse_decision(response, sensor_data)
        
        return decision
    
    def _create_decision_prompt(self, sensor_data):
        """Create a structured prompt for sumo robot decision making"""
        
        # Convert sensor data to natural language
        sensor_desc = []
        if sensor_data.get('left_sensor', 0) > 0.5:
            sensor_desc.append("opponent detected on left")
        if sensor_data.get('right_sensor', 0) > 0.5:
            sensor_desc.append("opponent detected on right")
        if sensor_data.get('front_sensor', 0) > 0.5:
            sensor_desc.append("opponent detected in front")
        if sensor_data.get('back_sensor', 0) > 0.5:
            sensor_desc.append("opponent detected behind")
        if not sensor_desc:
            sensor_desc.append("no opponent detected")
            
        gyro_status = "stable" if abs(sensor_data.get('gyro', 0)) < 50 else "spinning"
        
        prompt = f"""You are an AI controlling a sumo robot in a competition. Based on sensor readings, decide the best action.

Current situation:
- Sensors: {', '.join(sensor_desc)}
- Gyroscope: {gyro_status}
- Robot state: {sensor_data.get('current_state', 'search')}

Available actions:
1. attack_forward: Move forward at full speed (left_motor: 255, right_motor: 255)
2. turn_left: Turn left (left_motor: 128, right_motor: -128)
3. turn_right: Turn right (left_motor: -128, right_motor: 128)
4. retreat: Move backward (left_motor: -200, right_motor: -200)
5. search: Search pattern (left_motor: 150, right_motor: -150)
6. stabilize: Stop spinning (left_motor: 0, right_motor: 0)

Decision: Based on the sensor readings, the best action is"""
        
        return prompt
    
    def _parse_decision(self, response, sensor_data):
        """Parse TinyLama response and extract motor commands"""
        
        # Default decision
        decision = {
            "action": "search",
            "left_motor": 150,
            "right_motor": -150,
            "confidence": 0.5,
            "reasoning": "default search pattern"
        }
        
        # Parse response for action keywords
        response_lower = response.lower()
        
        if "attack_forward" in response_lower or "attack" in response_lower:
            decision.update({
                "action": "attack_forward",
                "left_motor": 255,
                "right_motor": 255,
                "confidence": 0.9,
                "reasoning": "opponent detected, attacking forward"
            })
        elif "turn_left" in response_lower:
            decision.update({
                "action": "turn_left", 
                "left_motor": 128,
                "right_motor": -128,
                "confidence": 0.8,
                "reasoning": "turning left to face opponent"
            })
        elif "turn_right" in response_lower:
            decision.update({
                "action": "turn_right",
                "left_motor": -128, 
                "right_motor": 128,
                "confidence": 0.8,
                "reasoning": "turning right to face opponent"
            })
        elif "retreat" in response_lower:
            decision.update({
                "action": "retreat",
                "left_motor": -200,
                "right_motor": -200,
                "confidence": 0.7,
                "reasoning": "retreating from opponent"
            })
        elif "stabilize" in response_lower:
            decision.update({
                "action": "stabilize",
                "left_motor": 0,
                "right_motor": 0,
                "confidence": 0.6,
                "reasoning": "stabilizing robot"
            })
        
        # Add metadata
        decision.update({
            "timestamp": datetime.now().isoformat(),
            "model": self.model_name,
            "processing_time": time.time()
        })
        
        return decision

# Initialize AI system
ai_system = SumoRobotAI()

@app.route('/health', methods=['GET'])
def health_check():
    """Health check endpoint"""
    return jsonify({
        "status": "healthy",
        "model": ai_system.model_name,
        "timestamp": datetime.now().isoformat()
    })

@app.route('/decision', methods=['POST'])
def get_decision():
    """Main endpoint for getting robot decisions"""
    try:
        # Get sensor data from request
        sensor_data = request.get_json()
        
        if not sensor_data:
            return jsonify({"error": "No sensor data provided"}), 400
        
        # Validate required fields
        required_fields = ['left_sensor', 'right_sensor', 'front_sensor', 'back_sensor']
        for field in required_fields:
            if field not in sensor_data:
                return jsonify({"error": f"Missing required field: {field}"}), 400
        
        # Process with TinyLama
        start_time = time.time()
        decision = ai_system.process_sensor_data(sensor_data)
        processing_time = time.time() - start_time
        
        # Add processing time to response
        decision["processing_time_ms"] = round(processing_time * 1000, 2)
        
        logger.info(f"Decision made: {decision['action']} in {processing_time:.3f}s")
        
        return jsonify(decision)
        
    except Exception as e:
        logger.error(f"Error processing decision: {str(e)}")
        return jsonify({"error": "Internal server error"}), 500

@app.route('/config', methods=['GET'])
def get_config():
    """Get robot configuration"""
    return jsonify(ai_system.context)

@app.route('/stats', methods=['GET'])
def get_stats():
    """Get server statistics"""
    return jsonify({
        "model_name": ai_system.model_name,
        "model_parameters": ai_system.model.num_parameters(),
        "uptime": time.time(),
        "status": "running"
    })

if __name__ == '__main__':
    logger.info("Starting Sumo Robot AI Server...")
    logger.info(f"Model: {ai_system.model_name}")
    logger.info(f"Parameters: {ai_system.model.num_parameters():,}")
    
    # Run server
    app.run(host='0.0.0.0', port=5000, debug=False)
