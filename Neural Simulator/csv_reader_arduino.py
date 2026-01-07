import numpy as np
import pandas as pd
import serial
import time

def get_volume(array_v, value_v):
    idx = (np.abs(array_v - value_v)).argmin()
    return idx

def get_nearest_row(array_p, array_v, array_c, value_p, value_v, value_c):
    idx = (np.abs(array_p - value_p) + np.abs(array_v - value_v + np.abs(array_c - value_c))).argmin()
    return idx

outputs_all = []

# Load the neural simulator CSV file
df = pd.read_csv('Mechanical Model/neural_circuit_4.csv')
df = pd.read_csv('neural_circuit_4.csv')

# Extract columns
PMC_FR = df['PMC_FR'].values
VOL_N = df['VOL_N'].values
SPN_P = df['SPN_P'].values
PEL_FR = df['PEL_FR'].values

# start from 11422
PMC_FR = PMC_FR[11400:] / 18
VOL_N = VOL_N[11400:]
SPN_P = SPN_P[11400:]
PEL_FR = PEL_FR[11400:]

void_idx = np.where(PMC_FR >= 15)[0][0]
print(void_idx)

# Initialize mechanical model variables
mech_volume = 0.0
mech_pressure = 0.0
mech_pelvic = 0.0
last_idx = 0

# Initialize Arduino communication
arduino = serial.Serial('COM5', 9600)  # Replace with the correct port
time.sleep(2)  # Wait for connection to establish

# Simulation variables
total_steps = len(VOL_N)

print("Starting Neural Model Control...")

while last_idx < total_steps:

    # Get the index of the current volume from the mechanical model for the neural model and check for voiding
    if last_idx > void_idx:
        idx = get_nearest_row(SPN_P[last_idx:], VOL_N[last_idx:], PEL_FR[last_idx:], mech_pressure, mech_volume, mech_pelvic)
    elif last_idx > 0:
        idx = get_nearest_row(SPN_P[last_idx:void_idx], VOL_N[last_idx:void_idx], PEL_FR[last_idx:void_idx], mech_pressure, mech_volume, mech_pelvic)
        # idx = get_volume(VOL_N[last_idx:], mech_volume)
    else:
        idx = 0

    # Get the target values from the CSV
    target_volume = VOL_N[idx]
    target_pmc = PMC_FR[idx]
    target_spn_p = SPN_P[idx]

    # Send the target values to Arduino 2
    arduino.write(f"{target_volume},{target_pmc},{target_spn_p}\n".encode())
    print(f"Sent: VOL_N={target_volume}, PMC_FR={target_pmc}, SPN_P={target_spn_p}")

    # Wait for feedback from Arduino
    if arduino.in_waiting > 0:
        feedback = arduino.readline().decode().strip()
        try:
            mech_volume, mech_pressure, mech_pelvic = map(float, feedback.split(','))
            print(f"Received: Volume={mech_volume}, Pressure={mech_pressure}, Pelvic FR={mech_pelvic}")
            outputs_all.append(mech_volume, mech_pressure, mech_pelvic)

            # Save outputs to a CSV file
            output_df = pd.DataFrame(outputs_all, columns=['Volume', 'Pressure', 'Pelvic FR'])
            output_df.to_csv('outputs.csv', index=False)

        except ValueError:
            print(f"Invalid feedback: {feedback}")

    # Advance to the next step (ensures right direction)
    last_idx = idx + 1

    time.sleep(0.1)  # Adjust delay as needed

print("Simulation complete.")
