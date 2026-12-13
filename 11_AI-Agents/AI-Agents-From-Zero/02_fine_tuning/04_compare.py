"""Step 4: compare the base model and the fine-tuned model on NEW questions.

None of these questions were in the training data. If fine-tuning worked,
the new model talks like a pirate on topics it never saw.
"""
from peft import PeftModel

from common import ADAPTER_DIR, generate, load_base, test_questions

base, tokenizer = load_base()
questions = test_questions()
base_answers = [generate(base, tokenizer, q) for q in questions]

tuned = PeftModel.from_pretrained(base, ADAPTER_DIR)     # base + LoRA adapter
tuned_answers = [generate(tuned, tokenizer, q) for q in questions]

for q, b, t in zip(questions, base_answers, tuned_answers):
    print(f"\nQ: {q}\n  base : {b}\n  tuned: {t}")


def pirate_rate(answers):
    return sum(a.lower().startswith("arr") for a in answers) / len(answers)


print(f"\nAnswers starting with 'Arr': base {pirate_rate(base_answers):.0%}, "
      f"fine-tuned {pirate_rate(tuned_answers):.0%}")
