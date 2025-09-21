#!/usr/bin/env python3
"""
Cloud Deployment Script for Sumo Robot TinyLama Server
Deploys the server to various cloud platforms
"""

import os
import json
import subprocess
import sys
from pathlib import Path

class CloudDeployer:
    def __init__(self):
        self.server_file = "cloud_tinylama_server.py"
        self.requirements = [
            "flask==2.3.3",
            "transformers==4.56.2",
            "torch==2.0.1",
            "requests==2.31.0",
            "gunicorn==21.2.0"
        ]
        
    def create_requirements_file(self):
        """Create requirements.txt for deployment"""
        with open("requirements.txt", "w") as f:
            for req in self.requirements:
                f.write(req + "\n")
        print("✓ Created requirements.txt")
    
    def create_dockerfile(self):
        """Create Dockerfile for containerized deployment"""
        dockerfile_content = """FROM python:3.9-slim

WORKDIR /app

# Install system dependencies
RUN apt-get update && apt-get install -y \\
    gcc \\
    g++ \\
    && rm -rf /var/lib/apt/lists/*

# Copy requirements and install Python dependencies
COPY requirements.txt .
RUN pip install --no-cache-dir -r requirements.txt

# Copy application code
COPY cloud_tinylama_server.py .

# Expose port
EXPOSE 5000

# Run the application
CMD ["gunicorn", "--bind", "0.0.0.0:5000", "--workers", "1", "--timeout", "30", "cloud_tinylama_server:app"]
"""
        
        with open("Dockerfile", "w") as f:
            f.write(dockerfile_content)
        print("✓ Created Dockerfile")
    
    def create_heroku_config(self):
        """Create Heroku configuration files"""
        # Procfile
        with open("Procfile", "w") as f:
            f.write("web: gunicorn --bind 0.0.0.0:$PORT --workers 1 --timeout 30 cloud_tinylama_server:app\n")
        
        # runtime.txt
        with open("runtime.txt", "w") as f:
            f.write("python-3.9.18\n")
        
        # app.json for Heroku deployment
        app_config = {
            "name": "sumo-robot-ai",
            "description": "TinyLama AI server for sumo robot",
            "repository": "https://github.com/yourusername/sumo-robot-ai",
            "keywords": ["ai", "robotics", "sumo", "tinylama"],
            "env": {
                "FLASK_ENV": "production"
            },
            "formation": {
                "web": {
                    "quantity": 1,
                    "size": "basic"
                }
            }
        }
        
        with open("app.json", "w") as f:
            json.dump(app_config, f, indent=2)
        
        print("✓ Created Heroku configuration files")
    
    def create_aws_config(self):
        """Create AWS deployment configuration"""
        # Docker compose for AWS
        docker_compose = """version: '3.8'
services:
  sumo-robot-ai:
    build: .
    ports:
      - "5000:5000"
    environment:
      - FLASK_ENV=production
    restart: unless-stopped
    healthcheck:
      test: ["CMD", "curl", "-f", "http://localhost:5000/health"]
      interval: 30s
      timeout: 10s
      retries: 3
"""
        
        with open("docker-compose.yml", "w") as f:
            f.write(docker_compose)
        
        # AWS deployment script
        aws_script = """#!/bin/bash
# AWS ECS deployment script

# Build and push Docker image
aws ecr get-login-password --region us-east-1 | docker login --username AWS --password-stdin YOUR_ACCOUNT_ID.dkr.ecr.us-east-1.amazonaws.com

docker build -t sumo-robot-ai .
docker tag sumo-robot-ai:latest YOUR_ACCOUNT_ID.dkr.ecr.us-east-1.amazonaws.com/sumo-robot-ai:latest
docker push YOUR_ACCOUNT_ID.dkr.ecr.us-east-1.amazonaws.com/sumo-robot-ai:latest

# Update ECS service
aws ecs update-service --cluster sumo-robot-cluster --service sumo-robot-service --force-new-deployment
"""
        
        with open("deploy_aws.sh", "w") as f:
            f.write(aws_script)
        
        os.chmod("deploy_aws.sh", 0o755)
        
        print("✓ Created AWS configuration files")
    
    def create_raspberry_pi_config(self):
        """Create Raspberry Pi deployment configuration"""
        pi_script = """#!/bin/bash
# Raspberry Pi deployment script

# Update system
sudo apt update && sudo apt upgrade -y

# Install Python dependencies
sudo apt install -y python3-pip python3-venv

# Create virtual environment
python3 -m venv sumo_robot_env
source sumo_robot_env/bin/activate

# Install requirements
pip install -r requirements.txt

# Create systemd service
sudo tee /etc/systemd/system/sumo-robot-ai.service > /dev/null <<EOF
[Unit]
Description=Sumo Robot AI Server
After=network.target

[Service]
Type=simple
User=pi
WorkingDirectory=/home/pi/sumo-robot-ai
Environment=PATH=/home/pi/sumo-robot-ai/sumo_robot_env/bin
ExecStart=/home/pi/sumo-robot-ai/sumo_robot_env/bin/python cloud_tinylama_server.py
Restart=always

[Install]
WantedBy=multi-user.target
EOF

# Enable and start service
sudo systemctl daemon-reload
sudo systemctl enable sumo-robot-ai
sudo systemctl start sumo-robot-ai

echo "Sumo Robot AI Server deployed on Raspberry Pi"
echo "Check status with: sudo systemctl status sumo-robot-ai"
"""
        
        with open("deploy_raspberry_pi.sh", "w") as f:
            f.write(pi_script)
        
        os.chmod("deploy_raspberry_pi.sh", 0o755)
        
        print("✓ Created Raspberry Pi deployment script")
    
    def create_local_test_script(self):
        """Create local testing script"""
        test_script = """#!/usr/bin/env python3
import requests
import json
import time

# Test the cloud server
def test_server():
    base_url = "http://localhost:5000"
    
    print("Testing Sumo Robot AI Server...")
    
    # Test health endpoint
    try:
        response = requests.get(f"{base_url}/health", timeout=5)
        if response.status_code == 200:
            print("✓ Health check passed")
            print(f"  Response: {response.json()}")
        else:
            print(f"✗ Health check failed: {response.status_code}")
            return False
    except Exception as e:
        print(f"✗ Health check error: {e}")
        return False
    
    # Test decision endpoint
    test_sensor_data = {
        "left_sensor": 0,
        "right_sensor": 0,
        "front_sensor": 1,
        "back_sensor": 0,
        "gyro": 25,
        "current_state": "search"
    }
    
    try:
        response = requests.post(
            f"{base_url}/decision",
            json=test_sensor_data,
            timeout=10
        )
        
        if response.status_code == 200:
            decision = response.json()
            print("✓ Decision endpoint working")
            print(f"  Action: {decision['action']}")
            print(f"  Motors: L={decision['left_motor']}, R={decision['right_motor']}")
            print(f"  Confidence: {decision['confidence']}")
            print(f"  Processing time: {decision['processing_time_ms']}ms")
        else:
            print(f"✗ Decision endpoint failed: {response.status_code}")
            print(f"  Response: {response.text}")
            return False
            
    except Exception as e:
        print(f"✗ Decision endpoint error: {e}")
        return False
    
    print("\\n✓ All tests passed! Server is ready for ESP32 connection.")
    return True

if __name__ == "__main__":
    test_server()
"""
        
        with open("test_server.py", "w") as f:
            f.write(test_script)
        
        os.chmod("test_server.py", 0o755)
        
        print("✓ Created local test script")
    
    def create_esp32_config(self):
        """Create ESP32 configuration file"""
        esp32_config = {
            "wifi": {
                "ssid": "YOUR_WIFI_SSID",
                "password": "YOUR_WIFI_PASSWORD"
            },
            "server": {
                "url": "http://YOUR_SERVER_IP:5000",
                "timeout_ms": 3000,
                "decision_interval_ms": 200,
                "health_check_interval_ms": 10000
            },
            "sensors": {
                "left_pin": 34,
                "right_pin": 35,
                "front_pin": 32,
                "back_pin": 33,
                "gyro_pin": 36
            },
            "motors": {
                "left_pin": 25,
                "right_pin": 26,
                "enable_pin": 27
            },
            "xmotion": {
                "uart_rx": 16,
                "uart_tx": 17,
                "baud_rate": 115200
            }
        }
        
        with open("esp32_config.json", "w") as f:
            json.dump(esp32_config, f, indent=2)
        
        print("✓ Created ESP32 configuration file")
    
    def deploy_all(self):
        """Create all deployment configurations"""
        print("Creating cloud deployment configurations...")
        print("=" * 50)
        
        self.create_requirements_file()
        self.create_dockerfile()
        self.create_heroku_config()
        self.create_aws_config()
        self.create_raspberry_pi_config()
        self.create_local_test_script()
        self.create_esp32_config()
        
        print("\n" + "=" * 50)
        print("Deployment files created successfully!")
        print("\nDeployment options:")
        print("1. Local testing: python cloud_tinylama_server.py")
        print("2. Heroku: git push heroku main")
        print("3. AWS ECS: ./deploy_aws.sh")
        print("4. Raspberry Pi: ./deploy_raspberry_pi.sh")
        print("5. Docker: docker-compose up")
        print("\nTest server: python test_server.py")
        print("\nUpdate esp32_cloud_client.ino with your server URL!")

def main():
    deployer = CloudDeployer()
    deployer.deploy_all()

if __name__ == "__main__":
    main()
