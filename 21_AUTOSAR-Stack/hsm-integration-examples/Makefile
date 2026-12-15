# Host build of the AUTOSAR HSM-integration examples (Linux / WSL / MSYS2 with OpenSSL 3).
CFLAGS ?= -std=c99 -Wall -Wextra -Werror -O2
SRC = Csm_HostStub.c FvM.c MiniSecOC.c Dcm_SecurityCallouts.c SecureBootGate.c test_main.c
autosar_hsm_examples: $(SRC) *.h
	$(CC) $(CFLAGS) -o $@ $(SRC) -lcrypto
test: autosar_hsm_examples
	./autosar_hsm_examples
clean:
	rm -f autosar_hsm_examples
