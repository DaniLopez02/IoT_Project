import serial
import json
import time
import pandas as pd
import joblib
import requests

#ThinkSpeak API 
THINGSPEAK_API_KEY = "AT61RRWY8LWUJDWJ"
THINGSPEAK_URL = "https://api.thingspeak.com/update"


last_prediction = None


pending_send = False

# Only sent the sensor data to thinkspeak if the is a change in the number o peopl in the room
def send_to_thingspeak(json_data, people_count):
    
    
    global last_prediction, pending_send

    if people_count == last_prediction and not pending_send:
        print("⚪ Same number of people and no pending send --- no sent to ThingSpeak\n")
        return

    payload = {
        "api_key": THINGSPEAK_API_KEY,
        "field1": json_data["PIR"],
        "field2": json_data["Vibration"],
        "field3": json_data["Distance"],
        "field4": json_data["Obstacle"],
        "field5": json_data["LightIntensity"],
        "field6": json_data["Obstacle2"],
        "field7": json_data["Distance2"],
        "field8": people_count
    }

    try:
        response = requests.post(THINGSPEAK_URL, data=payload)

        if response.status_code == 200 and response.text != "0":
            print("🟢 Data sent successfully:", response.text)
            pending_send = False
            last_prediction = people_count
        else:
            print("🟡 ThingSpeak ignored the send 15 seg Interval")
            pending_send = True

    except Exception as e:
        print("❌ Error sending data to ThingSpeak:", e)
        pending_send = True

    print()


def binary_distance(dist_value, threshold=33):
    
    return 1 if dist_value < threshold - 3 else 0


def process_json(input_json, threshold_distance=33):
    
    #Normalize the raw JSON :  Distance and Distance2 using threshold value
    
    if isinstance(input_json, str):
        data = json.loads(input_json)
    else:
        data = input_json.copy()

    if "Distance" in data:
        data["Distance"] = binary_distance(data["Distance"], threshold_distance)

    if "Distance2" in data:
        data["Distance2"] = binary_distance(data["Distance2"], threshold_distance)

    return data

# Predict the number of people in the room using the model
def predict_people(data_dict):
   
    COLUMNS = ["PIR", "Vibration", "Distance", "Obstacle",
               "LightIntensity", "Obstacle2", "Distance2"]

    
    for col in COLUMNS:
        if col not in data_dict:
            data_dict[col] = 0

    df = pd.DataFrame([data_dict], columns=COLUMNS)
    return int(model.predict(df)[0])



model = joblib.load('people_model.pkl')

# SERIAL PORT 
serial_port = '/dev/ttyACM0'  
baudrate = 115200

try:
    ser = serial.Serial(serial_port, baudrate, timeout=1)
    time.sleep(2)  
    print(f"Connected to {serial_port} at {baudrate} baud.\n")
except Exception as e:
    print(f"Could not open serial port: {e}")
    exit()


#main
try:
    while True:
        if ser.in_waiting:
            line = ser.readline().decode('utf-8').strip()
            if line:
                try:
                    # Normalize the data
                    processed_data = process_json(line)

                    # Predict the number of people using the model
                    people_count = predict_people(processed_data)

                    print("Processed JSON:")
                    print(json.dumps(processed_data, indent=2))
                    print(f"Estimated people count: {people_count}\n")

                    # Send data to ThingSpeak if needed
                    send_to_thingspeak(processed_data, people_count)

                except Exception as e:
                    print(f"Error processing line: {line}\n{e}")

except KeyboardInterrupt:
    print("Closing serial port...")
    ser.close()
