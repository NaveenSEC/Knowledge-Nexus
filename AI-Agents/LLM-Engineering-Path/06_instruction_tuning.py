"""Step 6 - Instruction tuning: why a "base" model rambles and an "instruct" model answers.

The base model only learned to continue text (step 5). Instruction tuning
(supervised fine-tuning on question -> answer pairs in a chat format) turns it
into an assistant. Same size, same architecture, different training data.
"""
from hf import BASE, INSTRUCT, chat_prompt, generate, load

questions = ["What is secure boot?", "Give me three tips for strong passwords."]

base, base_tok = load(BASE)
inst, inst_tok = load(INSTRUCT)
for q in questions:
    print(f"\n### {q}")
    print("BASE model (plain text continuation):")
    print("  ", generate(base, base_tok, q, max_new_tokens=50, chat=False)[0].replace("\n", " "))
    print("INSTRUCT model (chat format):")
    print("  ", generate(inst, inst_tok, q, max_new_tokens=50)[0].replace("\n", " "))

print("\nWhat the instruct model actually sees - the chat template:")
print(chat_prompt(inst_tok, questions[0]))
print("Instruction-tuning data is thousands of examples in exactly this format,")
print("with the answer after the assistant marker. Steps 7-9 do this on your own data.")
