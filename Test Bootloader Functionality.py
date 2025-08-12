import serial
import threading
import os
import time

# Configure the serial port
SERIAL_PORT = 'COM5'  # Update this to match your setup
BAUD_RATE = 115200

def uart_read(serial_conn):
    """
    Continuously reads data from the UART and displays it.

    Args:
        serial_conn: The serial connection object.
    """
    while True:
        if serial_conn.in_waiting > 0:
            data = serial_conn.read(serial_conn.in_waiting).hex(' ')
            if data:
                print(f"\n[Received]: {data}", end='')
                print("\n")


def uart_write(serial_conn):
    """
    Continuously takes user input as hex values and sends it through UART.

    Args:
        serial_conn: The serial connection object.
    """
    # Read the bootloader binary file
    file_path = f"D:\\stm32\\BootLoader_F446\\Debug\\BootLoader_F446.bin"
    if not os.path.exists(file_path):
        raise FileNotFoundError(f"File {file_path} not found.")

    with open(file_path, "rb") as f:
        bootloader_data = f.read()

    file_length = len(bootloader_data)

    print(f"[INFO] Bootloader size: {file_length} bytes")

    while True:
        user_input = input("[Send in hex (e.g., 01 02 0A)]: ")
        print("\n")
        if user_input.lower() == 'exit':
            print("Exiting UART terminal.")
            break

        try:
            # Convert the hex string input to bytes
            data = bytes.fromhex(user_input)
            serial_conn.write(data)
            print(f"[Sent]: {data.hex(' ')}")
            print("\n")
        except ValueError:
            print("Invalid input. Please enter valid hex values separated by spaces (e.g., 01 02 0A).")

def main():
    try:
        # Open the serial connection
        with serial.Serial(SERIAL_PORT, BAUD_RATE, timeout=1) as serial_conn:
            print(f"Connected to {SERIAL_PORT} at {BAUD_RATE} baud.")
            print("Type 'exit' to close the terminal.")

            # Create and start a thread for reading data
            read_thread = threading.Thread(target=uart_read, args=(serial_conn,))
            read_thread.daemon = True  # Daemon thread will exit when the main program exits
            read_thread.start()

            # Run the write loop in the main thread
            uart_write(serial_conn)

    except serial.SerialException as e:
        print(f"Error: {e}")

if __name__ == "__main__":
    main()
