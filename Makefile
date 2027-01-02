#------------------------------------------------------------------------------
# C implementation of a Forth interpreter
# Copyright (c) Paulo Custodio, 2020-2027
# License: GPL3 https://www.gnu.org/licenses/gpl-3.0.html
#------------------------------------------------------------------------------

ifeq ($(OS),Windows_NT)
  EXE := .exe
else
  EXE ?=
endif

FORTH_EXE	= forth$(EXE)
TXT2BLK_EXE	= txt2blk$(EXE)
BLK2TXT_EXE	= blk2txt$(EXE)

#------------------------------------------------------------------------------
# Configuration
#------------------------------------------------------------------------------
CC 			?= gcc
OPT 		= -O3
CFLAGS		= -std=gnu11 -MMD -Wall -Wextra -Werror -I.. $(OPT)
LDFLAGS		=
LDLIBS		= -lm
STYLE_WIDTH = 80
ASTYLE		= astyle --style=attach --pad-oper --align-pointer=type \
		  	  --break-closing-braces --add-braces --attach-return-type \
		  	  --max-code-length=$(STYLE_WIDTH) --lineend=linux --formatted 
PERLTIDY 	= perltidy --indent-columns=4 --continuation-indentation=4 \
		  	  --maximum-line-length=$(STYLE_WIDTH) -b
TIDY_STAMP 	= .tidy-stamp
TASKS 		?= 16

#------------------------------------------------------------------------------
# Object files
#------------------------------------------------------------------------------
FORTH_SRCS		= forth.c block.c locals.c math.c files.c system.c utils.c
TXT2BLK_SRCS	= txt2blk.c utils.c
BLK2TXT_SRCS	= blk2txt.c utils.c

FORTH_OBJS		= $(patsubst %.c,build/%.o,$(FORTH_SRCS))
TXT2BLK_OBJS	= $(patsubst %.c,build/%.o,$(TXT2BLK_SRCS))
BLK2TXT_OBJS	= $(patsubst %.c,build/%.o,$(BLK2TXT_SRCS))

OBJS		= $(FORTH_OBJS) $(TXT2BLK_OBJS) $(BLK2TXT_OBJS)
DEPS		= $(patsubst %.c,build/%.d,$(FORTH_SRCS) $(TXT2BLK_SRCS) $(BLK2TXT_SRCS))

#------------------------------------------------------------------------------
# main
#------------------------------------------------------------------------------
all: $(FORTH_EXE) $(TXT2BLK_EXE) $(BLK2TXT_EXE)

$(FORTH_EXE): $(FORTH_OBJS)
	$(CC) $(LDFLAGS) -o $@ $^ $(LDLIBS)

$(TXT2BLK_EXE): $(TXT2BLK_OBJS)
	$(CC) $(LDFLAGS) -o $@ $^ $(LDLIBS)

$(BLK2TXT_EXE): $(BLK2TXT_OBJS)
	$(CC) $(LDFLAGS) -o $@ $^ $(LDLIBS)

build/%.o: %.c | build
	$(CC) $(CFLAGS) -c $< -o $@

build:
	@mkdir -p build

all: README.md

README.md: $(FORTH_EXE) t/update_words.pl
	perl -S t/update_words.pl
	dos2unix README.md

#------------------------------------------------------------------------------
# test
#------------------------------------------------------------------------------
test: $(FORTH_EXE) $(TXT2BLK_EXE) $(BLK2TXT_EXE) README.md
	HARNESS_ACTIVE=1 perl -S prove --state=slow,save -j$(TASKS) t/*.t

#------------------------------------------------------------------------------
# tidy
#------------------------------------------------------------------------------
tidy:
	@[ -f $(TIDY_STAMP) ] || touch -t 197001010000 $(TIDY_STAMP)
	find . \( -name '*.c' -o -name '*.h' \) \
		-newer $(TIDY_STAMP) -exec $(ASTYLE) {} +
	find . \( -name '*.pl' -o -name '*.pm' -o -name '*.t' \) \
		   -newer $(TIDY_STAMP) -exec $(PERLTIDY) {} +
	touch $(TIDY_STAMP)

#------------------------------------------------------------------------------
# clean
#------------------------------------------------------------------------------
clean::
	$(RM) -r build
	$(RM) $(FORTH_EXE) $(TXT2BLK_EXE) $(BLK2TXT_EXE) $(OBJS) $(DEPS)
	$(RM) -f *.bak t/*.bak *.orig $(TIDY_STAMP) .prove

#------------------------------------------------------------------------------
# Dependencies
#------------------------------------------------------------------------------
-include $(DEPS)
