"""Step 2: understand what the model is trained on.

Each training example = prompt + desired answer. We only want the model to
learn the ANSWER part, so prompt tokens get the label -100 ("ignore").
"""
import json

from transformers import AutoTokenizer

from common import BASE_MODEL, TRAIN_FILE, build_prompt

tokenizer = AutoTokenizer.from_pretrained(BASE_MODEL)
examples = [json.loads(line) for line in TRAIN_FILE.read_text().splitlines()]
print(f"{len(examples)} training examples. First one:\n{examples[0]}\n")

ex = examples[0]
prompt = build_prompt(tokenizer, ex["question"])
full = prompt + ex["answer"] + tokenizer.eos_token
prompt_ids = tokenizer(prompt, add_special_tokens=False)["input_ids"]
full_ids = tokenizer(full, add_special_tokens=False)["input_ids"]

print("The text the model actually sees:\n" + full)
print(f"\nTotal tokens: {len(full_ids)}  (prompt {len(prompt_ids)}, answer {len(full_ids) - len(prompt_ids)})")
print("\nFirst answer tokens, as the model splits them:")
answer_ids = full_ids[len(prompt_ids):][:12]
print([tokenizer.decode([t]) for t in answer_ids])
