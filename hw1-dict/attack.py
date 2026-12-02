import sys


def generate(n, filename):
    # Байты, которые дают одинаковый хеш
    a = bytes.fromhex("5601c3a9")
    b = bytes.fromhex("519be38a")

    with open(filename, "wb") as f:  # Открываем в бинарном режиме!
        for i in range(n):
            # Склеиваем байты
            parts = [a] * (i + 1) + [b] * (n - i)
            key = b"".join(parts)

            # Записываем команду INSERT и ключ
            f.write(b"INSERT ")
            f.write(key)
            f.write(b" 1\n")


if __name__ == "__main__":
    n = int(sys.argv[1]) if len(sys.argv) > 1 else 10000
    generate(n, "attack_input_bytes.txt")
    print(f"Сгенерировано {n} команд INSERT с байтовыми ключами в attack_input_bytes.txt")