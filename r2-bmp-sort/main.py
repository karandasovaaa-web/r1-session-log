
import sys
import struct
import time
import argparse
import statistics


def get_hibbard_gaps(n):
    """Генерирует последовательность шагов Хиббарда (2^k - 1) по убыванию."""
    gaps = []
    k = 1
    while (2 ** k - 1) < n:
        gaps.append(2 ** k - 1)
        k += 1
    gaps.reverse()
    return gaps


def shell_sort_hibbard(keys, pixels):
    """Устойчивая сортировка Шелла с шагами Хиббарда для ключей и связанных пикселей."""

    n = len(keys)
    gaps = get_hibbard_gaps(n)


    # ДОПОЛНИТЕЛЬНОЕ ЗАДАНИЕ №3:
    # ОБЕСПЕЧЕНИЕ УСТОЙЧИВОСТИ СОРТИРОВКИ РАСШИРЕНИЕМ КЛЮЧА
    # К ОСНОВНОМУ КЛЮЧУ ДОБАВЛЯЕТСЯ ИСХОДНЫЙ ИНДЕКС ЭЛЕМЕНТА.
    # ПРИ РАВНЫХ КЛЮЧАХ СОХРАНЯЕТСЯ ПЕРВОНАЧАЛЬНЫЙ ПОРЯДОК.


    arr = [(keys[i], i, pixels[i]) for i in range(n)]

    for gap in gaps:
        for i in range(gap, n):
            temp = arr[i]
            j = i
            while j >= gap and (
                    arr[j - gap][0] > temp[0]
                    or (arr[j - gap][0] == temp[0]
                        and arr[j - gap][1] > temp[1])
            ):
                arr[j] = arr[j - gap]
                j -= gap
            arr[j] = temp

    sorted_keys = [item[0] for item in arr]
    sorted_pixels = [item[2] for item in arr]

    return sorted_keys, sorted_pixels


def read_bmp(filename):
    """Читает 24-битный несжатый BMP и возвращает заголовок, пиксели (BGR) и параметры."""

    with open(filename, 'rb') as f:
        data = f.read()


    # ДОПОЛНИТЕЛЬНОЕ ЗАДАНИЕ №4:
    # ОБРАБОТКА ПОВРЕЖДЁННЫХ ВХОДНЫХ ДАННЫХ.
    # ПРОВЕРКА СИГНАТУРЫ И МИНИМАЛЬНОГО РАЗМЕРА BMP.


    if len(data) < 54:
        raise ValueError("Файл меньше минимального размера BMP")

    if data[:2] != b'BM':
        raise ValueError("Неверная сигнатура BMP (ожидалось 'BM')")

    # Разбор полей BITMAPFILEHEADER и BITMAPINFOHEADER
    bfSize = struct.unpack_from('<I', data, 2)[0]
    bfOffBits = struct.unpack_from('<I', data, 10)[0]
    biSize = struct.unpack_from('<I', data, 14)[0]


    # ДОПОЛНИТЕЛЬНОЕ ЗАДАНИЕ №4:
    # ПРОВЕРКА ЦЕЛОСТНОСТИ ЗАГОЛОВКА DIB.


    if len(data) < 14 + biSize:
        raise ValueError("Файл усечён: не хватает заголовка DIB")

    biWidth = struct.unpack_from('<i', data, 18)[0]
    biHeight = struct.unpack_from('<i', data, 22)[0]
    biBitCount = struct.unpack_from('<H', data, 28)[0]
    biCompression = struct.unpack_from('<I', data, 30)[0]


    # ДОПОЛНИТЕЛЬНОЕ ЗАДАНИЕ №4:
    # ПРОВЕРКА КОРРЕКТНОСТИ ПАРАМЕТРОВ И ФОРМАТА BMP.

    if biWidth <= 0:
        raise ValueError("Ширина должна быть положительной")

    if biHeight == 0:
        raise ValueError("Высота не может быть нулевой")

    if biBitCount != 24:
        raise ValueError(f"Ожидался 24-битный BMP, получен {biBitCount}-битный")

    if biCompression != 0:
        raise ValueError("BMP не должен быть сжат (ожидался BI_RGB)")

    bottom_up = biHeight > 0
    height = abs(biHeight)

    # Длина строки в BMP выравнивается до кратности 4 байтам
    row_size = (biWidth * 3 + 3) & ~3
    padding = row_size - (biWidth * 3)

    required_size = bfOffBits + height * row_size


    # ДОПОЛНИТЕЛЬНОЕ ЗАДАНИЕ №4:
    # ПРОВЕРКА НАЛИЧИЯ ВСЕХ ПИКСЕЛЬНЫХ ДАННЫХ
    # И СООТВЕТСТВИЯ ЗАЯВЛЕННОГО РАЗМЕРА ФАЙЛА.


    if required_size > len(data):
        raise ValueError("BMP усечён: не хватает пиксельных данных")

    if bfSize > len(data):
        raise ValueError("Размер BMP в заголовке больше фактического файла")

    pixels = []

    for y in range(height):
        row_offset = bfOffBits + y * row_size

        for x in range(biWidth):
            idx = row_offset + x * 3
            pixels.append((data[idx], data[idx + 1], data[idx + 2]))

    header = bytearray(data[:bfOffBits])

    return header, pixels, biWidth, height, bottom_up, padding


def write_bmp(filename, header, pixels, width, height, padding):
    """Записывает пиксели в BMP-файл с восстановлением выравнивания строк."""

    if len(pixels) != width * height:
        raise ValueError("Количество пикселей не соответствует размерам изображения")

    pixel_data = bytearray()

    for y in range(height):
        row = bytearray()
        start = y * width

        for x in range(width):
            b, g, r = pixels[start + x]
            row.extend((b, g, r))

        row.extend(b"\x00" * padding)
        pixel_data.extend(row)

    output_header = bytearray(header)
    output_size = len(output_header) + len(pixel_data)

    if len(output_header) >= 6:
        struct.pack_into("<I", output_header, 2, output_size)

    if len(output_header) >= 38:
        dib_size = struct.unpack_from("<I", output_header, 14)[0]

        if dib_size >= 40:
            struct.pack_into("<I", output_header, 34, len(pixel_data))

    with open(filename, "wb") as f:
        f.write(output_header)
        f.write(pixel_data)


def read_keys(filename):
    """Читает размер N и список из N целочисленных ключей из файла."""

    with open(filename, "r", encoding="utf-8") as f:
        tokens = f.read().split()


    # ДОПОЛНИТЕЛЬНОЕ ЗАДАНИЕ №4:
    # ОБРАБОТКА ПОВРЕЖДЁННОГО ФАЙЛА КЛЮЧЕЙ.
    # ПРОВЕРКА ПУСТОГО ФАЙЛА, КОЛИЧЕСТВА ЭЛЕМЕНТОВ
    # И КОРРЕКТНОСТИ ИХ ЧИСЛОВОГО ФОРМАТА.


    if not tokens:
        raise ValueError("Файл ключей пуст")

    try:
        n = int(tokens[0])
    except ValueError as exc:
        raise ValueError("Первый токен файла ключей должен быть числом N") from exc

    if n < 0:
        raise ValueError("Количество ключей N не может быть отрицательным")

    if len(tokens) - 1 < n:
        raise ValueError(f"В файле ключей меньше {n} элементов")

    if len(tokens) - 1 > n:
        raise ValueError(f"В файле ключей больше {n} элементов")

    try:
        return [int(token) for token in tokens[1:]]
    except ValueError as exc:
        raise ValueError("Файл ключей содержит нецелочисленное значение") from exc


def main():
    parser = argparse.ArgumentParser()

    parser.add_argument("--bmp", required=True)
    parser.add_argument("--keys", required=True)
    parser.add_argument("--out", required=True)
    parser.add_argument("--bench", type=int, default=0)

    args = parser.parse_args()

    if args.bench < 0:
        print("Ошибка ввода: --bench не может быть отрицательным", file=sys.stderr)
        return 1

    try:
        header, pixels, width, height, bottom_up, padding = read_bmp(args.bmp)
        keys = read_keys(args.keys)

        if len(keys) != len(pixels):
            raise ValueError(
                f"Количество ключей ({len(keys)}) не совпадает "
                f"с количеством пикселей ({len(pixels)})"
            )

        if args.bench > 0:
            timings_ms = []

            for _ in range(args.bench):
                keys_copy = keys[:]
                pixels_copy = pixels[:]

                start = time.perf_counter()
                shell_sort_hibbard(keys_copy, pixels_copy)
                timings_ms.append((time.perf_counter() - start) * 1000)

            median_ms = statistics.median(timings_ms)
            print(f"Медиана времени сортировки: {median_ms:.3f} мс")

            return 0

        sorted_keys, sorted_pixels = shell_sort_hibbard(keys, pixels)

        write_bmp(args.out, header, sorted_pixels, width, height, padding)

        return 0


    # ДОПОЛНИТЕЛЬНОЕ ЗАДАНИЕ №4:
    # ОБРАБОТКА ОШИБОК ВХОДНЫХ ДАННЫХ.
    # ВЫВОД ПОНЯТНЫХ СООБЩЕНИЙ ВМЕСТО АВАРИЙНОГО ЗАВЕРШЕНИЯ.


    except (OSError, ValueError, struct.error, OverflowError) as exc:
        print(f"Ошибка: {exc}", file=sys.stderr)
        return 1


if __name__ == "__main__":
    sys.exit(main())
