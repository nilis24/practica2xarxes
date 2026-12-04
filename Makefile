client:
	gcc -std=gnu99 -Wall -o client p2-aDNSc.c p2-aDNSc.h p2-aUEBc.c p2-aUEBc.h p2-cliUEB.c p2-tTCP.c p2-tTCP.h

servidor:
	gcc -std=gnu99 -Wall -o servidor p2-aUEBs.c p2-aUEBc.h p2-serUEB.c p2-serUEB.cfg p2-tTCP.c p2-tTCP.h
