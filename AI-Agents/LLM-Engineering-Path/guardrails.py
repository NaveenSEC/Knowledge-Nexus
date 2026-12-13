"""Shared guardrails: checks on what goes INTO and comes OUT OF the model."""
import re

from pydantic import BaseModel, Field, ValidationError

from llm import chat

INJECTION = [r"ignore (all |any )?(previous|prior|above) instructions", r"you are now", r"system prompt",
             r"developer mode", r"reveal .*(key|password|secret)"]
PII = {"email": r"[\w.+-]+@[\w-]+\.[\w.]+", "phone": r"(?<!\d)(\+91[\s-]?)?[6-9]\d{9}(?!\d)",
       "aadhaar-like": r"(?<!\d)\d{4}\s?\d{4}\s?\d{4}(?!\d)"}
ALLOWED_TOPICS = "automotive security, cryptography, embedded systems, AI/LLMs, operating systems, networking"


class Verdict(BaseModel):
    allowed: bool
    reason: str = ""


def redact(text):
    for name, pattern in PII.items():
        text = re.sub(pattern, f"[{name.upper()} REMOVED]", text)
    return text


def check_input(text):
    for p in INJECTION:
        if re.search(p, text, re.I):
            return Verdict(allowed=False, reason="possible prompt injection")
    raw = chat([{"role": "system", "content": f"Is this question on-topic for: {ALLOWED_TOPICS}? "
                 'Reply ONLY with JSON: {"allowed": true|false, "reason": "..."}'},
                {"role": "user", "content": text}], temperature=0, json_mode=True)
    try:
        return Verdict.model_validate_json(raw)
    except ValidationError:
        return Verdict(allowed=False, reason="topic check returned invalid output")


class Answer(BaseModel):
    answer: str = Field(min_length=1, max_length=1500)
    confidence: float = Field(ge=0, le=1)


def structured_answer(question, retries=2):
    """Ask for JSON that must match the Answer schema; retry with the validation error."""
    messages = [{"role": "system", "content": 'Reply ONLY with JSON: {"answer": "...", "confidence": 0.0-1.0}'},
                {"role": "user", "content": question}]
    for _ in range(retries + 1):
        raw = chat(messages, temperature=0, json_mode=True)
        try:
            return Answer.model_validate_json(raw)
        except ValidationError as e:
            messages += [{"role": "assistant", "content": raw},
                         {"role": "user", "content": f"Invalid: {e.errors()[0]['msg']}. Fix the JSON."}]
    raise ValueError("model did not produce valid JSON")


def check_output(text):
    text = redact(text)
    return re.sub(r"https?://(?![\w.-]*(qualcomm\.com|github\.com|radxa\.com))[^\s)]+", "[LINK REMOVED]", text)
