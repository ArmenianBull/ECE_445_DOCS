import subprocess
import time
import serial
import struct
import os

BAUD_RATE = 115200
UART_PORT = '/dev/serial0'
CHUNK_SIZE = 1024

def capture_and_send():
    image_path = f"/home/raspberry/Downloads/capture_{int(time.time())}.jpg"
    print("Capturing image...")
    
    try:
        subprocess.run([
            "fswebcam", 
            "-d", "/dev/video0", 
            "-r", "640x480", 
            "--scale", "640x480", 
            "--jpeg", "50", 
            "--no-banner", 
            image_path
        ], check=True)
        print(f"Saved {image_path}")
    except subprocess.CalledProcessError as e:
        print(f"Failed to capture image: {e}")
        return

    try:
        with open(image_path, 'rb') as f:
            image_data = f.read()
    except FileNotFoundError:
        print("Could not find the saved image file.")
        return

    image_size = len(image_data)
    print(f"Image size to transmit: {image_size} bytes")
    
    est_time = image_size / 11520
    print(f"Estimated transmission time: {est_time:.2f} seconds")

    try:
        uart = serial.Serial(UART_PORT, baudrate=BAUD_RATE, timeout=1)
    except serial.SerialException as e:
        print(f"Failed to open UART: {e}")
        return

    print("Sending header...")
    sync_word = b'IMGSTART'
    size_bytes = struct.pack('<I', image_size)
    
    uart.write(sync_word)
    uart.write(size_bytes)
    
    print("Transmitting data chunks...")
    for i in range(0, image_size, CHUNK_SIZE):
        chunk = image_data[i : i + CHUNK_SIZE]
        uart.write(chunk)
        
    print("Transmission complete.")
    uart.close()

if __name__ == '__main__':
    capture_and_send()