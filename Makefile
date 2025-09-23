
SOURCES = $(shell find . -name "*.c")

debug:
	@echo $(SOURCES)

clean:
	@rm -f Stage1/*.c

	.PHONY: debug clean