#!/usr/bin/env python3
"""
XMotion AI Server for SmolLM Sumo Robot
Real-time AI decision making for XMotion robot deployment
"""

import json
import time
import threading
from typing import Dict, List, Tuple, Optional
from flask import Flask, request, jsonify
from xmotion_robot_interface import XMotionRobotInterface, XMotionAIController, SensorData, RobotStrategy
from xmotion_sensor_simulator import XMotionSensorSimulator
import logging

# Configure logging
logging.basicConfig(level=logging.INFO)
logger = logging.getLogger(__name__)

app = Flask(__name__)

class XMotionAIServer:
    """XMotion AI Server for real-time robot control"""
    
    def __init__(self, model_path: str = "./smol_sumo_expert_lora"):
        self.ai_controller = XMotionAIController(model_path)
        self.robot_interface = XMotionRobotInterface()
        self.sensor_simulator = XMotionSensorSimulator()
        self.running = False
        self.ai_thread = None
        
        # Server state
        self.current_strategy = RobotStrategy.SEARCH_PATTERN
        self.last_sensor_data = None
        self.last_command = None
        self.match_time = 0.0
        
    def start_ai_processing(self):
        """Start AI processing thread"""
        if not self.ai_controller.load_ai_model():
            logger.error("Failed to load AI model")
            return False
        
        self.running = True
        self.ai_thread = threading.Thread(target=self._ai_processing_loop)
        self.ai_thread.daemon = True
        self.ai_thread.start()
        
        logger.info("AI processing started")
        return True
    
    def _ai_processing_loop(self):
        """Main AI processing loop"""
        while self.running:
            try:
                # Generate sensor data (simulation)
                sensor_data = self.sensor_simulator.generate_sensor_data()
                self.last_sensor_data = sensor_data
                
                # Update robot interface
                self.robot_interface.update_sensors(sensor_data)
                
                # Get AI decision
                sensor_string = self.robot_interface.format_sensor_data_for_ai()
                strategy, reasoning = self.ai_controller.get_ai_decision(sensor_string)
                
                # Generate motor command
                command = self.robot_interface.generate_motor_command(strategy, reasoning)
                self.last_command = command
                self.current_strategy = strategy
                
                # Update simulation with motor command
                self.sensor_simulator.simulate_robot_movement(
                    command.left_motor,
                    command.right_motor,
                    0.1
                )
                
                # Wait for next cycle
                time.sleep(0.1)  # 10Hz control loop
                
            except Exception as e:
                logger.error(f"Error in AI processing loop: {e}")
                time.sleep(0.1)
    
    def stop_ai_processing(self):
        """Stop AI processing"""
        self.running = False
        if self.ai_thread:
            self.ai_thread.join()
        logger.info("AI processing stopped")
    
    def get_status(self) -> Dict:
        """Get current server status"""
        return {
            "running": self.running,
            "current_strategy": self.current_strategy.value,
            "match_time": self.match_time,
            "last_command": {
                "left_motor": self.last_command.left_motor if self.last_command else 0,
                "right_motor": self.last_command.right_motor if self.last_command else 0,
                "strategy": self.last_command.strategy.value if self.last_command else "NONE",
                "reasoning": self.last_command.reasoning if self.last_command else "No command"
            } if self.last_command else None,
            "sensor_data": {
                "ir_sensors": self.last_sensor_data.ir_sensors if self.last_sensor_data else [],
                "edge_sensors": self.last_sensor_data.edge_sensors if self.last_sensor_data else [],
                "imu": {
                    "gyro_z": self.last_sensor_data.gyro_z if self.last_sensor_data else 0,
                    "accel_x": self.last_sensor_data.accel_x if self.last_sensor_data else 0,
                    "accel_y": self.last_sensor_data.accel_y if self.last_sensor_data else 0
                },
                "match_time": self.last_sensor_data.match_time if self.last_sensor_data else 0,
                "battery_level": self.last_sensor_data.battery_level if self.last_sensor_data else 100,
                "temperature": self.last_sensor_data.temperature if self.last_sensor_data else 25
            } if self.last_sensor_data else None
        }

# Global server instance
ai_server = XMotionAIServer()

@app.route('/status', methods=['GET'])
def get_status():
    """Get current AI server status"""
    return jsonify(ai_server.get_status())

@app.route('/start', methods=['POST'])
def start_ai():
    """Start AI processing"""
    if ai_server.start_ai_processing():
        return jsonify({"status": "success", "message": "AI processing started"})
    else:
        return jsonify({"status": "error", "message": "Failed to start AI processing"}), 500

@app.route('/stop', methods=['POST'])
def stop_ai():
    """Stop AI processing"""
    ai_server.stop_ai_processing()
    return jsonify({"status": "success", "message": "AI processing stopped"})

@app.route('/sensors', methods=['POST'])
def update_sensors():
    """Update sensor data from XMotion robot"""
    try:
        data = request.get_json()
        
        # Create sensor data from request
        sensor_data = SensorData(
            ir_sensors=data.get('ir_sensors', [0.0, 0.0, 0.0, 0.0]),
            edge_sensors=data.get('edge_sensors', [0.0, 0.0, 0.0, 0.0]),
            gyro_z=data.get('imu', {}).get('gyro_z', 0.0),
            accel_x=data.get('imu', {}).get('accel_x', 0.0),
            accel_y=data.get('imu', {}).get('accel_y', 0.0),
            match_time=data.get('match_time', 0.0),
            battery_level=data.get('battery_level', 100.0),
            temperature=data.get('temperature', 25.0)
        )
        
        # Update robot interface
        ai_server.robot_interface.update_sensors(sensor_data)
        
        return jsonify({"status": "success", "message": "Sensor data updated"})
        
    except Exception as e:
        return jsonify({"status": "error", "message": str(e)}), 400

@app.route('/command', methods=['GET'])
def get_command():
    """Get current motor command"""
    if ai_server.last_command:
        return jsonify({
            "left_motor": ai_server.last_command.left_motor,
            "right_motor": ai_server.last_command.right_motor,
            "duration": ai_server.last_command.duration,
            "strategy": ai_server.last_command.strategy.value,
            "reasoning": ai_server.last_command.reasoning
        })
    else:
        return jsonify({"status": "error", "message": "No command available"}), 404

@app.route('/test', methods=['POST'])
def run_test():
    """Run AI test with simulated sensors"""
    try:
        duration = request.get_json().get('duration', 30.0)
        
        # Start AI processing if not running
        if not ai_server.running:
            ai_server.start_ai_processing()
        
        # Run test for specified duration
        start_time = time.time()
        while time.time() - start_time < duration:
            time.sleep(0.1)
        
        return jsonify({
            "status": "success", 
            "message": f"Test completed for {duration} seconds",
            "results": ai_server.get_status()
        })
        
    except Exception as e:
        return jsonify({"status": "error", "message": str(e)}), 400

@app.route('/health', methods=['GET'])
def health_check():
    """Health check endpoint"""
    return jsonify({
        "status": "healthy",
        "ai_running": ai_server.running,
        "timestamp": time.time()
    })

def main():
    """Main function for XMotion AI Server"""
    print("🥋 XMotion AI Server for SmolLM Sumo Robot")
    print("=" * 50)
    
    # Start AI processing
    if ai_server.start_ai_processing():
        print("✅ AI processing started")
    else:
        print("❌ Failed to start AI processing")
        return
    
    # Start Flask server
    print("🌐 Starting Flask server on http://localhost:5000")
    print("📊 Available endpoints:")
    print("   GET  /status     - Get AI server status")
    print("   POST /start      - Start AI processing")
    print("   POST /stop       - Stop AI processing")
    print("   POST /sensors    - Update sensor data")
    print("   GET  /command    - Get current motor command")
    print("   POST /test       - Run AI test")
    print("   GET  /health     - Health check")
    
    try:
        app.run(host='0.0.0.0', port=5000, debug=False)
    except KeyboardInterrupt:
        print("🛑 Shutting down...")
        ai_server.stop_ai_processing()

if __name__ == "__main__":
    main()

