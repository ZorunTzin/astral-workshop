"""Install or audit the curated spell ailment bonuses in both Excel trees.

Run from the project root with --apply to write, or with --check to verify.
Use --list to print the item names and bonuses.
"""
import argparse
import csv
import io
from pathlib import Path

# These are fixed properties of individual pieces. Keep all existing set
# thresholds and rolls intact. Favor early gear, defensive and utility pieces.
# Each pair is encoded in the low/high byte of an existing ws-tree layer.
LAYERS = (7, 8, 11, 12)
BONUSES = ("Ignite", "Shock", "Frostbite", "Destabilize",
           "Decay", "Fracture", "Ailment Damage", "Reaction Damage")
ITEMS = {
    "uniqueitems": [
        ("The Salamander", "Ignite", 4), ("Nokozan Relic", "Ignite", 2),
        ("Spire of Lazarus", "Shock", 3), ("Wisp Projector", "Shock", 2),
        ("Iceblink", "Frostbite", 3), ("Asheara's Slippers", "Frostbite", 2),
        ("Gravenspine", "Destabilize", 4), ("Entropy Locket", "Destabilize", 3),
        ("Wormskull", "Decay", 3), ("Gloom's Trap", "Decay", 3),
        ("Rockfleece", "Fracture", 4), ("Touch of Evil", "Fracture", 4),
        ("Skull Collector", "Ailment Damage", 12), ("Weakling's Whimper", "Ailment Damage", 8),
        ("The Iron Jang Bong", "Reaction Damage", 10), ("Utterance of Power", "Reaction Damage", 12),
    ],
    "setitems": [
        ("Summer Flame", "Ignite", 3), ("Spring Dawning", "Shock", 3),
        ("Winter's Heart", "Frostbite", 3), ("Grimlock's Wand", "Destabilize", 4),
        ("Autumn's Decay", "Decay", 3), ("Animal Kinship", "Fracture", 4),
        ("Temptation's Death", "Ailment Damage", 10), ("Between Fire and Ice", "Reaction Damage", 12),
    ],
}


def read(path):
    with path.open(encoding="utf-8-sig", newline="") as file:
        reader = csv.DictReader(file, delimiter="\t")
        return reader.fieldnames, list(reader)


def encode(name, amount):
    index = BONUSES.index(name)
    if not 0 < amount <= (4 if index < 6 else 12):
        raise ValueError(f"{name} out of range: {amount}")
    return LAYERS[index // 2], amount << (8 * (index % 2))


def check_encoding(folder):
    _, stats = read(folder / "itemstatcost.txt")
    _, props = read(folder / "properties.txt")
    stat, = (r for r in stats if r["*ID"] == "251")
    prop, = (r for r in props if r["code"] == "ws-tree")
    if not (prop["func1"] == "22" and prop["stat1"] == stat["Stat"] == "ws_tree_channel"
            and stat["Save Bits"] == stat["Send Bits"] == "16"
            and stat["Save Param Bits"] == stat["Send Param Bits"] == "4"
            and stat["Save Add"] == "0" and not stat["descstrpos"]):
        raise ValueError(f"Incompatible ws-tree encoding in {folder}")


def updated(path):
    table = path.stem
    header, rows = read(path)
    slots = range(1, 13 if table == "uniqueitems" else 10)
    targets = {name: encode(bonus, amount) for name, bonus, amount in ITEMS[table]}
    if len(targets) != len(ITEMS[table]) or {b for _, b, _ in ITEMS[table]} != set(BONUSES):
        raise ValueError(f"Duplicate item or missing bonus in {table}")
    found = set()
    for row in rows:
        name = row["index"]
        existing = [i for i in slots if row[f"prop{i}"] == "ws-tree"
                    and int(row[f"par{i}"] or 0) in LAYERS]
        if name not in targets:
            if existing:
                raise ValueError(f"Unexpected ailment layer on {name} in {path}")
            continue
        if name in found or row["disabled"] == "1" or row["spawnable"] != "1":
            raise ValueError(f"Duplicate or inactive item {name} in {path}")
        found.add(name)
        layer, value = targets[name]
        expected = ("ws-tree", str(layer), str(value), str(value))

        def fields(slot):
            return tuple(f"{k}{slot}" for k in ("prop", "par", "min", "max"))

        if existing:
            if len(existing) != 1 or tuple(row[k] for k in fields(existing[0])) != expected:
                raise ValueError(f"Conflicting bonus on {name} in {path}")
        else:
            slot = next((i for i in slots if not row[f"prop{i}"]), None)
            if slot is None or any(row[k] for k in fields(slot)):
                raise ValueError(f"No free property on {name} in {path}")
            row.update(zip(fields(slot), expected))
    if targets.keys() != found:
        raise ValueError(f"Missing items in {path}: {targets.keys() - found}")
    out = io.StringIO(newline="")
    writer = csv.DictWriter(out, header, delimiter="\t", lineterminator="\r\n")
    writer.writeheader()
    writer.writerows(rows)
    return out.getvalue().encode("utf-8")


def run(root, apply=False):
    # Even sixteen copies of the strongest gear roll and a fully allocated
    # Astral path must not carry a low-byte bonus into its neighbor.
    for index, bonus in enumerate(BONUSES):
        highest = max(v for items in ITEMS.values() for _, b, v in items if b == bonus)
        total = highest * 16 + (8 if index < 6 else 15)
        if total > 255:
            raise ValueError(f"{bonus} cannot fit in one byte")
    excel = root / "data/global/excel"
    outputs = {}
    for folder in (excel, excel / "base"):
        check_encoding(folder)
        for table in ITEMS:
            path = folder / (table + ".txt")
            outputs[path] = updated(path)
            if outputs[path] != outputs[excel / path.name]:
                raise ValueError(f"Excel copies differ for {path.name}")
    for path, data in outputs.items():
        if path.read_bytes() == data:
            continue
        if not apply:
            raise ValueError(f"Missing bonuses in {path}, use --apply")
        path.write_bytes(data)
    print("PASS 16 uniques and 8 set pieces, both Excel copies, all eight bonuses.")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("root", type=Path, default=Path.cwd(), nargs="?")
    mode = parser.add_mutually_exclusive_group()
    mode.add_argument("--apply", action="store_true")
    mode.add_argument("--check", action="store_true")
    parser.add_argument("--list", action="store_true")
    args = parser.parse_args()
    run(args.root, args.apply)
    if args.list:
        for table, rows in ITEMS.items():
            for name, bonus, amount in rows:
                suffix = " chance with spells" if BONUSES.index(bonus) < 6 else ""
                print(f"{table}\t{name}\t+{amount}% {bonus}{suffix}")
