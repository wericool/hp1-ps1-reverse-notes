"""Compare one native M142 route trace with the expected mirror sequence."""
import argparse
from collections import Counter
import csv
import io
from pathlib import Path
import re
import sys
import zipfile


CORRIDOR = "T1L4M002.WAD"
BOOK = "T1L1M007.WAD"
STAGES = ("Запуск сцены 31", "Вход в M117/8", "Установка бита 160 в книге",
          "Возврат в M142/8", "Управление доступно 120 обновлений после возврата")
REQUIRED = {"scene", "update", "activations", "checkpoint", "locked", "health", "bit160", "mirror_cursor"}
OPTIONAL_INTS = {"scene31_child", "return_control_updates", "actor", "key", "x", "y", "z", "gate_cursor", "cloak_timer"}
SAMPLE = re.compile(r"M142_TRACE_SAMPLE update=(\d+) scene=(\S+) activation=(\d+)")
VM_WORD = re.compile(r"VMW actor=190 word=(\d+) op=([A-F0-9]+) sp=(\d+) top=(-?\d+) pos=-?\d+,-?\d+,-?\d+")


class MirrorZones:
    """Values actually pushed by 43:14 and 43:15 and compared by 43:16."""
    def __init__(self):
        self.pairs = Counter()
        self.last = None
        self.first_equal = None
        self.first_disagreement = None
        self.last_return = None

    def read(self, stream):
        after = None
        operands = []
        for line_no, line in enumerate(stream, 1):
            if line.startswith("M142_ROUTE_RETURN "):
                returned = re.fullmatch(r"M142_ROUTE_RETURN update=(\d+) previous_step=(\d+) next_step=(\d+)", line.rstrip())
                if after is not None and returned and int(returned[1]) == after:
                    self.last_return = tuple(map(int, returned.groups()))
            elif line.startswith("M142_TRACE_SAMPLE "):
                marker = SAMPLE.fullmatch(line.rstrip())
                after = (int(marker[1]) if marker and marker[2] == CORRIDOR and marker[3] == "0" else None)
                operands.clear()
            elif after is not None and line.startswith("VMW "):
                match = VM_WORD.fullmatch(line.rstrip())
                if not match:
                    operands.clear()
                    continue
                word, op, depth, top = int(match[1]), int(match[2], 16), int(match[3]), int(match[4])
                if (word, op) == (14, 0x1C):
                    operands = [(depth, top)]
                elif (word, op) == (15, 7) and len(operands) == 1 and depth == operands[0][0] + 1:
                    operands.append((depth, top))
                elif (word, op) == (16, 0xBA) and len(operands) == 2 and depth == operands[0][0]:
                    player, mirror = (value for _, value in operands)
                    self.pairs[player, mirror] += 1
                    self.last = after, player, mirror, top, line_no
                    if self.first_disagreement is None and top != int(player != mirror):
                        self.first_disagreement = self.last
                    if self.first_equal is None and player == mirror and top == 0:
                        self.first_equal = self.last
                    operands.clear()
                else:
                    operands.clear()

    def report(self):
        if self.last_return:
            update, previous, next_step = self.last_return
            yield (f"Возврат к началу комнаты на обновлении {update}: маршрут сменил шаг "
                   f"{previous} на {next_step}.")
        if self.last is None:
            return
        after, player, mirror, top, _ = self.last
        yield (f"Проверок зон ASL: {self.pairs.total()}. Последняя после обновления {after}: "
               f"Гарри {player / 4096:g}, зеркало {mirror / 4096:g}, результат «не равно» {top}.")
        if self.first_equal:
            yield f"Первое подтверждённое равенство зон после обновления {self.first_equal[0]}."
        else:
            yield "Равенство зон среди записанных сравнений не обнаружено."
        if self.first_disagreement:
            yield f"Результат ASL расходится со сравнением операндов после обновления {self.first_disagreement[0]}."


class Comparison:
    def __init__(self):
        self.observed = {}
        self.prefix = []
        self.last = None
        self.samples = 0
        self.control_start = None
        self.approach = None
        self.shelf_key = None
        self.shelf_cloak = None
        self.door89_unlock = None
        self.door89_crossing = None
        self.partial_tail = False
        self.zones = MirrorZones()

    def mark(self, stage, row, detail):
        evidence = f"обновление {row['update']}, строка {row['line']} ({detail})"
        self.observed.setdefault(stage, evidence)
        if stage == len(self.prefix):
            self.prefix.append(evidence)

    def sample(self, row):
        prev, update = self.last, row["update"]
        if prev and (update <= prev["update"] or row["activations"] < prev["activations"]):
            raise ValueError(f"строка {row['line']}: нарушен порядок обновлений или активаций")
        phase = row["scene"], row["activations"]
        prior = (prev["scene"], prev["activations"]) if prev else None
        entrance, bit = row["checkpoint"], row["bit160"]
        if phase == (CORRIDOR, 0):
            child = row.get("scene31_child", -1)
            if child >= 0:
                self.mark(0, row, f"ActualCutScene № {child}, родитель № 191")
            if (prior == phase and row.get("kind") == "door" and row.get("actor") == 79
                    and prev.get("key") == 1 and row.get("key") == 0):
                self.approach = f"у двери № 79 ключ изменился с 1 на 0, обновление {update}"
            if (self.shelf_cloak is None and prior == phase and prev.get("cloak_timer") == 0
                    and row.get("cloak_timer", 0) > 0 and all(k in row for k in ("x", "y", "z"))
                    and (row["x"] - 116736)**2 + (row["z"] - 116736)**2 <= 1024**2
                    and abs(row["y"] - 7168) <= 1024):
                self.shelf_cloak = update
            # WAD record 88 is the DoorKey at (124928, 6144, 112640).
            # The pickup can execute during the jump, before the route target switches.
            if (self.shelf_key is None and prior == phase and prev.get("key") == 0 and row.get("key") == 1
                    and all(k in row for k in ("x", "y", "z"))
                    and (row["x"] - 124928)**2 + (row["z"] - 112640)**2 <= 1024**2
                    and abs(row["y"] - 6144) <= 1024):
                self.shelf_key = f"у ключа № 88 счётчик изменился с 0 на 1, обновление {update}, строка {row['line']}"
            # M142 record 89 shares the original LockedDoor program with 79.
            # Its first waypoint (126) is the warp destination, across the room.
            if prior == phase and row.get("kind") == "door" and row.get("actor") == 89:
                def near(r, x, z, radius):
                    return ("x" in r and "z" in r and
                            (r["x"] - x)**2 + (r["z"] - z)**2 <= radius**2)
                if (self.door89_unlock is None and prev.get("key") == 1 and row.get("key") == 0
                        and row.get("gate_cursor") == 561 and near(row, 120832, 124928, 2048)):
                    self.door89_unlock = update
                if (self.door89_crossing is None and prev.get("actor") == 89
                        and prev.get("kind") == "door" and update - prev["update"] <= 2
                        and near(prev, 120832, 124928, 3072) and near(row, 104448, 63488, 1024)):
                    self.door89_crossing = update
        if phase == (BOOK, 1):
            if prior == (CORRIDOR, 0) and entrance == 8:
                self.mark(1, row, "активация 1, вход 8")
            if prior == phase and prev["bit160"] == 0 and bit == 1:
                self.mark(2, row, "бит 160 изменился с 0 на 1 в M117")
        returned = phase == (CORRIDOR, 2) and entrance == 8 and bit == 1
        if returned and prior == (BOOK, 1):
            self.mark(3, row, "активация 2, вход 8, бит 160 установлен")
        if returned and row["locked"] == 0 and row["health"] > 0:
            if self.control_start is None or update != prev["update"] + 1:
                self.control_start = update
            # The native route measures elapsed updates even between emitted rows.
            span = row.get("return_control_updates", update - self.control_start)
            if span >= 120:
                self.mark(4, row, f"блокировка снята, длительность {span}")
        else:
            self.control_start = None
        self.last = row
        self.samples += 1

    def report(self):
        for i, stage in enumerate(STAGES):
            if i < len(self.prefix):
                yield f"[+] {stage} — {self.prefix[i]}"
            elif i in self.observed:
                yield f"[~] {stage} — отдельное наблюдение: {self.observed[i]}"
            else:
                yield f"[ ] {stage}"
        n = len(self.prefix)
        yield f"Подтверждено подряд: {n} из {len(STAGES)}."
        yield "Последний подтверждённый этап: " + (STAGES[n-1] if n else "пока ни одного.")
        if n < len(STAGES):
            yield "Первое событие без подтверждения по порядку: " + STAGES[n]
        if self.approach:
            yield "До зеркала: " + self.approach
        if self.shelf_cloak is not None:
            yield f"У объекта № 85 включился плащ, обновление {self.shelf_cloak}."
        if self.shelf_key:
            yield "На книжной полке: " + self.shelf_key
        if self.door89_unlock is not None:
            yield f"У двери № 89 потрачен ключ, обновление {self.door89_unlock}."
        if self.door89_crossing is not None:
            yield f"Через дверь № 89 достигнута точка 126, обновление {self.door89_crossing}."
        yield from self.zones.report()
        r = self.last
        yield (f"Последнее наблюдение: обновление {r['update']}, {r['scene']}, вход {r['checkpoint']}, "
               f"курсор зеркала {r['mirror_cursor']}, бит 160 = {r['bit160']}. Строк данных: {self.samples}.")
        if "scene31_child" not in r:
            yield "В старом формате отсутствует наблюдение за дочерним объектом сцены 31."
        if self.partial_tail:
            yield "Последняя строка оборвана. Учтены все предшествующие полные строки."


def compare(stream):
    reader = csv.reader(stream)
    header = next(reader, [])
    if not REQUIRED.issubset(header) or len(set(header)) != len(header):
        raise ValueError("ожидался заголовок mirror.csv с полями " + ", ".join(sorted(REQUIRED)))
    ints = (REQUIRED - {"scene"}) | OPTIONAL_INTS.intersection(header)
    result = Comparison()
    # Native mirror.csv has exactly one sample per physical line.
    for line, raw in enumerate(stream, 2):
        if not raw.endswith(("\r", "\n")):
            result.partial_tail = True
            break
        cells = next(csv.reader([raw], strict=True))
        if len(cells) != len(header):
            raise ValueError(f"строка {line}: число полей отличается от заголовка")
        row = dict(zip(header, cells))
        try:
            for name in ints:
                row[name] = int(row[name])
        except ValueError as exc:
            raise ValueError(f"строка {line}: поле {name} не содержит целое число") from exc
        if row["bit160"] not in (0, 1) or row["locked"] not in (0, 1):
            raise ValueError(f"строка {line}: некорректное значение бита или блокировки")
        result.sample(dict(row, line=line))
    if not result.samples:
        raise ValueError("в журнале нет полных наблюдений")
    return result


def read_trace(path):
    if path.is_dir():
        path = path / "mirror.csv"
    if path.suffix.lower() == ".zip":
        with zipfile.ZipFile(path) as archive:
            members = [m for m in archive.infolist() if Path(m.filename).name == "mirror.csv"]
            if len(members) != 1:
                raise ValueError("в архиве должен быть ровно один mirror.csv")
            with archive.open(members[0]) as data, io.TextIOWrapper(data, "utf-8-sig", newline="") as stream:
                result = compare(stream)
            parent = members[0].filename.rpartition("/")[0]
            for name in ("mirror-vm.log", "stdout.log"):
                name = parent + "/" + name if parent else name
                if name in archive.namelist():
                    with archive.open(name) as data, io.TextIOWrapper(data, "utf-8", errors="replace") as stream:
                        result.zones.read(stream)
                    break
            return result
    with path.open(encoding="utf-8-sig", newline="") as stream:
        result = compare(stream)
    zone_file = path.parent / "zone-words.txt"
    if not zone_file.is_file():
        zone_file = path.parent / "stdout.log"
    if path.name == "mirror.csv" and zone_file.is_file():
        with zone_file.open(encoding="utf-8", errors="replace") as stream:
            result.zones.read(stream)
    return result


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("trace", type=Path, help="mirror.csv, route output directory or trace ZIP")
    args = parser.parse_args()
    try:
        result = read_trace(args.trace)
    except (OSError, ValueError, csv.Error, zipfile.BadZipFile) as exc:
        parser.exit(2, f"{args.trace}: {exc}\n")
    for line in result.report():
        print(line)
    return 0 if len(result.prefix) == len(STAGES) else 1


if __name__ == "__main__":
    if sys.platform == "win32" and not sys.stdout.isatty():
        sys.stdout.reconfigure(encoding="utf-8")
    sys.exit(main())
