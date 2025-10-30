# import serial


# HEADER = 0xAA
# TERMINATOR = 0x55

# CMD_ECHO = 1
# CMD_ALL_ON = 2
# CMD_ALL_OFF = 3
# CMD_LED_SET = 4
# CMD_GET_STATUS = 5


# PORT = "COM12"
# BAUD = 38400

# # === Формирование пакета ===
# def make_packet(cmd, data=None):
#     if data is None:
#         data = []
    
#     if len(data) == 0:
#         data = [0]
#     size = 5 + len(data)
#     packet = [HEADER, size, 1, cmd] + data + [TERMINATOR]
#     return bytes(packet)

# # Отправка пакета 
# def send_packet(ser, cmd, data=None):
#     pkt = make_packet(cmd, data)
#     ser.write(pkt)
#     print(f"📤 Отправлено: {list(pkt)}")

# # Чтение ответа
# def read_packet(ser):
#     header = ser.read(1)
#     if not header or header[0] != HEADER:
#         return None
#     length_byte = ser.read(1)
#     if not length_byte:
#         return None
#     length = length_byte[0]
#     rest = ser.read(length - 2)
#     if len(rest) != length - 2:
#         return None
#     packet = [HEADER, length] + list(rest)
#     if packet[-1] != TERMINATOR:
#         return None
#     return packet

# # Разбор статуса
# def parse_status(packet):
#     if packet and len(packet) == 6 and packet[3] == CMD_GET_STATUS:
#         status = packet[4]
#         print("📊 Статус светодиодов:")
#         for i in range(8):
#             state = (status >> i) & 1
#             print(f" LED{i}: {'ON' if state else 'OFF'}")
#     else:
#         print("⚠️ Некорректный ответ:", packet)


# def main():
#     ser = serial.Serial(PORT, BAUD, timeout=1)
#     print(f"✅ Подключено к {PORT}")

#     try:
#         while True:
#             print("\nВыбери команду:")
#             print("1 — Включить все светодиоды")
#             print("2 — Выключить все светодиоды")
#             print("3 — Установить отдельный светодиод")
#             print("4 — Получить статус светодиодов")
#             print("0 — Выход")

#             choice = input("➡️ Ввод: ").strip()

#             if choice == "0":
#                 print("👋 Завершение работы.")
#                 break

#             elif choice == "1":
#                 send_packet(ser, CMD_ALL_ON)
#                 response = read_packet(ser)
#                 print(f"📥 Ответ: {response}")

#             elif choice == "2":
#                 send_packet(ser, CMD_ALL_OFF)
#                 response = read_packet(ser)
#                 print(f"📥 Ответ: {response}")

#             elif choice == "3":
#                 num = int(input("Введите номер светодиода (0–7): "))
#                 state = int(input("1 — включить, 0 — выключить: "))
#                 send_packet(ser, CMD_LED_SET, [num, state])
#                 response = read_packet(ser)
#                 print(f"📥 Ответ: {response}")

#             elif choice == "4":
#                 send_packet(ser, CMD_GET_STATUS)
#                 response = read_packet(ser)
#                 print(f"📥 Ответ: {response}")
#                 parse_status(response)

#             else:
#                 print("❌ Неизвестная команда.")

#     finally:
#         ser.close()

# if __name__ == "__main__":
#     main()

