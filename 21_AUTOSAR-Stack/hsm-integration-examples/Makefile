# Host build (Linux / WSL / MSYS2 / macOS). No external libraries needed.
# Visual Studio: open Knowledge-Nexus.sln (project AutosarHsmExamples) or this folder's CMakeLists.txt.
CFLAGS ?= -std=c11 -Wall -Wextra -Wconversion -Wshadow -Werror -O2
SRC = Aes128Cmac.c HostRng.c Csm_HostStub.c FvM.c MiniSecOC.c Dcm_SecurityCallouts.c SecureBootGate.c test_main.c
autosar_hsm_examples: $(SRC) *.h
	$(CC) $(CFLAGS) -o $@ $(SRC)
test: autosar_hsm_examples
	./autosar_hsm_examples
clean:
	rm -f autosar_hsm_examples secoc_node *.nvm

# Two-board SecOC node (Linux: Raspberry Pi, Radxa Dragon Q6A, WSL, VM). Classic CAN layout: 3+1+4 bytes.
NODE_SRC = Aes128Cmac.c HostRng.c Csm_HostStub.c FvM.c MiniSecOC.c secoc_node.c
secoc_node: $(NODE_SRC) *.h
	$(CC) $(CFLAGS) -DSECOC_AUTH_PDU_LEN=3u -o $@ $(NODE_SRC)
all: autosar_hsm_examples secoc_node
