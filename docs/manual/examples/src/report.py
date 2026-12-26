"""Print a short report for the example workspace."""
import json
from pathlib import Path


def total(items):
    return sum(item["count"] for item in items)


def report():
    directory = Path(__file__).resolve().parent.parent
    source = directory / "data" / "stock.json"
    items = json.loads(source.read_text(encoding="utf-8"))
    print("Total:", total(items))


if __name__ == "__main__":
    report()
