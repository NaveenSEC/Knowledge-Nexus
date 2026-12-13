"""Step 1: load a small open model and see how it answers BEFORE fine-tuning."""
from common import BASE_MODEL, generate, load_base, test_questions

print(f"Loading {BASE_MODEL} (first run downloads it)...")
model, tokenizer = load_base()
n_params = sum(p.numel() for p in model.parameters())
print(f"Model has {n_params / 1e6:.0f} million parameters\n")

for q in test_questions()[:3]:
    print("Q:", q)
    print("A:", generate(model, tokenizer, q), "\n")
