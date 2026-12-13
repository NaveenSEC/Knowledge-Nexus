"""Step 14 - Function calling: the model asks YOUR code to run a function.

Unlike the JSON loop in the course (project 03), this uses the model's native
tool-calling: we pass Python functions, the model returns structured tool calls.
"""
import ollama

from llm import MODEL

UDS = {"0x10": "DiagnosticSessionControl", "0x19": "ReadDTCInformation", "0x22": "ReadDataByIdentifier",
       "0x27": "SecurityAccess", "0x29": "Authentication", "0x31": "RoutineControl", "0x34": "RequestDownload"}


def lookup_uds_service(service_id: str) -> str:
    """Look up the name of a UDS service.

    Args:
        service_id: the service ID in hex, for example 0x27
    """
    return UDS.get(service_id.lower().replace("0x", "0x"), "unknown service")


def negative_response(service_id: str) -> str:
    """Build the UDS negative response prefix for a service.

    Args:
        service_id: the service ID in hex, for example 0x22
    """
    return f"7F {service_id[2:].upper()} <NRC>"


tools = {"lookup_uds_service": lookup_uds_service, "negative_response": negative_response}
messages = [{"role": "user", "content": "What is UDS service 0x27 called, and what does its negative response start with?"}]

for _ in range(4):
    response = ollama.chat(model=MODEL, messages=messages, tools=list(tools.values()))
    messages.append(response.message)
    if not response.message.tool_calls:
        break
    for call in response.message.tool_calls:
        result = tools[call.function.name](**call.function.arguments)
        print(f"model called {call.function.name}({call.function.arguments}) -> {result}")
        messages.append({"role": "tool", "content": result, "tool_name": call.function.name})

print("\nFinal answer:", response.message.content)
