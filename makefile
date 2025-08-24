CC = gcc

sender.exe : sender.c
	$(CC) sender.c -o sender.exe
	
receiver.exe : receiver.c
	$(CC) receiver.c -o receiver.exe