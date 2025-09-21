#!/usr/bin/env python3
"""
Find Server IP Address for ESP32 Connection
Helps you find the correct IP address to use in your ESP32 code
"""

import socket
import subprocess
import platform
import json

def get_local_ip():
    """Get the local IP address of this machine"""
    try:
        # Connect to a remote address to determine local IP
        s = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
        s.connect(("8.8.8.8", 80))
        local_ip = s.getsockname()[0]
        s.close()
        return local_ip
    except Exception as e:
        print(f"Error getting local IP: {e}")
        return None

def get_network_info():
    """Get detailed network information"""
    system = platform.system().lower()
    
    if system == "windows":
        try:
            result = subprocess.run(['ipconfig'], capture_output=True, text=True)
            return result.stdout
        except Exception as e:
            print(f"Error running ipconfig: {e}")
            return None
    elif system in ["linux", "darwin"]:  # Linux or macOS
        try:
            result = subprocess.run(['ifconfig'], capture_output=True, text=True)
            return result.stdout
        except Exception as e:
            print(f"Error running ifconfig: {e}")
            return None
    else:
        print(f"Unsupported operating system: {system}")
        return None

def find_wifi_ips():
    """Find IP addresses on WiFi interfaces"""
    network_info = get_network_info()
    if not network_info:
        return []
    
    wifi_ips = []
    lines = network_info.split('\n')
    
    for i, line in enumerate(lines):
        line_lower = line.lower()
        if 'wireless' in line_lower or 'wifi' in line_lower or 'wlan' in line_lower:
            # Look for IP address in nearby lines
            for j in range(max(0, i-5), min(len(lines), i+5)):
                if 'ipv4' in lines[j].lower() or 'inet ' in lines[j].lower():
                    # Extract IP address
                    words = lines[j].split()
                    for word in words:
                        if '.' in word and word.count('.') == 3:
                            try:
                                # Validate IP address
                                parts = word.split('.')
                                if all(0 <= int(part) <= 255 for part in parts):
                                    wifi_ips.append(word)
                            except ValueError:
                                continue
    
    return wifi_ips

def create_esp32_config(server_ip, port=5000):
    """Create ESP32 configuration with the correct server IP"""
    config = {
        "server_url": f"http://{server_ip}:{port}",
        "decision_endpoint": "/decision",
        "health_endpoint": "/health",
        "port": port
    }
    
    # Create Arduino code snippet
    arduino_code = f"""// Update this in your esp32_advanced_client.ino file
const char* server_url = "http://{server_ip}:{port}";
const char* decision_endpoint = "/decision";
const char* health_endpoint = "/health";"""
    
    return config, arduino_code

def main():
    print("🔍 Finding Server IP Address for ESP32 Connection")
    print("=" * 50)
    
    # Get local IP
    local_ip = get_local_ip()
    if local_ip:
        print(f"✅ Local IP Address: {local_ip}")
    else:
        print("❌ Could not determine local IP address")
        return
    
    # Find WiFi IPs
    wifi_ips = find_wifi_ips()
    if wifi_ips:
        print(f"📶 WiFi IP Addresses found: {', '.join(wifi_ips)}")
    else:
        print("⚠️  No specific WiFi IPs found, using local IP")
    
    # Recommend the best IP
    recommended_ip = local_ip
    if wifi_ips:
        # Prefer WiFi IPs that start with 192.168 or 10.0
        for ip in wifi_ips:
            if ip.startswith(('192.168', '10.0')):
                recommended_ip = ip
                break
    
    print(f"\n🎯 Recommended Server IP: {recommended_ip}")
    
    # Create configuration
    config, arduino_code = create_esp32_config(recommended_ip)
    
    print(f"\n📝 ESP32 Configuration:")
    print("-" * 30)
    print(arduino_code)
    
    # Save configuration
    with open("esp32_server_config.json", "w") as f:
        json.dump(config, f, indent=2)
    
    print(f"\n💾 Configuration saved to: esp32_server_config.json")
    
    print(f"\n🚀 Next Steps:")
    print("1. Update your esp32_advanced_client.ino with the IP above")
    print("2. Start the cloud server: python advanced_sumo_ai_server.py")
    print("3. Upload the ESP32 code")
    print("4. Test the connection!")
    
    print(f"\n🔧 Server Commands:")
    print(f"Start server: python advanced_sumo_ai_server.py")
    print(f"Test server: curl http://{recommended_ip}:5000/health")
    print(f"Test decision: curl -X POST http://{recommended_ip}:5000/test")

if __name__ == "__main__":
    main()
