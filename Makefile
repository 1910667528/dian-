make : main.c utils1.c utils2.c
	gcc main.c utils1.c utils2.c -o main
	./main