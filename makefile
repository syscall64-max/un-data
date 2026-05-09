# AUTHOR:  George Modebadze
# DATE:    2026-04-26
# LICENSE: GPL-3.0
# პირველი მიზანი (target) სრულდება ავტომატურად, როცა უბრალოდ წერ 'make'
all: main

# პროგრამის კომპილაცია
main: main.c
	gcc main.c un_data.c -o main

# კომპილაცია და გაშვება ერთად
run: main
	./main

# ფაილების გასუფთავება
clean:
	rm -f un_data.dat main
