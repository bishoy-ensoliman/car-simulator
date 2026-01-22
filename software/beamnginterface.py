import socket
import struct
import serial
import time

def write_to_arduino(arduino, x):
    arduino.write(bytes(x, 'utf-8'))


with serial.Serial(port='COM4', baudrate=115200, timeout=0.1) as arduino_serial, socket.socket(socket.AF_INET, socket.SOCK_DGRAM) as sock:
    sock.bind(('127.0.0.1', 4444))
    last_time = 0
    while True:
        data = sock.recv(96)
        #print(len(data))
        outsim_pack = struct.unpack('I4sH2cfffffffIIfff16s16si', data)
        #print(outsim_pack)
        speed = round(outsim_pack[5] *3.6)
        rpm = round(outsim_pack[6])
        current_time = time.time() * 1000
        if current_time - last_time > 200:
            print('SPEED:' + str(speed) + ',RPM:' + str(rpm) + '###')
            write_to_arduino(arduino_serial, 'SPEED:' + str(speed) + ',RPM:' + str(rpm) + '###')
            last_time = current_time
        #time.sleep(0.25)