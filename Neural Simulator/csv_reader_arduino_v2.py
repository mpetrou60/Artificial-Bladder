import numpy as np
import pandas as pd
import serial
import time

save_p = []

# Load the neural simulator CSV file
df = pd.read_csv('Mechanical Model/neural_circuit_4.csv')

# Extract columns
PMC_FR = df['PMC_FR'].values
VOL_N = df['VOL_N'].values
SPN_P = df['SPN_P'].values


# start from 11422
PMC_FR = PMC_FR[11400:] / 18
VOL_N = VOL_N[11400:]
SPN_P = SPN_P[11400:]

# Initialize Arduino communication
arduino = serial.Serial('COM5', 9600)  # Replace with the correct port
time.sleep(2)  # Wait for connection to establish

# Simulation variables
current_step = 0
total_steps = len(VOL_N)

print("Starting Neural Model Control...")

while current_step < total_steps:
    # Get the target values from the CSV
    target_volume = VOL_N[current_step]
    target_pmc = PMC_FR[current_step]
    target_spn_p = SPN_P[current_step]

    # Send the target values to Arduino 2
    arduino.write(f"{target_volume},{target_pmc},{target_spn_p}\n".encode())
    print(f"Sent: VOL_N={target_volume}, PMC_FR={target_pmc}, SPN_P={target_spn_p}")

    # Wait for feedback from Arduino
    if arduino.in_waiting > 0:
        feedback = arduino.readline().decode().strip()
        try:
            mech_volume, mech_pressure = map(float, feedback.split(','))
            print(f"Received: Volume={mech_volume}, Pressure={mech_pressure}")
            save_p.append(mech_pressure)
            # Save outputs to a CSV file
            output_df = pd.DataFrame(save_p, columns=['Pressure'])
            output_df.to_csv('outputs.csv', index=False)
        except ValueError:
            print(f"Invalid feedback: {feedback}")

    # Advance to the next step
    current_step += 50
    time.sleep(0.1)  # Adjust delay as needed

print("Simulation complete.")

# np.savetxt('data_log.csv', np.array(save_p), delimiter=',')
