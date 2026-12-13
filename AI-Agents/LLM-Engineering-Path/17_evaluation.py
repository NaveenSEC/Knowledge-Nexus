"""Step 17 - Evaluation: measure your LLM app with a fixed test set, not by feel.

Runs the RAG system from step 13 on data/eval_set.jsonl and reports:
  keyword accuracy (deterministic), LLM-as-judge score (1-5), and latency.
Change something (chunk size, model, prompt), re-run, and compare the CSV files.
"""
import csv
import json
import re
import time
from pathlib import Path

from llm import MODEL, ask
from rag import answer

HERE = Path(__file__).parent
cases = [json.loads(l) for l in (HERE / "data/eval_set.jsonl").read_text().splitlines() if l.strip()]
rows = []
for case in cases:
    start = time.time()
    reply, hits = answer(case["question"])
    latency = time.time() - start
    keyword_ok = all(k.lower() in reply.lower() for k in case["keywords"])
    judge = ask(f"Question: {case['question']}\nAnswer: {reply}\nExpected to mention: {case['keywords']}\n"
                "Score the answer from 1 (wrong) to 5 (correct and complete). Reply with the number only.",
                temperature=0)
    score = int(m.group()) if (m := re.search(r"[1-5]", judge)) else 0
    rows.append({"question": case["question"], "keyword_ok": keyword_ok, "judge_score": score,
                 "latency_s": round(latency, 2), "sources": ";".join(h["source"] for h in hits)})
    print(f"[{'OK' if keyword_ok else '--'}] judge {score}/5  {latency:4.1f}s  {case['question']}")

n = len(rows)
print(f"\nModel {MODEL}: keyword accuracy {sum(r['keyword_ok'] for r in rows)}/{n}, "
      f"mean judge {sum(r['judge_score'] for r in rows) / n:.1f}/5, "
      f"mean latency {sum(r['latency_s'] for r in rows) / n:.1f}s")
out = HERE / f"eval_results_{time.strftime('%Y%m%d_%H%M%S')}.csv"
with open(out, "w", newline="") as f:
    writer = csv.DictWriter(f, fieldnames=rows[0].keys())
    writer.writeheader(); writer.writerows(rows)
print(f"Saved {out.name}")
