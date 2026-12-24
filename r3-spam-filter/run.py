import subprocess
import sys

if __name__ == "__main__":
    # Собираем команду из аргументов командной строки
    cmd = [".\\solution.exe"] + sys.argv[1:]

    try:
        # Запускаем программу
        result = subprocess.run(cmd, capture_output=True, text=True)
        print(result.stdout)
        if result.stderr:
            print(result.stderr, file=sys.stderr)
    except Exception as e:
        print(f"Ошибка при запуске: {e}")