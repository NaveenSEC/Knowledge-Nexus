# Development Boards

> [!WARNING]
> **Heads-up: how this content was made.** The information here is gathered from **publicly available documents**: vendor and standards documentation, open-source projects and papers, linked in each page's references. It was researched and written **with the help of Claude**, Anthropic's AI assistant. It can contain mistakes or be out of date, so check the linked original sources before you rely on it, especially for hardware steps marked ⛔ and for security decisions.

Hardware for hands-on experiments: running AI models at the edge, and practising platform security (secure boot, fuses, debug policy) on affordable boards.

| Board | SoC | Why it's here |
|---|---|---|
| [Dragon Q6A](Dragon-Q6A-QCS6490/) | Qualcomm QCS6490 | Low-cost edge-AI board (12 TOPS NPU); public Qualcomm secure-boot docs cover this chip. See [Secure Boot and APDP](Dragon-Q6A-QCS6490/Secure-Boot-and-APDP/) |

## Home lab

Now a top-level folder: [Home-Lab](../01_Home-Lab/): how the Dragon Q6A, two Raspberry Pi 4s and an STM32 Discovery board fit together in one rack, with step-by-step labs.

![Home lab](../01_Home-Lab/Home_Lab_Setup.png)
