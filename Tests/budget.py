"""Проверка реестра до первого утверждения сумм. Запускать с Python 3."""
import csv
from collections import Counter
from pathlib import Path

LEDGER = Path(__file__).resolve().parents[1] / "Docs" / "Budget_Ledger.csv"
LIMIT = 1_000_000
CATEGORIES = {
    "Разработка": 440_000, "3D": 165_000, "Звук": 85_000, "Тестирование": 65_000,
    "Инструменты": 45_000, "Бренд": 75_000, "Сопровождение": 25_000, "Резерв": 100_000,
}
GATES = {
    "G0": 50_000, "G1": 100_000, "G2": 150_000, "G3": 350_000,
    "G4": 180_000, "G5": 70_000, "Резерв": 100_000,
}
TASKS = {"AUDIT-01", "PROD-01", "STORY-01", "ART-01", "AI-01", "BUILD-01",
         "LOOP-01", "HUD-01", "QA-01"}


def check(rows):
    seen = set()
    by_category, by_gate = Counter(), Counter()
    for row in rows:
        task = row["task_id"]
        if task in seen or task not in TASKS:
            raise ValueError(f"Повтор или неизвестная задача {task}")
        seen.add(task)
        amount = int(row["estimated_virtual_usd"])
        if amount <= 0 or not row["owner"] or not row["status"] or not row["evidence"]:
            raise ValueError(f"{task} — неполная строка или неверная оценка")
        for field in ("approved_virtual_usd", "actual_virtual_usd", "real_usd"):
            if int(row[field]) != 0:
                raise ValueError(f"{task} — нет согласования для {field}")
        by_gate[row["milestone"]] += amount
        by_category[row["category"]] += amount
    if seen != TASKS:
        raise ValueError(f"Пропущены {sorted(TASKS - seen)}")

    total = sum(by_gate.values())
    for limits, plan in ((GATES, by_gate), (CATEGORIES, by_category)):
        if sum(limits.values()) != LIMIT or limits["Резерв"] != 100_000:
            raise ValueError("Нарушен лимит проекта или резерв")
        for key, amount in plan.items():
            if key == "Резерв" or amount > limits.get(key, 0):
                raise ValueError(f"Недопустимая статья или превышение лимита — {key}")
        if sum(limits[k] - plan[k] for k in limits) != LIMIT - total:
            raise ValueError("Расхождение остатков по статьям и этапам")
    return by_gate, by_category


if __name__ == "__main__":
    with LEDGER.open(encoding="utf-8-sig", newline="") as ledger:
        gates, categories = check(csv.DictReader(ledger))
    for limits, plan in ((GATES, gates), (CATEGORIES, categories)):
        print("Группа | лимит | оценки | вне оценок")
        for key, cap in limits.items():
            print(f"{key} | {cap} | {plan[key]} | {cap - plan[key]}")
    estimated = sum(gates.values())
    print(f"PASS — задач {len(TASKS)}, оценки {estimated}, вне оценок {LIMIT - estimated}, "
          f"без резерва {LIMIT - estimated - GATES['Резерв']}")
    print(f"Утверждено 0, списано 0, остаток {LIMIT}, реальные расходы 0 USD")
