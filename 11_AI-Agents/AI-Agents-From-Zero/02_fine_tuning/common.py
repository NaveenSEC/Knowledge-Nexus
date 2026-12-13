"""Shared settings and helpers for the fine-tuning project."""
import os
from pathlib import Path

import torch
from transformers import AutoModelForCausalLM, AutoTokenizer

HERE = Path(__file__).parent
# A tiny instruction-tuned model (135 million parameters) that trains on a laptop CPU.
BASE_MODEL = os.environ.get("BASE_MODEL", "HuggingFaceTB/SmolLM2-135M-Instruct")
ADAPTER_DIR = HERE / "pirate_adapter"          # where the trained LoRA weights go
TRAIN_FILE = HERE / "data" / "train.jsonl"
TEST_FILE = HERE / "data" / "test_questions.txt"

torch.manual_seed(0)


def load_base():
    """Download (first time only, ~270 MB) and load the base model + tokenizer."""
    tokenizer = AutoTokenizer.from_pretrained(BASE_MODEL)
    model = AutoModelForCausalLM.from_pretrained(BASE_MODEL)
    return model, tokenizer


def build_prompt(tokenizer, question):
    """Wrap a question in the model's chat format."""
    messages = [{"role": "user", "content": question}]
    return tokenizer.apply_chat_template(messages, tokenize=False, add_generation_prompt=True)


def generate(model, tokenizer, question, max_new_tokens=60):
    prompt = build_prompt(tokenizer, question)
    inputs = tokenizer(prompt, return_tensors="pt", add_special_tokens=False)
    model.eval()
    with torch.no_grad():
        output = model.generate(**inputs, max_new_tokens=max_new_tokens, do_sample=False,
                                pad_token_id=tokenizer.eos_token_id)
    new_tokens = output[0][inputs["input_ids"].shape[1]:]
    return tokenizer.decode(new_tokens, skip_special_tokens=True).strip()


def test_questions():
    return [q for q in TEST_FILE.read_text().splitlines() if q.strip()]
