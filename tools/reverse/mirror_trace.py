"""Compare one native M142 route trace with the expected mirror sequence."""
import argparse
from collections import Counter
import csv
import io
import math
from pathlib import Path
import re
import sys
import zipfile


CORRIDOR = "T1L4M002.WAD"
BOOK = "T1L1M007.WAD"
STAGES = ("Запуск сцены 31", "Вход в M117/8", "Установка бита 160 в книге",
          "Возврат в M142/8", "Управление доступно 120 обновлений после возврата")
REQUIRED = {"scene", "update", "activations", "checkpoint", "locked", "health", "bit160", "mirror_cursor"}
OPTIONAL_INTS = {"scene31_child", "return_control_updates", "actor", "key", "x", "y", "z", "gate_cursor", "cloak_timer", "step", "attempt"}
# Placed PAL LockedDoor records: interaction point, warp destination (X/Z), waypoint.
LOCKED_DOORS = {
    89: ((120832, 124928), (104448, 63488), 126),
    83: ((47104, 6144), (79872, 43008), 116),
    81: ((59392, 116736), (104448, 83968), 115),
}
CLOAKS = {85: (116736, 7168, 116736), 55: (27392, 7045, 6899), 16: (51200, 4333, 112640)}
KEYS = {82: (28672, 1442, 8192), 80: (47104, 4538, 120832)}


SAMPLE = re.compile(r"M142_TRACE_SAMPLE update=(\d+) scene=(\S+) activation=(\d+)")
VM_WORD = re.compile(r"VMW actor=190 word=(\d+) op=([A-F0-9]+) sp=(\d+) top=(-?\d+) pos=-?\d+,-?\d+,-?\d+")


class MirrorDispatch:
    """Original CutScene spawn and a progress write during first book activation."""
    def __init__(self):
        self.corridor_sample = None
        self.scene_program = False
        self.book_active = False
        self.write_line = None
        self.wrote_bit = False
        self.scene_spawn = None
        self.book_write = None

    def observe(self, line, line_no):
        if line.startswith("M142_TRACE_SAMPLE "):
            marker = SAMPLE.fullmatch(line.rstrip())
            if (marker and self.wrote_bit and marker[2] == BOOK and marker[3] == "1"
                    and self.corridor_sample is not None and int(marker[1]) == self.corridor_sample + 1):
                self.book_write = int(marker[1]), self.write_line
            self.corridor_sample = (int(marker[1]) if marker and marker[2] == CORRIDOR and marker[3] == "0" else None)
            self.scene_program = self.book_active = self.wrote_bit = False
        elif self.corridor_sample is not None:
            if line.startswith("PC_SCENE_ACTIVATED "):
                self.book_active = line.split()[1:2] == [f"filename={BOOK}"]
                self.scene_program = self.wrote_bit = False
            elif self.book_active and line.rstrip() == "PROGRESS_BIT id=160 value=1":
                self.wrote_bit, self.write_line = True, line_no
            elif not self.book_active and line.startswith("VMW "):
                # Placed PAL actor 191 carries 31 in local 0. Bank 11 word 115
                # resolves ActualCutScene (0x8A6B8), then word 117 creates it.
                if (self.scene_program and line.rstrip() ==
                        "VMW actor=191 word=117 op=D9 sp=1 top=265 pos=11501,4096,96260"):
                    self.scene_spawn = self.corridor_sample, line_no
                self.scene_program = (line.rstrip() ==
                    "VMW actor=191 word=115 op=B1 sp=3 top=566968 pos=11501,4096,96260")


class MirrorZones:
    """Values actually pushed by 43:14 and 43:15 and compared by 43:16."""
    def __init__(self):
        self.dispatch = MirrorDispatch()
        self.pairs = Counter()
        self.last = None
        self.first_equal = None
        self.first_disagreement = None
        self.last_return = None

    def read(self, stream):
        after = None
        operands = []
        for line_no, line in enumerate(stream, 1):
            self.dispatch.observe(line, line_no)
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


class WalkApproach:
    """Track only the current uninterrupted attempt at a walking waypoint."""
    def __init__(self, route):
        self.route = route
        self.step = None
        self.closest = None

    def observe(self, row, prev):
        step = row.get("step")
        segment = (step, row.get("attempt"), row["scene"], row["activations"])
        if segment != self.step:
            self.step = segment
            self.closest = None
            # The driver increments step before logging the previous goal's pose.
            return
        if (row["scene"] != CORRIDOR or row["activations"] or step is None
                or not 0 <= step < len(self.route) or row["locked"] or not prev):
            return
        kind, x, y, z = self.route[step]
        if (kind not in ("walk", "ground89") or row.get("kind") != kind
                or not all(k in row for k in ("x", "y", "z")) or abs(row["y"] - y) >= 640):
            return
        distance = math.hypot(row["x"] - x, row["z"] - z)
        if self.closest is None or distance < self.closest[0]:
            self.closest = distance, row

    def report(self):
        if self.closest:
            distance, row = self.closest
            _, x, y, z = self.route[row["step"]]
            yield (f"Шаг {row['step']}, цель ({x}, {y}, {z}). Ближайшая позиция на нужной высоте "
                   f"({row['x']}, {row['y']}, {row['z']}) на обновлении {row['update']}. "
                   f"Расстояние по горизонтали {distance:.0f}, допуск <310.")


def read_waypoints(stream):
    reader = csv.DictReader(stream)
    if not {"kind", "x", "y", "z"} <= set(reader.fieldnames or ()):
        raise ValueError("в route.csv отсутствуют тип или координаты точки")
    return [(r["kind"], int(r["x"]), int(r["y"]), int(r["z"])) for r in reader]


class Comparison:
    def __init__(self, route=()):
        self.walk = WalkApproach(route)
        self.observed = {}
        self.prefix = []
        self.last = None
        self.samples = 0
        self.control_start = None
        self.approach = None
        self.shelf_key = None
        self.key_pickups = {}
        self.door_unlocks = {}
        self.door_crossings = {}
        self.cloak_pickups = {}
        self.partial_tail = False
        self.zones = MirrorZones()

    @property
    def shelf_cloak(self):
        return self.cloak_pickups.get(85)

    @property
    def door89_unlock(self):
        return self.door_unlocks.get(89)

    @property
    def door89_crossing(self):
        return self.door_crossings.get(89)

    def mark(self, stage, row, detail):
        evidence = f"обновление {row['update']}, строка {row['line']} ({detail})"
        self.observed.setdefault(stage, evidence)
        if stage == len(self.prefix):
            self.prefix.append(evidence)

    def sample(self, row):
        prev, update = self.last, row["update"]
        if prev and (update <= prev["update"] or row["activations"] < prev["activations"]):
            raise ValueError(f"строка {row['line']}: нарушен порядок обновлений или активаций")
        self.walk.observe(row, prev)
        phase = row["scene"], row["activations"]
        prior = (prev["scene"], prev["activations"]) if prev else None
        entrance, bit = row["checkpoint"], row["bit160"]
        if phase == (CORRIDOR, 0):
            child = row.get("scene31_child", -1)
            spawn = self.zones.dispatch.scene_spawn
            if spawn and spawn[0] == update:
                self.mark(0, row, f"после замера объект 191 исполнил создание ActualCutScene, строка VM {spawn[1]}")
            if child >= 0:
                self.mark(0, row, f"ActualCutScene № {child}, родитель № 191")
            if (prior == phase and row.get("kind") == "door" and row.get("actor") == 79
                    and prev.get("key") == 1 and row.get("key") == 0):
                self.approach = f"у двери № 79 ключ изменился с 1 на 0, обновление {update}"
            if (prior == phase and update - prev["update"] <= 2 and "cloak_timer" in prev
                    and row.get("cloak_timer", 0) > prev["cloak_timer"] >= 0
                    and all(k in row for k in ("x", "y", "z"))):
                for record, (x, y, z) in CLOAKS.items():
                    if (row["x"] - x)**2 + (row["z"] - z)**2 <= 1024**2 and abs(row["y"] - y) <= 1024:
                        self.cloak_pickups.setdefault(record, update)
            # WAD record 88 is the DoorKey at (124928, 6144, 112640).
            # The pickup can execute during the jump, before the route target switches.
            if (self.shelf_key is None and prior == phase and prev.get("key") == 0 and row.get("key") == 1
                    and all(k in row for k in ("x", "y", "z"))
                    and (row["x"] - 124928)**2 + (row["z"] - 112640)**2 <= 1024**2
                    and abs(row["y"] - 6144) <= 1024):
                self.shelf_key = f"у ключа № 88 счётчик изменился с 0 на 1, обновление {update}, строка {row['line']}"
            if (prior == phase and update - prev["update"] <= 2 and prev.get("key") == 0
                    and row.get("key") == 1 and all(k in row for k in ("x", "y", "z"))):
                for record, (x, y, z) in KEYS.items():
                    if (row["x"] - x)**2 + (row["z"] - z)**2 <= 1200**2 and abs(row["y"] - y) <= 1400:
                        self.key_pickups.setdefault(record, update)
            if prior == phase and row.get("kind") == "door" and row.get("actor") in LOCKED_DOORS:
                actor = row["actor"]
                door, arrival, _ = LOCKED_DOORS[actor]
                def near(r, pos, radius):
                    return ("x" in r and "z" in r and
                            (r["x"] - pos[0])**2 + (r["z"] - pos[1])**2 <= radius**2)
                if (prev.get("key") == 1 and row.get("key") == 0 and update - prev["update"] <= 2
                        and row.get("gate_cursor") == 561 and near(row, door, 2048)):
                    self.door_unlocks.setdefault(actor, update)
                if (prev.get("actor") == actor and prev.get("kind") == "door"
                        and update - prev["update"] <= 2 and near(prev, door, 3072) and near(row, arrival, 1024)):
                    self.door_crossings.setdefault(actor, update)
        if phase == (BOOK, 1):
            if prior == (CORRIDOR, 0) and entrance == 8:
                self.mark(1, row, "активация 1, вход 8")
            write = self.zones.dispatch.book_write
            if (write and write[0] == update and prior == (CORRIDOR, 0) and entrance == 8
                    and prev["bit160"] == 0 and bit == 1):
                self.mark(2, row, f"запись бита 160 после активации M117, строка VM {write[1]}")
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
        if self.shelf_key:
            yield "На книжной полке: " + self.shelf_key
        milestones = [(u, f"У ключа № {k} инвентарь изменился с 0 до 1") for k, u in self.key_pickups.items()]
        milestones.extend((u, f"У объекта № {k} включился плащ") for k, u in self.cloak_pickups.items())
        milestones.extend((u, f"У двери № {k} потрачен ключ") for k, u in self.door_unlocks.items())
        milestones.extend((u, f"Через дверь № {k} достигнута точка {LOCKED_DOORS[k][2]}")
                          for k, u in self.door_crossings.items())
        for update, detail in sorted(milestones):
            yield f"{detail}, обновление {update}."
        yield from self.walk.report()
        yield from self.zones.report()
        r = self.last
        yield (f"Последнее наблюдение: обновление {r['update']}, {r['scene']}, вход {r['checkpoint']}, "
               f"курсор зеркала {r['mirror_cursor']}, бит 160 = {r['bit160']}. Строк данных: {self.samples}.")
        if "scene31_child" not in r:
            yield "В старом формате отсутствует наблюдение за дочерним объектом сцены 31."
        if self.partial_tail:
            yield "Последняя строка оборвана. Учтены все предшествующие полные строки."


def compare(stream, route=(), zones=None):
    reader = csv.reader(stream)
    header = next(reader, [])
    if not REQUIRED.issubset(header) or len(set(header)) != len(header):
        raise ValueError("ожидался заголовок mirror.csv с полями " + ", ".join(sorted(REQUIRED)))
    ints = (REQUIRED - {"scene"}) | OPTIONAL_INTS.intersection(header)
    result = Comparison(route)
    if zones is not None:
        result.zones = zones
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
            parent = members[0].filename.rpartition("/")[0]
            route_name = parent + "/route.csv" if parent else "route.csv"
            route = ()
            if route_name in archive.namelist():
                with archive.open(route_name) as data, io.TextIOWrapper(data, "utf-8-sig", newline="") as stream:
                    route = read_waypoints(stream)
            zones = MirrorZones()
            for name in ("mirror-vm.log", "stdout.log"):
                name = parent + "/" + name if parent else name
                if name in archive.namelist():
                    with archive.open(name) as data, io.TextIOWrapper(data, "utf-8", errors="replace") as stream:
                        zones.read(stream)
                    break
            with archive.open(members[0]) as data, io.TextIOWrapper(data, "utf-8-sig", newline="") as stream:
                return compare(stream, route, zones)
    route = ()
    route_file = path.with_name("route.csv")
    if path.name == "mirror.csv" and route_file.is_file():
        with route_file.open(encoding="utf-8-sig", newline="") as stream:
            route = read_waypoints(stream)
    zones = MirrorZones()
    if path.name == "mirror.csv":
        for name in ("zone-words.txt", "stdout.log"):
            sidecar = path.with_name(name)
            if sidecar.is_file():
                with sidecar.open(encoding="utf-8", errors="replace") as stream:
                    zones.read(stream)
                break
    with path.open(encoding="utf-8-sig", newline="") as stream:
        return compare(stream, route, zones)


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
