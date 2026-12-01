"""Check the PAL post-mirror route and original troll-chase start in one native run."""
import argparse
from contextlib import ExitStack
import csv
import io
from pathlib import Path
import re
import sys
import zipfile


CORRIDOR = "T1L4M002.WAD"
TOILETS = "T1L4M004.WAD"
WITNESS = re.compile(r"VMW actor=21 word=(314|316|317) op=(\w+) sp=\d+ top=(-?\d+) pos=")


def compare(corridor, chase, log):
    previous = None
    request = None
    for row in csv.DictReader(corridor):
        if previous is None and (row["scene"], row["checkpoint"], row["bit160"]) != (CORRIDOR, "8", "1"):
            raise ValueError("ожидался вход M142/8 после зеркала")
        if (row["scene"], row["activations"], row["actor"], row["request"], row["checkpoint"],
                row["bit160"], row["kind"]) == (CORRIDOR, "0", "139", "144", "5", "1", "chase_entry"):
            request = int(row["update"])
        previous = row
    if request is None:
        raise ValueError("в M142 не зарегистрирован запрос двери 139 на M144/5")

    activation = False
    marker = None
    first_render = None
    script_step = 0
    write_after = None
    for line in log:
        if line.startswith("PC_SCENE_ACTIVATED "):
            activation = line.split()[1] == f"filename={TOILETS}"
            marker = None
            script_step = 0
        elif activation and line.startswith("SOURCE_CPU_BOOTSTRAP_RENDER "):
            fields = dict(part.split("=", 1) for part in line.split()[1:] if "=" in part)
            if fields.get("scene") == TOILETS and fields.get("actor_loop_fabricated") == "0" and first_render is None:
                first_render = int(fields["ordinal"])
        elif line.startswith("M142_TRACE_SAMPLE "):
            fields = dict(part.split("=", 1) for part in line.split()[1:])
            marker = int(fields["update"]) if activation and fields["scene"] == TOILETS and fields["activation"] == "1" else None
            script_step = 0
        elif marker is not None:
            word = WITNESS.match(line)
            if word and (word[1], word[2]) == ("314", "45") and word[3] == str(40 * 4096):
                script_step = 1
            elif word and (word[1], word[2]) == ("316", "44") and word[3] == "4096" and script_step == 1:
                script_step = 2
            elif line.startswith("PROGRESS_SCALAR id=40 value=1 cursor=317 ") and script_step == 2:
                script_step = 3
            elif word and (word[1], word[2]) == ("317", "175") and script_step == 3:
                write_after = marker
                script_step = 0
            elif line.startswith(("VMW ", "PROGRESS_SCALAR ")):
                script_step = 0

    first = start = last = None
    previous_state = None
    consumers = (("chase_cursor", 767, 773), ("camera_cursor", 979, 985), ("hub_cursor", 1216, 1222))
    waiting, running = set(), set()
    for row in csv.DictReader(chase):
        update = int(row["update"])
        if last is not None and not 0 < update - last <= 2:
            raise ValueError("нарушена последовательность обновлений M144")
        if row["bit160"] != "1" or row["entrance"] != "5":
            raise ValueError("в M144 изменился вход или отсутствует бит зеркала")
        if first is None:
            # Input can be sampled every other update. The renderer records
            # the first actual scene frame even if the first input is later.
            first = update - int(row["scene_update"]) + 1
            if (first_render != first or not 1 <= int(row["scene_update"]) <= 2
                    or first <= request or row["scalar40"] != "0"):
                raise ValueError("нет первого обновления M144 с исходным состоянием погони")
        for name, wait_word, first_running_word in consumers:
            pc = int(row[name])
            if row["scalar40"] == "0" and pc == wait_word:
                waiting.add(name)
            if row["scalar40"] == "1" and name in waiting and pc >= first_running_word:
                running.add(name)
        if previous_state == "0" and row["scalar40"] == "1" and write_after == last:
            start = update
        if start is not None and row["scalar40"] != "1":
            raise ValueError("состояние погони изменилось до окончания проверки")
        previous_state, last = row["scalar40"], update
    if first is None:
        raise ValueError("нет наблюдений M144")
    if start is None:
        raise ValueError("нет подтверждённой записи 1 актором 21 в переменную 40")
    if len(running) != len(consumers):
        raise ValueError("не все три скрипта M144 вышли из ожидания переменной 40")
    if last - start < 120:
        raise ValueError("пока нет 120 последующих обновлений погони")
    return request, first, start, last


def check(path):
    with ExitStack() as stack:
        if path.is_dir():
            def open_text(name):
                return stack.enter_context((path / name).open(encoding="utf-8-sig"))
            log = "chase-vm.txt" if (path / "chase-vm.txt").is_file() else "stdout.log"
        else:
            archive = stack.enter_context(zipfile.ZipFile(path))
            def open_text(name):
                return stack.enter_context(io.TextIOWrapper(archive.open(name), encoding="utf-8-sig"))
            log = "chase-vm.txt"
        return compare(open_text("mirror.csv"), open_text("chase.csv"), open_text(log))


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("run", type=Path)
    try:
        request, entered, started, last = check(parser.parse_args().run)
    except (OSError, ValueError, KeyError, zipfile.BadZipFile) as exc:
        sys.exit(str(exc))
    print(f"M142 -> M144/5 request={request} entry={entered} scalar40_write={started} last={last}")
